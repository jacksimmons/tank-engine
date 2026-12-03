local os_type = require("os_type")


-- Adds a postbuildcommand to make directory `dest`.
function PostMakeDirectory(dest)
	postbuildcommands {
		"{MKDIR} " .. dest
	}
end


-- Adds a postbuildcommand to copy `src` into `dest`, ensuring `dest` indeed exists.
function PostCopyDir(src, dest)
	PostMakeDirectory(dest)
	postbuildcommands {
		"{COPYDIR} %[" .. src .. "] %[" .. dest .. "]"
	}
end


-- Adds a postbuildcommand to copy the contents of directory `src` into `dest`,
-- so `dest` mirrors `src` on every OS.
-- Note: ({COPYDIR} alone nests `src` inside `dest` on Linux, since `cp -r`
-- copies into an existing directory.)
function PostCopyDirContents(src, dest)
	PostMakeDirectory(dest)
	if os_type.windows() then
		postbuildcommands {
			"{COPYDIR} %[" .. src .. "] %[" .. dest .. "]"
		}
	else
		postbuildcommands {
			"cp -rf %[" .. src .. "]/. %[" .. dest .. "]"
		}
	end
end


function PostCopyFile(filename, srcdir, destdir, staticLib, sharedLib)
	PostMakeDirectory(destdir)

	local extensions = {}
	if os_type.windows() then
		if staticLib == true then
			table.insert(extensions, ".lib")
		end
		if sharedLib == true then
			table.insert(extensions, ".dll")
		end
	else
		if staticLib == true then
			table.insert(extensions, ".a")
		end
		if sharedLib == true then
			table.insert(extensions, ".so")
		end
	end

	for i = 1, #(extensions) do
		local cmd = "{COPYFILE} %[" .. srcdir .. "/" .. filename .. extensions[i] .. "] %[" .. destdir .. "/" .. filename .. extensions[i] .. "]"
		postbuildcommands {
			cmd
		}
	end
end