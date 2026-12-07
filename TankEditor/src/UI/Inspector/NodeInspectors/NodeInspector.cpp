#include <algorithm>
#include <imgui.h>
#include <imgui_internal.h>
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
#include <Transformations/VectorSpaces.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// @brief Draws a box (filling the available width) that accepts script assets via drag and drop from the Assets window.
	/// @return The path of the script dropped onto the box this frame, if any.
	static std::optional<Res> scriptDropZone()
	{
		const ImVec2 size(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() * 1.5f);
		ImGui::InvisibleButton("##Inspector_Script_Drop", size);
		const ImVec2 min = ImGui::GetItemRectMin();
		const ImVec2 max = ImGui::GetItemRectMax();

		// Outline the box, with its hint text centred within it.
		ImDrawList *drawList = ImGui::GetWindowDrawList();
		drawList->AddRect(min, max, Colour::DISABLED, ImGui::GetStyle().FrameRounding);

		// The hint is kept inside the box's padding.
		// if it's too wide to fit, it is truncated with an ellipsis.
		const char *hint = "Drop a script here from Assets";
		const ImVec2 hintSize = ImGui::CalcTextSize(hint);
		const float padding = ImGui::GetStyle().FramePadding.x;
		const float innerMinX = min.x + padding;
		const float innerMaxX = std::max(innerMinX, max.x - padding);
		const float hintX = std::max(innerMinX, min.x + (size.x - hintSize.x) / 2);
		const float hintY = min.y + (size.y - hintSize.y) / 2;

		ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)Colour::DISABLED);
		ImGui::RenderTextEllipsis(
			drawList,
			ImVec2(hintX, hintY), ImVec2(innerMaxX, hintY + hintSize.y),
			innerMaxX, innerMaxX,
			hint, nullptr, &hintSize
		);
		ImGui::PopStyleColor();

		std::optional<Res> dropped = std::nullopt;
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload *p = ImGui::AcceptDragDropPayload(SCRIPT_ASSET_PAYLOAD_TYPE))
			{
				dropped = Res::decode((const char *)p->Data);
			}
			ImGui::EndDragDropTarget();
		}

		return dropped;
	}


	/// <summary>
	/// Draws inspector section that is present for all Nodes.
	/// </summary>
	template <>
	void NodeInspector_<GameEntity>::draw()
	{
		TransformComponent &transform = m_node->transform();
		const glm::mat4 worldMatrix = VectorSpaces::modelToWorld(transform);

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
		if (std::optional<Res> dropped = scriptDropZone())
		{
			if (auto script = Script::createScript(m_node, dropped.value()))
			{
				m_node->addScript(std::move(script.value()));
			}
		}
	}
}
