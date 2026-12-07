#pragma once
#include "MenuBar.h"


namespace Tank::Editor
{
	class EditorApp;
	class ProjectMenuBar_ final : public _MenuBar
	{
	private:
		void drawFile();
		void drawEdit();
		void drawView();

		bool spawnerMenuItem(const std::string &nodeName);
	public:
		ProjectMenuBar_(entt::entity handle, Scene *scene, EditorApp &editor) : _MenuBar(handle, scene, editor) {}
		
		void drawMainMenuBar() override;
	};
}