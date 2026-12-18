#include <Log.h>
#include <KeyInput.h>
#include <Scene/GameEntity.h>
#include <Components/Transform.h>
#include <Static/Time.h>
#include "CSharpBindings.h"


namespace Tank::CSharpBindings
{
	namespace
	{
		// These must match TankCSharpBindings/Source/Hosting/NativeBindings.cs.
		enum class LogSource : std::int32_t { Engine = 0, Script = 1 };
		enum class LogLevel : std::int32_t { Trace = 0, Info = 1, Warn = 2, Error = 3 };


		GameEntity *byRef(EntityRef entity) { return entity == 0 ? nullptr : GameEntity::fromUniqueId(entity); }
		EntityRef refTo(const GameEntity *entity) { return entity ? entity->uniqueId() : 0; }

		Vec3 toVec3(const glm::vec3 &v) { return { v.x, v.y, v.z }; }
		glm::vec3 fromVec3(const Vec3 &v) { return { v.x, v.y, v.z }; }

		// Converted by component, so glm's storage order for quaternions doesn't matter.
		// (glm's constructor order depends on GLM_FORCE_QUAT_DATA_XYZW)
		Quat toQuat(const glm::quat &q) { return { q.x, q.y, q.z, q.w }; }
		glm::quat fromQuat(const Quat &q) { return glm::quat::wxyz(q.w, q.x, q.y, q.z); }


		void log(std::int32_t source, std::int32_t level, const char *message)
		{
			auto &logger = static_cast<LogSource>(source) == LogSource::Script ? Log::getClientLogger() : Log::getCoreLogger();

			spdlog::level::level_enum spdlogLevel;
			switch (static_cast<LogLevel>(level))
			{
			case LogLevel::Trace: spdlogLevel = spdlog::level::trace; break;
			case LogLevel::Info: spdlogLevel = spdlog::level::info; break;
			case LogLevel::Warn: spdlogLevel = spdlog::level::warn; break;
			default: spdlogLevel = spdlog::level::err; break;
			}

			logger->log(spdlogLevel, spdlog::string_view_t(message));
		}


		// =======================
		//		GameEntity
		// =======================
		std::int32_t entityExists(EntityRef entity) { return byRef(entity) != nullptr; }

		const char *entityGetName(EntityRef entity)
		{
			GameEntity *e = byRef(entity);
			return e ? e->name().c_str() : nullptr;
		}

		std::int32_t entitySetName(EntityRef entity, const char *name)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->setName(name);
			return 1;
		}

		std::int32_t entityGetEnabled(EntityRef entity, std::int32_t *outEnabled)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outEnabled = e->isEnabled();
			return 1;
		}

		std::int32_t entitySetEnabled(EntityRef entity, std::int32_t enabled)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->setEnabled(enabled != 0);
			return 1;
		}

		std::int32_t entityGetVisible(EntityRef entity, std::int32_t *outVisible)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outVisible = e->isVisible();
			return 1;
		}

		std::int32_t entitySetVisible(EntityRef entity, std::int32_t visible)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->setVisible(visible != 0);
			return 1;
		}

		std::int32_t entityHasKeyInput(EntityRef entity, std::int32_t *outHasKeyInput)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outHasKeyInput = e->keyInput() != nullptr;
			return 1;
		}

		std::int32_t entityDestroy(EntityRef entity)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->destroy();
			return 1;
		}


		// =======================
		//		Transform
		// =======================
		std::int32_t transformGetTranslation(EntityRef entity, Vec3 *outTranslation)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outTranslation = toVec3(e->transform().translation);
			return 1;
		}

		std::int32_t transformSetTranslation(EntityRef entity, const Vec3 *translation)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->transform().translation = fromVec3(*translation);
			return 1;
		}

		std::int32_t transformGetRotation(EntityRef entity, Quat *outRotation)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outRotation = toQuat(e->transform().rotation);
			return 1;
		}

		std::int32_t transformSetRotation(EntityRef entity, const Quat *rotation)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->transform().rotation = fromQuat(*rotation);
			return 1;
		}

		std::int32_t transformGetScale(EntityRef entity, Vec3 *outScale)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outScale = toVec3(e->transform().scale);
			return 1;
		}

		std::int32_t transformSetScale(EntityRef entity, const Vec3 *scale)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			e->transform().scale = fromVec3(*scale);
			return 1;
		}

		std::int32_t transformGetParent(EntityRef entity, EntityRef *outParent)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outParent = refTo(e->transform().getParent());
			return 1;
		}

		std::int32_t transformGetChildCount(EntityRef entity, std::int32_t *outCount)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outCount = static_cast<std::int32_t>(e->transform().getChildCount());
			return 1;
		}

		std::int32_t transformGetChildAt(EntityRef entity, std::int32_t index, EntityRef *outChild)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outChild = refTo(e->transform().getChild(index));
			return 1;
		}

		std::int32_t transformGetChildNamed(EntityRef entity, const char *name, EntityRef *outChild)
		{
			GameEntity *e = byRef(entity);
			if (!e) return 0;
			*outChild = refTo(e->transform().getChild(std::string(name)));
			return 1;
		}


		// =======================
		//		KeyInput
		// =======================
		std::int32_t keyInputGetKeyState(EntityRef entity, std::int32_t key, std::int32_t *outState)
		{
			GameEntity *e = byRef(entity);
			if (!e || !e->keyInput()) return 0;
			*outState = static_cast<std::int32_t>(e->keyInput()->getKeyState(key));
			return 1;
		}


		// =======================
		//		Time
		// =======================
		float timeGetDelta() { return Time::getFrameDelta(); }
		float timeGetSincePlayStarted() { return Time::getTimeSincePlayStarted(); }
	}


	const NativeFunctions &getNativeFunctions()
	{
		static const NativeFunctions functions =
		{
			.log = &log,

			.entityExists = &entityExists,
			.entityGetName = &entityGetName,
			.entitySetName = &entitySetName,
			.entityGetEnabled = &entityGetEnabled,
			.entitySetEnabled = &entitySetEnabled,
			.entityGetVisible = &entityGetVisible,
			.entitySetVisible = &entitySetVisible,
			.entityHasKeyInput = &entityHasKeyInput,
			.entityDestroy = &entityDestroy,

			.transformGetTranslation = &transformGetTranslation,
			.transformSetTranslation = &transformSetTranslation,
			.transformGetRotation = &transformGetRotation,
			.transformSetRotation = &transformSetRotation,
			.transformGetScale = &transformGetScale,
			.transformSetScale = &transformSetScale,
			.transformGetParent = &transformGetParent,
			.transformGetChildCount = &transformGetChildCount,
			.transformGetChildAt = &transformGetChildAt,
			.transformGetChildNamed = &transformGetChildNamed,

			.keyInputGetKeyState = &keyInputGetKeyState,

			.timeGetDelta = &timeGetDelta,
			.timeGetSincePlayStarted = &timeGetSincePlayStarted,
		};
		return functions;
	}
}
