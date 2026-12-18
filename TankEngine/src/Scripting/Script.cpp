#include <Log.h>
#include "Script.h"
#include "LuaScript.h"
#include "CSharpScript.h"


namespace Tank
{
	std::optional<std::unique_ptr<Script>> Script::createScript(GameEntity *entity, const Res &path)
	{
		std::error_code ec;
		if (!fs::is_regular_file(path.resolvePath(), ec))
		{
			TE_CORE_ERROR(std::string("Script did not exist: ") + Res::encode(path));
			return {};
		}

		// Scripts are loaded when they start (in Play mode), so that the latest version of the file is used.
		// C# scripts are built when Play mode starts.
		if (path.resolvePath().extension() == ".cs")
		{
			return std::unique_ptr<Script>(new CSharpScript(entity, path));
		}

		// Otherwise, it's a Lua script.
		return std::unique_ptr<Script>(new LuaScript(entity, path));
	}
}
