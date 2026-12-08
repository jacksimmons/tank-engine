#include <Log.h>
#include <Colours.h>
#include <imgui.h>
#include <Events/EventManager.h>
#include <Events/EditorEventID.h>
#include <Scene/Scene.h>
#include <Components/Components.h>
#include "Inspector.h"


namespace Tank::Editor
{
	const WindowOpts WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		false,
		false
	};


	namespace
	{
		/// <summary>
		/// Turns the outline on or off for each mesh container (model or sprite) on the entity.
		/// </summary>
		void setOutlineEnabled(GameEntity *entity, bool enabled)
		{
			if (entity->hasComponent<ModelComponent>()) entity->getComponent<ModelComponent>().setOutlineEnabled(enabled);
			if (entity->hasComponent<SpriteComponent>()) entity->getComponent<SpriteComponent>().setOutlineEnabled(enabled);
		}
	}


	template <class T>
	void Inspector_::tryAddSection()
	{
		if (m_selectedEntity->hasComponent<T>())
		{
			m_nodeInspectors.push_back(std::make_unique<NodeInspector_<T>>(&m_selectedEntity->getComponent<T>()));
		}
	}


	Inspector_::Inspector_(entt::entity handle, Scene *scene)
		: Window(handle, scene, WINDOW_OPTS)
	{
		m_selectedEntity = nullptr;

		/// <summary>
		/// Handle removing the outline from the currently selected entity, and applying
		/// it to the new one. Then update the inspected entity, and its sections.
		/// </summary>
		auto onNodeSelected = EventManager::getEvent<GameEntity *>(TANK_EVENT_HIERARCHY_NODE_SELECTED);
		onNodeSelected->registerHandler([this](GameEntity *node)
		{
			// Don't allow editor nodes in the hierarchy to be inspected
			if (node->isEditorControlled())
			{
				TE_WARN("Attempted to inspect an editor node - this is unsupported as it's extremely unstable.");
				return;
			}

			select(node);
		});

		/// <summary>
		/// Recurse over all descendants of the deleted entity, and if any match the inspected
		/// entity, clear the inspected entity (to reflect the deletion).
		/// </summary>
		auto onNodeDeleted = EventManager::getEvent<GameEntity *>(TANK_EVENT_HIERARCHY_NODE_DELETED);
		onNodeDeleted->registerHandler([this](GameEntity *node)
		{
			node->transform().forEachDescendant(
				[this](GameEntity *descendant)
				{
					if (descendant == m_selectedEntity)
						m_selectedEntity = nullptr;
				},
				[this]()
				{
					return m_selectedEntity == nullptr;
				}
			);
		});
	}


	void Inspector_::select(GameEntity *entity)
	{
		// @todo Access violation after New Project (inspector stays open)
		if (m_selectedEntity) setOutlineEnabled(m_selectedEntity, false);

		// Set the inspected entity, before trying to setup its sections
		m_selectedEntity = entity;
		m_nodeInspectors.clear();
		if (!entity) return;

		setOutlineEnabled(entity, true);

		// Set up a section for the entity itself, then one for each component it has.
		m_nodeInspectors.push_back(std::make_unique<NodeInspector_<GameEntity>>(entity));
		if (Scene *scene = Scene::s_activeScene)
		{
			if (entity == scene->root())
			{
				m_nodeInspectors.push_back(std::make_unique<NodeInspector_<Scene>>(scene));
			}
		}

		tryAddSection<CameraComponent>();
		tryAddSection<DirectionalLightComponent>();
		tryAddSection<PointLightComponent>();
		tryAddSection<AudioComponent>();
		tryAddSection<SpriteComponent>();
		tryAddSection<ModelComponent>();
	}


	void Inspector_::drawPanel()
	{
		if (m_selectedEntity)
		{
			// Draw all node inspector sections
			for (const auto &nodeInspector : m_nodeInspectors)
			{
				nodeInspector->draw();
			}
		}
		else
		{
			m_nodeInspectors.clear();
		}
	}
}
