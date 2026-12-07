#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>
#include <Scene/Entity.h>
#include <Scene/GameEntity.h>
#include <Components/Camera.h>
#include <Log.h>
#include "LuaScript.h"
#include "UserTypes.h"


namespace Tank
{
	void LuaScript::initSol()
	{
		m_state.open_libraries(sol::lib::base, sol::lib::package);
		auto result = m_state.safe_script(m_scriptLines, sol::script_pass_on_error);
		if (!result.valid())
		{
			sol::error err = result;
			TE_CORE_ERROR(std::string("Script > Sol failed to init:\n") + err.what());
			return;
		}

		// Define usertypes
		UserTypes::generate(m_state);
		UserTypes::codegen();
	}


	void LuaScript::update()
	{
		// Push properties to Lua from C++
		pushProperties();

		// Call update function on lua script, if present
		std::optional<sol::protected_function> update = m_state["Update"];
		if (update.has_value())
			update.value()();

		// Pull properties from Lua to C++
		pullProperties();
	}


	void LuaScript::pushProperties()
	{
		m_state["entity"] = m_entity;
	}


	void LuaScript::pullProperties()
	{
	}
}
