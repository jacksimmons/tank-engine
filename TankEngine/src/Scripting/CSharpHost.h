#pragma once
#include <cstdint>
#include <string>


namespace Tank
{
	class GameEntity;

	/// @brief Runs C# scripts, by hosting .NET (CoreCLR) in the engine's process.
	///
	/// .NET starts when the first C# script is created, and stays loaded until the process exits
	/// (.NET can't be unloaded).
	/// The project's scripts (every .cs file under the `assets` folder) are built with
	/// `dotnet build` and loaded/unloaded when Play mode starts/stops.
	///
	/// The managed half of the host is in TankCSharpBindings (Tank.Hosting.Host).
	class TANK_API CSharpHost
	{
	public:
		/// @brief Identifies a C# script object. <= 0 represents an invalid object.
		using ScriptId = std::int32_t;

		/// @brief Must match the return values of Tank.Hosting.Host.(Start|Update)Script.
		enum class ScriptMethodResult : std::int32_t
		{
			/// @brief The script object doesn't exist, as its scripts were unloaded.
			Missing = -1,
			/// @brief Update threw an exception (which is already logged).
			Threw = 0,
			Ok = 1
		};

		/// @brief Creates an object of the C# script class `className`, attached to `entity` (its
		/// Entity property), building and loading the project's scripts first if they aren't loaded.
		/// @return The object, or 0 if it couldn't be created (the reason is logged).
		static ScriptId createScript(const std::string &className, const GameEntity &entity);
		/// @brief Runs `Start` on the script provided.
		static ScriptMethodResult startScript(ScriptId script);
		/// @brief Runs `Update` on the script provided.
		static ScriptMethodResult updateScript(ScriptId script);
		/// @brief Runs `OnDestroy` on the script provided, and destroys it after.
		static void destroyScript(ScriptId script);

		/// @brief Unloads the project's scripts (destroying any script objects left).
		static void unloadScripts();
	};
}
