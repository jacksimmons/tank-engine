#include <imgui.h>
#include <glm/gtx/string_cast.hpp>
#include <Widget.h>
#include <Colours.h>
#include <Scene/Scene.h>
#include <Components/Camera.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// <summary>
	/// Draws inspector section that is present for all Cameras.
	/// </summary>
	template <>
	void NodeInspector_<CameraComponent>::draw()
	{
		ImGui::TextColored(Colour::TITLE, "Camera Eye");
		glm::vec3 eye = m_node->camera.getTransformedEye();
		ImGui::Text(glm::to_string(eye).c_str());

		ImGui::TextColored(Colour::TITLE, "Camera Centre");
		glm::vec3 centre = m_node->camera.getTransformedCentre();
		ImGui::Text(glm::to_string(centre).c_str());

		ImGui::TextColored(Colour::TITLE, "Camera Up");
		glm::vec3 up = m_node->camera.getTransformedUp();
		ImGui::Text(glm::to_string(up).c_str());

		ImGui::TextColored(Colour::TITLE, "Camera Pan Speed");
		Widget::floatInput("##Inspector_Camera_PanSpd", m_node->panSpeed, [this](float modified) { m_node->panSpeed = modified; });

		ImGui::TextColored(Colour::TITLE, "Camera Rotation Speed");
		Widget::floatInput("##Inspector_Camera_RotSpd", m_node->rotationSpeed, [this](float modified) { m_node->rotationSpeed = modified; });

		ImGui::TextColored(Colour::TITLE, "Culling Distance");
		ImGui::Text("Near"); ImGui::SameLine();
		Widget::floatInput("##Inspector_Camera_CullNear", m_node->camera.cullNear, [this](float modified) { m_node->camera.cullNear = modified; });
		ImGui::Text("Far"); ImGui::SameLine();
		Widget::floatInput("##Inspector_Camera_CullFar", m_node->camera.cullFar, [this](float modified) { m_node->camera.cullFar = modified; });
	}
}
