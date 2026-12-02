#include <imgui.h>
#include <Widget.h>
#include <Colours.h>
#include <scene/GameEntity.h>
#include <components/Transform.h>
#include <Transformation.h>
#include <components/Camera.h>
#include <scene/Scene.h>
#include <scripting/Script.h>
#include <ui/inspector/schema/SchemaPrimitive.h>
#include <ui/inspector/schema/SchemaGlm.h>
#include <transformations/ModelMatrix.hpp>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// <summary>
	/// Draws inspector section that is present for all Nodes.
	/// </summary>
	template <>
	void NodeInspector_<GameEntity>::draw()
	{
		TransformComponent &transform = m_node->transform();
		const glm::mat4 worldMatrix = ModelMatrix::world(transform);

		Schema::draw(m_node->isEnabled(), "Enabled", [this](bool val) { m_node->setEnabled(val); });
		Schema::draw(m_node->isVisible(), "Visible", [this](bool val) { m_node->setVisible(val); });

		ImGui::TextColored(Tank::Colour::TITLE, "Name");
		Tank::Widget::textInput("##Inspector_Name", m_node->name(),
			[this](const std::string &newName)
			{
				if (newName != m_node->name()) m_node->setName(newName);
			}
		);

		if (ImGui::Button("<Snap To>"))
		{
			auto cam = Tank::Scene::s_activeScene->activeCamera;
			if (cam != nullptr)
			{
				glm::mat4 worldMatrix = worldMatrix;
				cam->camera.setPosition(Tank::mat4::getTranslation(worldMatrix));
				cam->camera.setRotation(Tank::mat4::getRotation(worldMatrix));
			}
		}

		ImGui::TextColored(Tank::Colour::TITLE, "Transform");
		Schema::draw(transform, "Model Matrix");
		Schema::draw(transform.translation, "Translation", [&transform](const glm::vec3 &val)
		{
			transform.translation = val;
		});
		Schema::draw(transform.scale, "Scale", [&transform](const glm::vec3 &val)
		{
			transform.scale = val;
		});
		Schema::draw(glm::eulerAngles(transform.rotation), "Rotation (Euler Angles)", [&transform](const glm::vec3 &val)
		{
			transform.rotation = glm::quat(val);
		});

		ImGui::TextColored(Colour::TITLE, "Scripts");
		std::vector<Res> scriptPaths = m_node->getScriptPaths();
		if (scriptPaths.empty())
		{
			ImGui::TextColored(Colour::DISABLED, "None");
		}

		std::optional<Res> toDetach = std::nullopt;
		for (const Res &path : scriptPaths)
		{
			ImGui::Text(Res::encode(path).c_str());
			
			ImGui::SameLine();
			if (ImGui::Button("Open in VSCode"))
			{
				system(std::format("code {}", path.resolvePathStr()).c_str());
			}

			ImGui::SameLine();
			if (ImGui::Button("Detach"))
			{
				m_node->removeScript(path);
			}
		}

		// Allow user to add a new script
		Widget::textInput(
			"##Inspector_Add_Script",
			"Add Script",
			[this, &scriptPaths](std::string newPath)
			{
				auto script = Script::createScript(m_node, Res::decode(newPath));
				if (!script.has_value()) return;

				// Check if script already exists on this node, and we need to update it
				TE_INFO(newPath);
				for (auto it = scriptPaths.begin(); it != scriptPaths.end(); ++it)
				{
					TE_INFO(Res::encode(*it));
					if (Res::encode(*it) == newPath)
					{
						m_node->addScript(std::move(script.value()));
						return;
					}
				}
				
				m_node->addScript(std::move(script.value()));
			},
			"",
			ImGuiInputTextFlags_EnterReturnsTrue
		);
	}
}
