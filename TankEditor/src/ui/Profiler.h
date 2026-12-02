#pragma once
#include "ui/Window.h"


namespace Tank::Editor
{
	class Profiler_ : public Window
	{
		friend class EditorApp;
		friend class ProjectMenuBar_;
	public:
		Profiler_(entt::entity handle, Scene *scene);
		virtual void drawPanel() override;
	};
}