require("premake.outdir")


local wks = "%{wks.location}/"
local testsBin = wks .. PrjBinDir("%{prj.name}")


-- Unit tests for TankEngine, using doctest (include/doctest).
-- Run the built executable to run every test; pass --help for doctest's options (filtering, reporters, etc.).
project "TankTests"
	kind "ConsoleApp"
	PrjUseCpp()
	PrjObjAndTargetDir()

	defines {
		"GLM_ENABLE_EXPERIMENTAL",
		"FMT_UNICODE=0",
		"GLAD_GLAPI_EXPORT",
		"TANK_TESTS_SCRIPTSDIR=\"" .. _SCRIPT_DIR .. "/scripts\"", -- C# scripts used by the tests
	}

	files {
		"src/**.h",
		"src/**.cpp",
	}

	includedirs {
		"src",
		wks .. "include",
		wks .. "include/glm",
		wks .. "include/sol2/include",
		wks .. "include/lua",
		wks .. "include/entt/src",
		wks .. "TankEngine/src",
		wks .. "TankEngine", -- for pch
		wks .. "vendor",
	}

	-- Library dirs
	libdirs {
		wks .. "lib",
	}

	-- Linked libraries
	LinkAssimp(wks .. "lib", testsBin)
	links {
		"TankEngine"
	}

	-- PCH
	pchheader "tepch.h"
	pchsource (wks .. "%{prj.name}/src/main.cpp")
	filter { "action:vs*" }
		buildoptions { "/FI tepch.h" }
