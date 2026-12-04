require "os"
require "premake.project"
require "premake.command"
require "premake.links"
require "premake.outdir"


workspace "TankEngine"
    configurations { "Debug", "Release" }
	architecture "x86_64"

    filter { "configurations:Debug" }
	symbols "On"
    filter { "configurations:Release" }
	optimize "On"

	filter "system:linux"
        buildoptions { "-fPIC", "`pkg-config --cflags gtk+-3.0`" }
		linkoptions { "`pkg-config --libs gtk+-3.0`" }

-- project "TankCSharpBindings"
-- 	kind "SharedLib"
-- 	PrjUseCSharp()
-- 	PrjObjAndTargetDir()

-- 	includedirs {
-- 		"%{prj.name}/Source"
-- 	}

-- 	files {
-- 		"%{prj.name}/Source/*.cs"
-- 	}

project "Lua"
	kind "StaticLib"
	PrjUseC()
	PrjObjAndTargetDir()

	includedirs {
		"include/lua"
	}

	files {
		"include/lua/*.c"
	}

project "miniaudio"
	kind "StaticLib"
	PrjUseC()
	PrjObjAndTargetDir()

	includedirs {
		"vendor"
	}

	files {
		"vendor/miniaudio/miniaudio.c"
	}

-- Native file dialogs, used by the Editor.
project "nfd"
	kind "StaticLib"
	PrjObjAndTargetDir()

	includedirs {
		"include/nativefiledialog/src/include"
	}

	files {
		"include/nativefiledialog/src/nfd_common.c"
	}

	-- Each platform has its own dialog backend.
	filter "system:windows"
		language "C++"
		files { "include/nativefiledialog/src/nfd_win.cpp" }
		defines { "_CRT_SECURE_NO_WARNINGS" }
	filter "system:linux"
		-- Use GTK 3 (its compiler flags are added to all projects by the workspace's linux filter).
		language "C"
		files { "include/nativefiledialog/src/nfd_gtk.c" }
	filter {}

include "TankEngine"
include "TankEditor"
include "TankPlayer"
include "TankTests"


-- require "TankCSharpHost.premake5"
-- group "TankCSharpHost"
-- 	project "NativeHost"
-- 		NativeHostProject()
-- 	project "DotNetLib"
-- 		DotNetLibProject()
-- group ""
