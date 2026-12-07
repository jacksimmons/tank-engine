#include <Components/Hidden.h>
#include "Entity.h"
#include "Scene.h"


namespace Tank
{
	Entity::~Entity()
	{
		m_ecs->m_registry.destroy(m_handle);
	}


	bool Entity::isVisible() const
	{
		return !m_ecs->m_registry.all_of<HiddenComponent>(m_handle);
	}


	std::uint32_t Entity::id() const noexcept
	{
		return entt::to_integral(m_handle);
	}


	void Entity::setVisible(bool visible)
	{
		if (visible)
			m_ecs->m_registry.remove<HiddenComponent>(m_handle);
		else
			m_ecs->m_registry.emplace_or_replace<HiddenComponent>(m_handle);
	}
}