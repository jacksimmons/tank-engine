#include <imgui.h>
#include <Widget.h>
#include <Colours.h>
#include <Components/Audio.h>
#include <UI/FileDialog.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// <summary>
	/// Draws inspector section for an AudioComponent.
	/// </summary>
	template <>
	void NodeInspector_<AudioComponent>::draw()
	{
		ImGui::TextColored(Colour::TITLE, "Audio File");
		std::string audioPath = Res::encode(m_node->audioPath);
		Widget::textInput(
			"##Inspector_Audio_File",
			audioPath,
			[this, &audioPath](const std::string &modified)
			{
				if (modified == audioPath) return;
				m_node->audioPath = Resource::decode(modified);
				m_node->updateSound();
			},
			audioPath
		);

		ImGui::SameLine();
		if (ImGui::SmallButton("..."))
		{
			fs::path path = FileDialog::open(FileDialog::Kind::OpenFile);
			if (!path.empty())
			{
				m_node->audioPath = path;
				m_node->updateSound();
			}
		}

		ImGui::SameLine();
		if (ImGui::SmallButton("Play"))
		{
			m_node->play();
		}
	}
}
