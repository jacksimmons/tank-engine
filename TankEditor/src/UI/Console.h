#pragma once
#include <array>
#include "UI/Window.h"
#include "UI/LogHistory.h"


namespace Tank::Editor
{
	/// @brief Displays the engine and editor log output, as printed to the terminal (see LogHistory).
	/// 
	/// Lines are coloured by severity, and each severity has a button that shows or hides its lines.
	class Console final : public Window
	{
		friend class EditorApp;
		friend class ProjectMenuBar_;
		friend class EditorScene;
	private:
		/// @brief Whether the lines of each severity are shown, indexed by LogSeverity.
		std::array<bool, LOG_SEVERITY_COUNT> m_shownSeverities;
		/// @brief The indices (in LogHistory::lines) of the lines being shown.
		/// Only used while drawing, but kept between frames to reuse its memory.
		std::vector<int> m_shownLines;

		Console(entt::entity handle, Scene *scene);

		/// @brief Draws the button that shows or hides the lines of `severity`.
		void drawSeverityButton(LogSeverity severity);
		/// @brief Draws the shown lines in `lines`. Keeps the newest line in view, unless scrolled up.
		void drawLines(const std::deque<LogHistory::Line> &lines);
	public:
		virtual void drawPanel() override;

		/// @brief Whether the lines of `severity` are shown.
		bool isShown(LogSeverity severity) const { return m_shownSeverities[static_cast<std::size_t>(severity)]; }
	};
}