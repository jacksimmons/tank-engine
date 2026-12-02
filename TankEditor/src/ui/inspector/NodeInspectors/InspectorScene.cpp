#include <imgui.h>
#include <Colours.h>
#include <scene/Scene.h>
#include <components/Camera.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// <summary>
	/// Draws a section specifically for the scene: choosing which camera is active.
	/// </summary>
	template <>
	void NodeInspector_<Scene>::draw()
	{
		// Every entity in the scene with a camera can be made the active camera.
		std::vector<GameEntity *> cameraEntities;
		m_node->root()->transform().forEachDescendant([&cameraEntities](GameEntity *entity)
		{
			if (entity->hasComponent<CameraComponent>()) cameraEntities.push_back(entity);
		});

		// Find the entity that owns the active camera, to name it.
		GameEntity *activeEntity = nullptr;
		for (GameEntity *entity : cameraEntities)
		{
			if (&entity->getComponent<CameraComponent>() == m_node->activeCamera) activeEntity = entity;
		}

		ImGui::TextColored(Colour::TITLE, "Active Camera");
		if (activeEntity)
		{
			ImGui::TextColored(Colour::NORMAL, activeEntity->name().c_str());
		}
		else
		{
			ImGui::TextColored(Colour::DISABLED, "NULL");
		}
		ImGui::SameLine();

		// Clicking on this button lists all cameras in the scene.
		if (ImGui::SmallButton("Set##INSPECTOR_SCENE_SET_CAM"))
		{
			ImGui::OpenPopup("##INSPECTOR_SCENE_SET_CAM_LIST");
		}

		if (ImGui::BeginPopup("##INSPECTOR_SCENE_SET_CAM_LIST"))
		{
			for (GameEntity *entity : cameraEntities)
			{
				if (ImGui::Button((entity->name() + "##INSPECTOR_SCENE_SET_CAM_LIST_BTN").c_str()))
				{
					m_node->activeCamera = &entity->getComponent<CameraComponent>();
				}
			}

			ImGui::EndPopup();
		}
	}
}
