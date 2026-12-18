require("premake.outdir")


local wks = "%{wks.location}/"
local engineBin = wks .. ThisBinDir()
local editorBin = wks .. PrjBinDir("TankEditor")
local playerBin = wks .. PrjBinDir("TankPlayer")
local testsBin = wks .. PrjBinDir("TankTests")


project "TankEngine"
	kind "SharedLib"
	PrjUseCpp()
	PrjObjAndTargetDir()

	-- Absolute paths, as the editor exports from the project's directory, which could be anywhere.
	-- (Premake writes %{wks.location} paths relative to the makefile/project, so use _MAIN_SCRIPT_DIR.)
	local absBin = _MAIN_SCRIPT_DIR .. "/"
	defines {
		"TANK_DLL",
		"TANK_ENGINEDIR=\"" .. absBin .. ThisBinDir() .. "\"",
		"TANK_PLAYERDIR=\"" .. absBin .. PrjBinDir("TankPlayer") .. "\"",
		"GLM_ENABLE_EXPERIMENTAL",
		"FMT_UNICODE=0",
		"GLAD_GLAPI_EXPORT",
		"GLAD_GLAPI_EXPORT_BUILD",
		"STBI_NO_SIMD",
	}

	includedirs {
		"", -- for pch
		"include",
		"src",
		wks .. "include",
		wks .. "include/glm",
		wks .. "include/imgui",
		wks .. "include/imgui/backends",
		wks .. "include/sol2/include",
		wks .. "include/lua",
		wks .. "include/entt/src",
		wks .. "vendor",
		wks .. "vendor/dotnet/include",
	}

	files {
		wks .. "include/imgui/imgui*.cpp",
		wks .. "include/imgui/backends/imgui_impl_glfw.cpp",
		wks .. "include/imgui/backends/imgui_impl_opengl3.cpp",
		wks .. "include/glad/glad.cpp",
		"src/**.h",
		"src/**.cpp"
	}

	-- Library dirs
	libdirs {
		wks .. "lib"
	}
	LibDirWithPostCopy(PrjBinDir("Lua"), engineBin)
	LibDirWithPostCopy(PrjBinDir("miniaudio"), engineBin)
	LibDirGLFWPostCopy(wks .. "lib/", _ACTION, engineBin)
	
	-- Linked libraries
	links {
		"Lua",
		"miniaudio"
	}
	LinkGLFW()
	LinkOpenGL()
	LinkAssimp(wks .. "lib", engineBin)
	-- Link .NET runtime and C# bindings, and bundle them in with the engine
	LinkNetHost(wks, engineBin)
	BuildCSharpBindings(wks, engineBin)

	-- PCH
	pchheader "tepch.h"
	pchsource "src/Application.cpp"
	filter { "action:vs*" }
		buildoptions { "/FI tepch.h" }
		
	-- Copy bin and libs into all other project outdirs
	PostCopyDir(engineBin, editorBin)
	PostCopyDir(engineBin, playerBin)
	PostCopyDir(engineBin, testsBin)
