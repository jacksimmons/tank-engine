require("command")
local os_type = require("os_type")


-- C# scripting helpers.
-- The engine hosts .NET (CoreCLR) through nethost/hostfxr, and C# scripts build
-- against the TankCSharpBindings assembly.


-- Returns the directory containing the static nethost library (libnethost.a) of the
-- installed .NET SDK, for Linux. Returns nil if no SDK is installed.
local function linuxNetHostDir()
	-- Find the SDK root, from lines such as "10.0.100 [/usr/share/dotnet/sdk]"
	local output, code = os.outputof("dotnet --list-sdks")
	if output == nil or code ~= 0 then return nil end

	-- Iterate over each line of the above command, and captures the text from the
	-- [] brackets (SDK directory).
	-- dotnetRoot is set to the the SDK directory of the last line, which
	-- corresponds to the newest .NET version.
	local dotnetRoot = nil
	for line in output:gmatch("[^\r\n]+") do
		local sdkDir = line:match("%[(.+)%]")
		if sdkDir then dotnetRoot = path.getdirectory(sdkDir) end
	end
	if dotnetRoot == nil then return nil end

	-- List every subfolder of the pack, and sort them by version number.
	-- Return the first one that contains libnethost.a.
	local packs = os.matchdirs(dotnetRoot .. "/packs/Microsoft.NETCore.App.Host.linux-x64/*")
	local function version(dir)
		local parts = {}
		for n in path.getname(dir):gmatch("%d+") do table.insert(parts, tonumber(n)) end
		return parts
	end
	table.sort(packs, function(a, b)
		local va, vb = version(a), version(b)
		for i = 1, math.max(#va, #vb) do
			if (va[i] or 0) ~= (vb[i] or 0) then return (va[i] or 0) > (vb[i] or 0) end
		end
		return false
	end)
	for _, pack in ipairs(packs) do
		local native = pack .. "/runtimes/linux-x64/native"
		if os.isfile(native .. "/libnethost.a") then return native end
	end
	return nil
end


-- Links nethost, which the engine uses to find the installed .NET runtime.
-- Windows: links the nethost library in vendor/dotnet/win-x64 (nethost.dll is copied into `dest`).
-- Linux: links the static nethost library from the installed .NET SDK.
function LinkNetHost(wks, dest)
	if os_type.windows() then
		local dir = wks .. "vendor/dotnet/win-x64"
		libdirs { dir }
		links { "nethost" }
		PostCopyFile("nethost", dir, dest, false, true)
	else
		local dir = linuxNetHostDir()
		if dir == nil then
			premake.warn("Couldn't find libnethost.a in the .NET SDK (is the .NET 10 SDK installed?). TankEngine will fail to link.")
		else
			linkoptions { "\"" .. dir .. "/libnethost.a\"" }
		end
		-- dlopen/dlsym, used to load hostfxr
		links { "dl" }
	end
end


-- Builds the TankCSharpBindings C# project into `dest` (with `dotnet build`).
function BuildCSharpBindings(wks, dest)
	local projectFile = wks .. "TankCSharpBindings/TankCSharpBindings.csproj"

	files { projectFile }
	filter "files:**/TankCSharpBindings.csproj"
		buildmessage "Building TankCSharpBindings (C#)"
		buildcommands {
			"dotnet build %[" .. projectFile .. "] -c %{cfg.buildcfg} -o %[" .. dest .. "] --nologo -v q"
		}
		buildoutputs { dest .. "/TankCSharpBindings.dll" }
		buildinputs { os.matchfiles(_MAIN_SCRIPT_DIR .. "/TankCSharpBindings/Source/**.cs") }
	filter {}
end
