#pragma once
#include "MenuBar.h"


namespace Tank::Editor
{
	class GlobalMenuBar_ final : public _MenuBar
	{
	private:
		void drawFile();
		void drawSystem();
	public:
		GlobalMenuBar_(entt::entity handle, Scene *scene, EditorApp &editor) : _MenuBar(handle, scene, editor) {}

		void drawMainMenuBar() override;
	};
}