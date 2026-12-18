#include <imgui.h>
#include <imgui_internal.h>
#include "Console.h"


namespace Tank::Editor
{
	const WindowOpts WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		true,
		// Only the lines scroll (see drawLines), not the whole window.
		false
	};


	/// @brief How a severity's lines, and its button, look.
	struct SeverityStyle
	{
		const char *name;
		ImVec4 text;
		/// @brief Drawn behind the text, unless transparent.
		ImVec4 background;
	};

	/// @brief Each severity's style, indexed by LogSeverity.
	/// The colours are the terminal's (from spdlog's colour sinks), as Windows Terminal's default colour scheme shows them.
	static const SeverityStyle SEVERITY_STYLES[LOG_SEVERITY_COUNT] = {
		{ "Trace", ImColor(204, 204, 204), ImVec4() },
		{ "Info", ImColor(19, 161, 14), ImVec4() },
		{ "Warn", ImColor(249, 241, 165), ImVec4() },
		{ "Error", ImColor(231, 72, 86), ImVec4() },
		{ "Fatal", ImColor(242, 242, 242), ImColor(197, 15, 31) },
	};


	static const SeverityStyle &getStyle(LogSeverity severity)
	{
		return SEVERITY_STYLES[static_cast<std::size_t>(severity)];
	}


	/// @brief Draws `line`, coloured by its severity.
	static void drawLine(const LogHistory::Line &line)
	{
		const SeverityStyle &style = getStyle(line.severity);
		const char *begin = line.text.data();
		const char *end = begin + line.text.size();

		if (style.background.w > 0)
		{
			const ImVec2 min = ImGui::GetCursorScreenPos();
			const ImVec2 size = ImGui::CalcTextSize(begin, end);
			ImGui::GetWindowDrawList()->AddRectFilled(min, ImVec2(min.x + size.x, min.y + size.y), ImGui::GetColorU32(style.background));
		}

		ImGui::PushStyleColor(ImGuiCol_Text, style.text);
		ImGui::TextUnformatted(begin, end);
		ImGui::PopStyleColor();
	}


	Console::Console(entt::entity handle, Scene *scene) : Window(handle, scene, WINDOW_OPTS)
	{
		m_shownSeverities.fill(true);
	}


	void Console::drawPanel()
	{
		LogHistory &history = LogHistory::get();
		history.update();

		if (ImGui::Button("Clear")) history.clear();
		ImGui::SameLine();
		ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
		for (std::size_t i = 0; i < LOG_SEVERITY_COUNT; i++)
		{
			ImGui::SameLine();
			drawSeverityButton(static_cast<LogSeverity>(i));
		}

		ImGui::Separator();
		drawLines(history.lines());
	}


	void Console::drawSeverityButton(LogSeverity severity)
	{
		const SeverityStyle &style = getStyle(severity);
		bool &shown = m_shownSeverities[static_cast<std::size_t>(severity)];
		// Clicking the button changes `shown` later, so choose the style based on `shown` as it is right now.
		const bool wasShown = shown;

		// A shown severity's button looks like its lines. A hidden severity's button is greyed out, with no background.
		if (wasShown)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, style.text);
			ImGui::PushStyleColor(ImGuiCol_Button, style.background.w > 0 ? style.background : ImGui::GetStyleColorVec4(ImGuiCol_Button));
		}
		else
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
		}

		if (ImGui::Button(style.name)) shown = !shown;
		ImGui::PopStyleColor(2);
		ImGui::SetItemTooltip(wasShown ? "Hide %s logs" : "Show %s logs", style.name);
	}


	void Console::drawLines(const std::deque<LogHistory::Line> &lines)
	{
		// In a child window, so the buttons above stay in view as the lines scroll.
		// Long lines aren't wrapped, so that every line is the same height (which the clipper below requires).
		if (ImGui::BeginChild("Lines", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
		{
			m_shownLines.clear();
			for (int i = 0; i < static_cast<int>(lines.size()); i++)
			{
				if (isShown(lines[i].severity)) m_shownLines.push_back(i);
			}

			// Lines are packed closely together, as in a terminal.
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 1));

			// Only the lines in view are drawn.
			ImGuiListClipper clipper;
			clipper.Begin(static_cast<int>(m_shownLines.size()));
			while (clipper.Step())
			{
				for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++)
				{
					drawLine(lines[m_shownLines[i]]);
				}
			}

			ImGui::PopStyleVar();

			// Keep the newest line in view as lines are added, unless scrolled up (e.g. to read older lines).
			// (Snap to bottom)
			if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
		}
		ImGui::EndChild();
	}
}