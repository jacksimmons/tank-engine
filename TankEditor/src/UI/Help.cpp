#include <imgui.h>
#include <Colours.h>
#include "Help.h"


namespace Tank::Editor
{
	const WindowOpts WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		true,
		false
	};


	Help::Help(entt::entity handle, Scene *scene) : Window(handle, scene, WINDOW_OPTS)
	{
	}


	void Help::drawPanel()
	{
		ImGui::TextColored(Colour::TITLE, "Global Keybinds");
		ImGui::TextWrapped(
			"Ctrl+Z - Undo\n"
			"Ctrl+Y - Redo"
		);

		ImGui::TextColored(Colour::TITLE, "SceneView Keybinds");
		ImGui::TextWrapped(
			"F1 - Cycle glPolygonMode [=FILL], LINE, POINT\n"
			"F2 - Cycle glCullFace [=BACK], FRONT, FRONT_AND_BACK\n"
			"F3 - Cycle glFrontFace (winding order) [=CCW], CW\n"
			"F4 - Cycle glDepthFunc comparison [=LESS], NEVER, ALWAYS, LEQUAL, EQUAL, GREATER, GEQUAL, NOTEQUAL\n"
			"F5 - Cycle glBlendFunc sfactor ZERO, ONE, ...\n"
			"F6 - Cycle glBlendFunc dfactor ZERO, ONE, ...\n"
			"(x)AD (y)WS (z)QE - Camera pan, axis in brackets\n"
			"(x)JL (y)IK (z)UO - Camera rotation, axis in brackets"
		);
	}
}
