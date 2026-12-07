#pragma once
#include "UI/Window.h"


namespace Tank::Editor
{
	class Console_ final : public Window
	{
		friend class EditorApp;
		friend class ProjectMenuBar_;
		friend class EditorScene;
	private:
		struct ConsoleCommand
		{
			std::string name;
			std::function<void()> callback;
		};

		std::vector<std::function<void()>> m_lines;
		std::vector<ConsoleCommand> m_commands;

		Console_(entt::entity handle, Scene *scene);
	public:
		virtual void drawPanel() override;

		void addLine(std::function<void()> line);
		void addColouredTextLine(ImVec4 colour, std::string text);
	};
}