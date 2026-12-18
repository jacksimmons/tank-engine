#pragma once
#include <Project/Export.h>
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
		/// @brief Draws the Export Project menu's contents. Returns whether "Export..." was clicked.
		bool drawExport();

		bool spawnerMenuItem(const std::string &nodeName);

		/// @brief The platform that Export Project exports to.
		Export::Platform m_exportPlatform = Export::hostPlatform();
	public:
		ProjectMenuBar_(entt::entity handle, Scene *scene, EditorApp &editor) : _MenuBar(handle, scene, editor) {}
		
		void drawMainMenuBar() override;
	};
}