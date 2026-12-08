#include <imgui.h>
#include <Colours.h>
#include <Components/Sprite.h>
#include <UI/Assets.h>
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
		ImGui::TextUnformatted(Res::encode(m_node->getTexPath()).c_str());

		// Allow user to change the texture, by dropping one from the Assets window.
		if (std::optional<Res> dropped = assetDropZone(AssetType::Texture))
		{
			m_node->setTexPath(dropped.value());
		}
	}
}
