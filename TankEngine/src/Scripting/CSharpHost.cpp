#ifdef _WIN32
	#define WIN32_LEAN_AND_MEAN
	#define NOMINMAX
	#include <windows.h>
#else
	#include <dlfcn.h>
#endif
#include <array>
#include <format>
#include <nethost.h>
#include <hostfxr.h>
#include <coreclr_delegates.h>
#include <Log.h>
#include <FS/Dir.h>
#include <Scene/GameEntity.h>
#include "CSharpBindings.h"
#include "CSharpHost.h"


namespace Tank
{
	namespace
	{
		/// @brief All C# functions that the engine calls (in Tank.Hosting.Host).
		/// These must exactly match in TankCSharpBindings/Source/Hosting/Host.cs.
		/// Strings come in UTF-8 format.
		struct ManagedFunctions
		{
			void (CORECLR_DELEGATE_CALLTYPE *initialise)(const CSharpBindings::NativeFunctions *native) = nullptr;
			std::int32_t (CORECLR_DELEGATE_CALLTYPE *loadScripts)(const char *projectDir) = nullptr;
			void (CORECLR_DELEGATE_CALLTYPE *unloadScripts)() = nullptr;
			std::int32_t (CORECLR_DELEGATE_CALLTYPE *startScript)(std::int32_t id) = nullptr;
			std::int32_t (CORECLR_DELEGATE_CALLTYPE *createScript)(const char *className, CSharpBindings::EntityRef entity) = nullptr;
			std::int32_t (CORECLR_DELEGATE_CALLTYPE *updateScript)(std::int32_t id) = nullptr;
			void (CORECLR_DELEGATE_CALLTYPE *destroyScript)(std::int32_t id) = nullptr;
		};

		enum class State { NotStarted, Running, Failed };

		/// @brief Whether .NET is running. If it fails to start, it isn't retried.
		State s_dotnetState = State::NotStarted;
		ManagedFunctions s_managed;

		/// @brief Whether the project's scripts are loaded.
		/// If these fail to build or load, they aren't retried until they're unloaded.
		State s_scriptsState = State::NotStarted;


		void *loadLibrary(const char_t *path)
		{
#ifdef _WIN32
			return LoadLibraryW(path);
#else
			return dlopen(path, RTLD_LAZY | RTLD_LOCAL);
#endif
		}


		/// @brief Looks up an exported function from a given library,
		/// and returns the result casted to `Fn`.
		template <typename Fn>
		Fn getExport(void *library, const char *name)
		{
#ifdef _WIN32
			return reinterpret_cast<Fn>(GetProcAddress(static_cast<HMODULE>(library), name));
#else
			return reinterpret_cast<Fn>(dlsym(library, name));
#endif
		}


		/// @brief Formats a hosting error code like .NET's documentation does (e.g. 0x80008083).
		std::string csErrorCode(int code)
		{
			return std::format("{:#x}", static_cast<std::uint32_t>(code));
		}


		/// @brief Gets a function pointer to an [UnmanagedCallersOnly] method of Tank.Hosting.Host.
		template <typename Fn>
		bool getManagedFunction(get_function_pointer_fn getFunctionPointer, std::string_view method, Fn &out)
		{
			// The hosting API takes char_t ASCII strings.
			// These are wide on Windows, UTF-8 elsewhere.
			const std::string_view type = "Tank.Hosting.Host, TankCSharpBindings";
			const std::basic_string<char_t> typeName(type.begin(), type.end());
			const std::basic_string<char_t> methodName(method.begin(), method.end());

			int result = getFunctionPointer(typeName.c_str(), methodName.c_str(), UNMANAGEDCALLERSONLY_METHOD, nullptr, nullptr, reinterpret_cast<void **>(&out));
			if (result != 0 || !out)
			{
				TE_CORE_ERROR(std::format("C# > Couldn't find Tank.Hosting.Host.{} in TankCSharpBindings ({}).", method, csErrorCode(result)));
				return false;
			}
			return true;
		}


		/// @brief Starts .NET (if it hasn't been started), and the managed half of the host.
		/// See https://learn.microsoft.com/dotnet/core/tutorials/netcore-hosting
		bool startDotNet()
		{
			if (s_dotnetState != State::NotStarted) return s_dotnetState == State::Running;
			s_dotnetState = State::Failed;

			const fs::path engineDir = Dir::getModuleDir(Tank::Dir::Module::Engine);
			const fs::path bindings = engineDir / "TankCSharpBindings.dll";
			const fs::path runtimeConfig = engineDir / "TankCSharpBindings.runtimeconfig.json";

			// Find hostfxr, in the installed .NET runtime, and load it
			std::array<char_t, 4096> hostfxrPath;
			size_t hostfxrPathSize = hostfxrPath.size();
			int result = get_hostfxr_path(hostfxrPath.data(), &hostfxrPathSize, nullptr);
			void *hostfxr = result == 0 ? loadLibrary(hostfxrPath.data()) : nullptr;
			if (!hostfxr)
			{
				TE_CORE_ERROR(std::format("C# > Couldn't find .NET ({}). C# scripts need the .NET 10 runtime: https://dotnet.microsoft.com/download", csErrorCode(result)));
				return false;
			}

			auto hostfxrInitialiseForRuntimeConfig = getExport<hostfxr_initialize_for_runtime_config_fn>(hostfxr, "hostfxr_initialize_for_runtime_config");
			auto hostfxrGetRuntimeDelegate = getExport<hostfxr_get_runtime_delegate_fn>(hostfxr, "hostfxr_get_runtime_delegate");
			auto hostfxrClose = getExport<hostfxr_close_fn>(hostfxr, "hostfxr_close");
			if (!hostfxrInitialiseForRuntimeConfig || !hostfxrGetRuntimeDelegate || !hostfxrClose)
			{
				TE_CORE_ERROR("C# > The installed .NET's hostfxr is missing functions. Is it older than .NET 10?");
				return false;
			}

			// Start .NET, with the version the bindings' runtime config asks for.
			// (Positive results are also successes, e.g. if .NET was already running.)
			hostfxr_handle context = nullptr;
			result = hostfxrInitialiseForRuntimeConfig(runtimeConfig.c_str(), nullptr, &context);
			if (result < 0 || !context)
			{
				TE_CORE_ERROR(std::format("C# > Couldn't start .NET with {} ({}).", runtimeConfig.string(), csErrorCode(result)));
				if (context) hostfxrClose(context);
				return false;
			}

			load_assembly_fn loadAssembly = nullptr;
			get_function_pointer_fn getFunctionPointer = nullptr;
			hostfxrGetRuntimeDelegate(context, hdt_load_assembly, reinterpret_cast<void **>(&loadAssembly));
			hostfxrGetRuntimeDelegate(context, hdt_get_function_pointer, reinterpret_cast<void **>(&getFunctionPointer));
			hostfxrClose(context);
			if (!loadAssembly || !getFunctionPointer)
			{
				TE_CORE_ERROR("C# > Couldn't get .NET's functions for loading assemblies.");
				return false;
			}

			// Load the bindings into .NET's default context, so scripts (loaded later) share its types.
			result = loadAssembly(bindings.c_str(), nullptr, nullptr);
			if (result != 0)
			{
				TE_CORE_ERROR(std::format("C# > Couldn't load {} ({}).", bindings.string(), csErrorCode(result)));
				return false;
			}

			if (!getManagedFunction(getFunctionPointer, "Initialise", s_managed.initialise)
				|| !getManagedFunction(getFunctionPointer, "LoadScripts", s_managed.loadScripts)
				|| !getManagedFunction(getFunctionPointer, "UnloadScripts", s_managed.unloadScripts)
				|| !getManagedFunction(getFunctionPointer, "CreateScript", s_managed.createScript)
				|| !getManagedFunction(getFunctionPointer, "StartScript", s_managed.startScript)
				|| !getManagedFunction(getFunctionPointer, "UpdateScript", s_managed.updateScript)
				|| !getManagedFunction(getFunctionPointer, "DestroyScript", s_managed.destroyScript))
			{
				return false;
			}

			s_managed.initialise(&CSharpBindings::getNativeFunctions());

			s_dotnetState = State::Running;
			return true;
		}


		/// @brief Builds and loads the project's scripts, if not already done yet, or the last attempt failed
		/// since they were last unloaded.
		bool loadScripts()
		{
			if (s_scriptsState == State::NotStarted)
			{
				// The working directory is the project's (as Resource assumes)
				const std::u8string projectDir = fs::current_path().u8string();
				const bool loaded = startDotNet() && s_managed.loadScripts(reinterpret_cast<const char *>(projectDir.c_str()));
				s_scriptsState = loaded ? State::Running : State::Failed;
			}

			return s_scriptsState == State::Running;
		}
	}


	CSharpHost::ScriptId CSharpHost::createScript(const std::string &className, const GameEntity &entity)
	{
		if (!loadScripts()) return 0;
		return s_managed.createScript(className.c_str(), entity.uniqueId());
	}


	CSharpHost::ScriptMethodResult CSharpHost::startScript(ScriptId script)
	{
		if (s_dotnetState != State::Running) return ScriptMethodResult::Missing;
		return static_cast<ScriptMethodResult>(s_managed.startScript(script));
	}


	CSharpHost::ScriptMethodResult CSharpHost::updateScript(ScriptId script)
	{
		if (s_dotnetState != State::Running) return ScriptMethodResult::Missing;
		return static_cast<ScriptMethodResult>(s_managed.updateScript(script));
	}


	void CSharpHost::destroyScript(ScriptId script)
	{
		if (s_dotnetState == State::Running && script != 0) s_managed.destroyScript(script);
		else TE_CORE_WARN("C# > OnDestroy attempted on script ID {}, which did not exist.", script);
	}


	void CSharpHost::unloadScripts()
	{
		if (s_scriptsState == State::Running) s_managed.unloadScripts();
		s_scriptsState = State::NotStarted;
	}
}
