#pragma once
#include "Script.h"


namespace Tank
{
	/// <summary>
	/// A script written in Lua. Binds to a lua script file, which can in turn access some
	/// properties of the script, such as its entity.
	/// </summary>
	class TANK_API LuaScript final : public Script
	{
		friend class Script;
	private:
		std::string m_scriptLines;
		sol::state m_state;
		LuaScript(GameEntity *entity, const Res &scriptPath, std::string scriptLines)
			: Script(entity, scriptPath), m_scriptLines(scriptLines) {}
	public:
		void initSol();
		virtual void update() override;
		void pushProperties();
		void pullProperties();
	};
}
