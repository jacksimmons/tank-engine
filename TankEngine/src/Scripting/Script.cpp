#include <Log.h>
#include "Script.h"
#include "ScriptManager.h"
#include "LuaScript.h"
#include "CSharpScript.h"


namespace Tank
{
	std::optional<std::unique_ptr<Script>> Script::createScript(GameEntity *entity, const Res &path)
	{
		// C# (builds and loads when it first runs, in Play mode)
		if (path.resolvePath().extension() == ".cs")
		{
			std::error_code ec;
			if (!fs::is_regular_file(path.resolvePath(), ec))
			{
				TE_CORE_ERROR(std::string("Script did not exist: ") + Res::encode(path));
				return {};
			}

			return std::unique_ptr<Script>(new CSharpScript(entity, path));
		}

		
		// Otherwise try to load lua file
		ScriptData data = ScriptManager::addScript(path);
		if (data.getContents() == "") return {};

		// Interpret script with sol2
		LuaScript *script = new LuaScript(entity, path, data.getContents());
		script->initSol();
		return std::unique_ptr<Script>(script);
	}
}
