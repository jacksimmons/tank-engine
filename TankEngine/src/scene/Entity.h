#pragma once
#include <entt/entt.hpp>
#include <Log.h>
#include "Scene.h"


namespace Tank
{
	class Scene;

	struct EntityInfo
	{
		entt::entity handle;
		Scene *scene;
	};

	/// @brief Wrapper for ECS entities.
	/// 
	/// ECS properties are kept private.
	/// 
	/// Only subclasses and friends can construct one.
	class TANK_API Entity
	{
		friend class Scene;
		friend class SceneSerialisation;
		friend class Physics;
	private:
		entt::entity m_handle;
		Scene *m_ecs;
	protected:
		/// <summary>
		/// If false, `update` isn't invoked for this entity and all children.
		/// </summary>
		bool m_enabled = true;

		/// <summary>
		/// If true, this is controlled by the editor: the Hierarchy and Inspector are
		/// unable to edit this node.
		/// </summary>
		bool m_isEditorControlled = false;
	protected:
		Entity(entt::entity handle, Scene *scene)
			: m_handle(handle), m_ecs(scene) {}
		Entity(EntityInfo info)
			: m_handle(info.handle), m_ecs(info.scene) {}
	public:
		// An Entity owns its registry entity: the destructor destroys it. So it can't be
		// copied, as each copy would destroy the same entity. It also isn't movable, as the
		// moved-from object would still destroy it. To refer to an entity without owning it,
		// use a pointer/reference to its Entity, or its entt::entity handle.

		// An Entity stores an owning reference to its entt::handle. Therefore, it is:
		// - Non-copyable (sharing of the owned handle is not sensible)
		Entity(const Entity &) = delete;
		Entity &operator=(const Entity &) = delete;
		virtual ~Entity();

		bool isEnabled() const noexcept { return m_enabled; }
		void setEnabled(bool enabled) noexcept { m_enabled = enabled; }

		bool isVisible() const;
		void setVisible(bool visible);

		bool isEditorControlled() const noexcept { return m_isEditorControlled; }
		void setEditorControlled(bool editorControlled) noexcept { m_isEditorControlled = editorControlled; }

		template <typename T>
		bool hasComponent() const
		{
			return m_ecs->m_registry.all_of<T>(m_handle);
		}

		template <typename T, typename... ComponentArgs>
		T &addComponent(ComponentArgs&&... args)
		{
			TE_CORE_ASSERT(!hasComponent<T>(), "Entity already has this component!");
			return m_ecs->m_registry.emplace<T>(m_handle, std::forward<ComponentArgs>(args)...);
		}

		template <typename T>
		T &getComponent() const
		{
			TE_CORE_ASSERT(hasComponent<T>(), "Entity doesn't have this component!");
			return m_ecs->m_registry.get<T>(m_handle);
		}

		template <typename T>
		void removeComponent()
		{
			TE_CORE_ASSERT(hasComponent<T>(), "Entity doesn't have this component!");
			m_ecs->m_registry.remove<T>(m_handle);
		}

		operator bool() const { return m_handle != entt::null; }
	};
}