#pragma once


namespace Tank
{
	/// <summary>
	/// Tag component - should not be added/removed manually.
	/// 
	/// Present on an entity when it is invisible (not to be drawn).
	/// 
	/// Kept in the registry, rather than as a flag on the Entity object, so systems
	/// iterating the registry can skip hidden entities with entt::exclude.
	/// </summary>
	struct HiddenComponent {};
}
