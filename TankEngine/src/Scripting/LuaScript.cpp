#include <Log.h>
#include <FS/File.h>
#include <Scene/GameEntity.h>
#include "LuaScript.h"
#include "UserTypes.h"


namespace Tank
{
	LuaScript::~LuaScript()
	{
		destroyState();
	}


	void LuaScript::start()
	{
		if (!m_state && !m_failed) createState();
	}


	void LuaScript::destroy()
	{
		// Runs OnDestroy, if the script is running.
		destroyState();
		m_failed = false;
	}


	void LuaScript::update()
	{
		// Scripts added in Play mode weren't started with their entity, so load (and start) them here.
		if (!m_state && !m_failed) createState();
		if (!m_state) return;

		if (!call("Update"))
		{
			// Stop the script, rather than logging the error every frame.
			destroyState();
			m_failed = true;
		}
	}


	void LuaScript::createState()
	{
		const std::string path = Res::encode(getPath());

		// Load the file each time the script starts, so that changes made since it was added are used.
		std::string source;
		if (File::readLines(getPath().resolvePath(), source) != File::ReadResult::Success)
		{
			TE_CORE_ERROR(std::format("Script did not exist: {}", path));
			m_failed = true;
			return;
		}

		auto state = std::make_unique<sol::state>();
		state->open_libraries(sol::lib::base, sol::lib::package, sol::lib::coroutine, sol::lib::string,
			sol::lib::math, sol::lib::table, sol::lib::utf8);

		// Bind the API before running the script, so that it can be used outside of functions too.
		UserTypes::bind(*state, m_entity);

		// "@" makes Lua report errors in the script with its path (e.g. "scripts/player.lua:3: ...").
		sol::protected_function_result result = state->safe_script(source, sol::script_pass_on_error, "@" + path);
		if (!result.valid())
		{
			sol::error error = result;
			TE_ERROR(std::format("Lua > {} failed to load:\n{}", path, error.what()));
			m_failed = true;
			return;
		}

		m_state = std::move(state);
		if (!call("Start"))
		{
			// Stop the script, rather than letting it update without having started.
			destroyState();
			m_failed = true;
		}
	}


	void LuaScript::destroyState()
	{
		// Scripts that never ran (or failed to load) have no state to destroy.
		if (!m_state) return;

		// The script is destroyed even if OnDestroy raises an error (which is logged).
		call("OnDestroy");
		m_state.reset();
	}


	bool LuaScript::call(const char *name)
	{
		sol::object function = (*m_state)[name];
		if (function.get_type() != sol::type::function) return true;

		sol::protected_function_result result = function.as<sol::protected_function>()();
		if (result.valid()) return true;

		sol::error error = result;
		TE_ERROR(std::format("Lua > {} raised an error in {}:\n{}", Res::encode(getPath()), name, error.what()));
		return false;
	}
}
