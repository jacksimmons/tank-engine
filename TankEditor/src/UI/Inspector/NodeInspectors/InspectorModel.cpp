#include <filesystem>
#include <imgui.h>
#include <glad/glad.h>
#include <Colours.h>
#include <Widget.h>
#include <Components/Model.h>
#include <UI/FileDialog.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// <summary>
	/// Draws inspector section for a ModelComponent.
	/// </summary>
	template <>
	void NodeInspector_<ModelComponent>::draw()
	{
		ImGui::TextColored(Colour::TITLE, "Model File");
		std::string modelPath = Res::encode(m_node->getModelPath());
		Widget::textInput(
			"##Inspector_Model_File",
			modelPath,
			[this, &modelPath](const std::string &modified)
			{
				if (modified == modelPath) return;
				m_node->setModelPath(Resource::decode(modified));
				m_node->process();
			},
			modelPath
		);

		ImGui::SameLine();
		if (ImGui::SmallButton("..."))
		{
			fs::path path = FileDialog::open(FileDialog::Kind::OpenDirectory);
			if (!path.empty())
			{
				m_node->setModelPath(path);
				m_node->process();
			}
		}

		std::vector<unsigned> options = { GL_BACK, GL_FRONT, GL_FRONT_AND_BACK };
		std::vector<std::string> optionNames = { "BACK", "FRONT", "FRONT_AND_BACK" };

		ImGui::Text("Cull Face");
		if (ImGui::BeginTable("Select Cull Face", options.size()))
		{
			for (int i = 0; i < options.size(); i++)
			{
				ImGui::TableNextColumn();
				if (ImGui::RadioButton(optionNames[i].c_str(), m_node->cullFace == options[i]))
				{
					m_node->cullFace = options[i];
				}
			}
			ImGui::EndTable();
		}
	}
}
