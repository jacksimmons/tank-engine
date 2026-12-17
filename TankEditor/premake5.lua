require "premake.links"
require "premake.outdir"
require "premake.project"


local wks = "%{wks.location}/"
local nfd = wks .. "include/nativefiledialog/"
local binDir = wks .. PrjBinDir("TankEditor")


project "TankEditor"
	kind "ConsoleApp"
	PrjUseCpp()
	PrjObjAndTargetDir()

	defines {
		"GLM_ENABLE_EXPERIMENTAL",
		"FMT_UNICODE=0",
		"GLAD_GLAPI_EXPORT",

		-- Dear ImGui Test Engine, for the automated UI tests (src/UITests).
		-- Only the editor's copy of ImGui requires the test engine's hooks.
		"IMGUI_ENABLE_TEST_ENGINE",
		"IMGUI_TEST_ENGINE_ENABLE_COROUTINE_STDTHREAD_IMPL=1",
		-- Allows tests' functions to be `std::function`s.
		"IMGUI_TEST_ENGINE_ENABLE_STD_FUNCTION=1",
		"IMGUI_TEST_ENGINE_ENABLE_CAPTURE=0",
	}

	includedirs {
		"include",
		"src",
		wks .. "include",
		wks .. "include/glm",
		wks .. "include/imgui",
		wks .. "include/imgui_test_engine",
		wks .. "include/sol2/include",
		wks .. "include/lua",
		wks .. "include/entt/src",
		wks .. "TankEngine/src",
		wks .. "TankEngine", -- for pch
		wks .. "vendor",
		nfd .. "src/include",
	}

	files {
		wks .. "include/imgui/imgui*.cpp",
		wks .. "include/imgui_test_engine/imgui_test_engine/*.cpp",
		"src/**.h",
		"src/**.cpp",
	}

	-- Library dirs
	libdirs {
		wks .. "lib",
	}
	LibDirGLFWPostCopy(wks .. "lib/", _ACTION, binDir)

	-- Linked libraries
	filter { "system:linux" }
		links {
			"gtk-3",
			"gdk-3",
			"glib-2.0",
			"gobject-2.0",
			"gio-2.0"
		}
	filter { }
	links {
		"TankEngine",
		"nfd",
	}

	LinkGLFW(_ACTION)
	LinkAssimp(wks .. "lib", binDir)

	-- Bundle the engine's core assets, and the demo project (template for New Project / New Scene)
	-- with the executable, so they can be located reliably at runtime.
	PostCopyDirContents(wks .. "core-assets", binDir .. "/core-assets")
	PostCopyDirContents(wks .. "demo-project", binDir .. "/demo-project")

	-- PCH
	pchheader "tepch.h"
	pchsource "src/Editor.cpp"
	filter { "action:vs*" }
		buildoptions { "/FI tepch.h" }

	-- Visual Studio debugging
	debugdir "%{wks.location}"
