require("premake.outdir")


local wks = "%{wks.location}/"
local playerBin = wks .. PrjBinDir("%{prj.name}")


project "TankPlayer"
	kind "ConsoleApp"
	PrjUseCpp()
	PrjObjAndTargetDir()

	defines {
		"GLM_ENABLE_EXPERIMENTAL",
		"FMT_UNICODE=0",
		"GLAD_GLAPI_EXPORT"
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
	-- LibDirWithPostCopy("%{prj.name}/lib", playerDir)

	-- Linked libraries
	LinkAssimp(wks .. "lib", playerBin)
	links {
		"TankEngine"
	}

	-- PCH
	pchheader "tepch.h"
	pchsource (wks .. "%{prj.name}/src/Player.cpp")
	filter { "action:vs*" }
		buildoptions { "/FI tepch.h" }
