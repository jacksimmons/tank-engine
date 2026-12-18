#pragma once
#include <cstdint>


/// @brief The engine functions that C# scripts call (through TankCSharpBindings), and the types they use.
/// Everything here must match TankCSharpBindings/Source/Hosting/NativeBindings.cs.
namespace Tank::CSharpBindings
{
	/// @brief A GameEntity, referenced by its unique ID. 0 represents a null entity.
	using EntityRef = std::uint64_t;

	/// @brief Layout of System.Numerics.Vector3.
	struct Vec3 { float x, y, z; };
	/// @brief Layout of System.Numerics.Quaternion.
	struct Quat { float x, y, z, w; };

	/// @brief The engine functions that C# can call.
	/// Functions taking an entity return 1, or 0 if it doesn't exist (it's been destroyed), in which
	/// case they do nothing.
	/// Strings come as UTF-8.
	struct NativeFunctions
	{
		void (*log)(std::int32_t source, std::int32_t level, const char *message);

		// GameEntity
		std::int32_t (*entityExists)(EntityRef entity);
		/// @brief Returns the name, which is only valid until the next call, or null if the entity doesn't exist.
		const char *(*entityGetName)(EntityRef entity);
		std::int32_t (*entitySetName)(EntityRef entity, const char *name);
		std::int32_t (*entityGetEnabled)(EntityRef entity, std::int32_t *outEnabled);
		std::int32_t (*entitySetEnabled)(EntityRef entity, std::int32_t enabled);
		std::int32_t (*entityGetVisible)(EntityRef entity, std::int32_t *outVisible);
		std::int32_t (*entitySetVisible)(EntityRef entity, std::int32_t visible);
		std::int32_t (*entityHasKeyInput)(EntityRef entity, std::int32_t *outHasKeyInput);
		std::int32_t (*entityDestroy)(EntityRef entity);

		// TransformComponent (of an entity)
		std::int32_t (*transformGetTranslation)(EntityRef entity, Vec3 *outTranslation);
		std::int32_t (*transformSetTranslation)(EntityRef entity, const Vec3 *translation);
		std::int32_t (*transformGetRotation)(EntityRef entity, Quat *outRotation);
		std::int32_t (*transformSetRotation)(EntityRef entity, const Quat *rotation);
		std::int32_t (*transformGetScale)(EntityRef entity, Vec3 *outScale);
		std::int32_t (*transformSetScale)(EntityRef entity, const Vec3 *scale);
		/// @brief Gets the parent, or 0 for the scene's root.
		std::int32_t (*transformGetParent)(EntityRef entity, EntityRef *outParent);
		std::int32_t (*transformGetChildCount)(EntityRef entity, std::int32_t *outCount);
		/// @brief Gets the child at `index`, or 0 if there isn't one.
		std::int32_t (*transformGetChildAt)(EntityRef entity, std::int32_t index, EntityRef *outChild);
		/// @brief Gets the child named `name`, or 0 if there isn't one.
		std::int32_t (*transformGetChildNamed)(EntityRef entity, const char *name, EntityRef *outChild);

		// KeyInput (of an entity)
		/// @brief Gets a key's KeyState. Fails (returns 0) if the entity has no KeyInput.
		std::int32_t (*keyInputGetKeyState)(EntityRef entity, std::int32_t key, std::int32_t *outState);

		// Time
		/// @brief The time between the starts of the previous frame and this one, in seconds.
		float (*timeGetDelta)();
		/// @brief The time from the start of the first frame of Play mode to the start of this frame, in seconds.
		float (*timeGetSincePlayStarted)();
	};

	/// @brief Returns collection of all the engine's functions for C#.
	const NativeFunctions &getNativeFunctions();
}
