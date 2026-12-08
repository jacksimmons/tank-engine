#pragma once
#include "UI/Window.h"


namespace Tank::Editor
{
	/// @brief Lists the editor's keybinds.
	class Help final : public Window
	{
		friend class EditorScene;
	private:
		Help(entt::entity handle, Scene *scene);
	public:
		virtual void drawPanel() override;
	};
}
