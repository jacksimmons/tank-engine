#pragma once
#include <sol/sol.hpp>
#include "LuaCodegen.h"


namespace Tank
{
	class GameEntity;
}


/// @brief The engine's Lua API: the classes, enums and globals Lua scripts can use.
namespace Tank::UserTypes
{
	/// @brief Binds the Lua API into `lua`, for a script attached to `entity` (the `entity` global, which is nil if
	/// `entity` is null).
	/// Returns a description of everything that was bound.
	TANK_API LuaDocs::Api bind(sol::state &lua, GameEntity *entity);

	/// @brief A description of the Lua API, as bound by `bind`.
	TANK_API LuaDocs::Api describe();
}
