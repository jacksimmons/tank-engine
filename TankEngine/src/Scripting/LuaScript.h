#pragma once
#include "Script.h"


namespace Tank
{
	/// <summary>
	/// A script written in Lua, which can define global functions for the engine to call:
	/// `Start` (when it starts), `Update` (every frame) and `OnDestroy` (when it stops).
	/// It can use the engine's Lua API (see UserTypes); e.g. its entity is the `entity` global.
	/// </summary>
	class TANK_API LuaScript final : public Script
	{
		friend class Script;
	private:
		/// <summary>
		/// The script's Lua state, which exists while the script is running (in Play mode).
		/// </summary>
		std::unique_ptr<sol::state> m_state;
		/// <summary>
		/// Whether loading or running the script failed.
		/// It isn't retried until Play mode restarts.
		/// </summary>
		bool m_failed = false;

		LuaScript(GameEntity *entity, const Res &path) : Script(entity, path) {}

		/// @brief Loads the latest version of the script's file into a new Lua state, runs it, then runs its `Start`.
		void createState();
		/// @brief Runs the script's `OnDestroy`, then destroys its Lua state.
		void destroyState();
		/// @brief Calls the script's global function `name`, if it has one.
		/// Returns false (having logged the error) if it raised an error.
		bool call(const char *name);
	public:
		virtual ~LuaScript() override;

		virtual void start() override;
		virtual void update() override;
		virtual void destroy() override;
	};
}
