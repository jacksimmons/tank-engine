#include <imgui.h>
#include <Widget.h>
#include <Colours.h>
#include <Scene/GameEntity.h>
#include <Components/Transform.h>
#include <Transformation.h>
#include <Components/Camera.h>
#include <Scene/Scene.h>
#include <Scripting/Script.h>
#include <UI/Inspector/Schema/SchemaPrimitive.h>
#include <UI/Inspector/Schema/SchemaGlm.h>
#include <UI/Assets.h>
#include <Transformations/MatrixTransformations.h>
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
		const glm::mat4 worldMatrix = Matrix::modelToWorld(transform);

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

		for (size_t i = 0; i < scriptPaths.size(); ++i)
		{
			const Res &path = scriptPaths[i];
			// Each row's buttons need their own IDs, as they share labels.
			ImGui::PushID((int)i);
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
			ImGui::PopID();
		}

		// Allow user to attach a new script, by dropping one from the Assets window.
		if (std::optional<Res> dropped = assetDropZone(AssetType::Script))
		{
			if (auto script = Script::createScript(m_node, dropped.value()))
			{
				m_node->addScript(std::move(script.value()));
			}
		}
	}
}
