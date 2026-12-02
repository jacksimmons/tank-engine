#include <imgui.h>
#include <Colours.h>
#include <Widget.h>
#include <components/Sprite.h>
#include <ui/FileDialog.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	/// <summary>
	/// Draws inspector section for a SpriteComponent.
	/// </summary>
	template <>
	void NodeInspector_<SpriteComponent>::draw()
	{
		ImGui::TextColored(Colour::TITLE, "Sprite Texture");
		std::string texPath = Res::encode(m_node->getTexPath());
		Widget::textInput(
			"##Inspector_Sprite_Texture",
			texPath,
			[this, &texPath](const std::string &modified)
			{
				if (modified == texPath) return;
				m_node->setTexPath(Resource::decode(modified));
			},
			texPath
		);

		ImGui::SameLine();
		if (ImGui::SmallButton("..."))
		{
			fs::path path = FileDialog::open(FileDialog::Target::File);
			if (!path.empty())
			{
				m_node->setTexPath(path);
			}
		}
	}
}
