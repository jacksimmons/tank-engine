#include <algorithm>
#include <imgui.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_context.h>
#include <Log.h>
#include <Editor.h>
#include <UI/Console.h>
#include <UI/LogHistory.h>
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor::UITests
{
	void registerConsoleTests(ImGuiTestEngine *engine, EditorApp &editor)
	{
		// The Console records what's logged by severity, as a line per line of each message.
		// Each severity's button hides and shows its lines, and Clear forgets them all.
		ImGuiTest *test = IM_REGISTER_TEST(engine, "console", "severity_buttons_and_clear");
		test->TestFunc = [&editor](ImGuiTestContext *ctx)
		{
			const fs::path project = copyDemoProject();
			IM_CHECK(!project.empty());
			{
				DialogAnswer answer(project);
				ctx->SetRef("##MainMenuBar");
				ctx->MenuClick("File/Open Project");
				// Projects are loaded at the start of the next frame, so wait until the frame after that.
				ctx->Yield(2);
			}
			IM_CHECK(editor.getProjRoot() != nullptr);
			const auto *console = dynamic_cast<Console *>(editor.getProjRoot()->transform().getChild("Console"));
			IM_CHECK(console != nullptr);

			// Messages are added to the Console's lines when it's next drawn.
			TE_INFO("Console test > info");
			TE_CORE_WARN("Console test > warning,\nover two lines");
			ctx->Yield();

			const std::deque<LogHistory::Line> &lines = LogHistory::get().lines();
			const auto endsWith = [](std::string_view text)
			{
				return [text](const LogHistory::Line &line) { return line.text.ends_with(text); };
			};
			const auto info = std::ranges::find_if(lines, endsWith("APPLICATION: Console test > info"));
			IM_CHECK(info != lines.end());
			IM_CHECK(info->severity == LogSeverity::Info);
			const auto warning = std::ranges::find_if(lines, endsWith("TANK: Console test > warning,"));
			IM_CHECK(warning != lines.end());
			IM_CHECK(warning->severity == LogSeverity::Warn);
			// The warning's second line is the next line.
			IM_CHECK(std::next(warning) != lines.end());
			IM_CHECK(std::next(warning)->text == "over two lines");
			IM_CHECK(std::next(warning)->severity == LogSeverity::Warn);

			// Each severity's button hides its lines, then shows them again.
			// The Console shares its dock node with other windows, so its tab is selected first, to show its buttons.
			const char *const buttons[LOG_SEVERITY_COUNT] = { "Trace", "Info", "Warn", "Error", "Fatal" };
			ctx->WindowFocus("//Console");
			ctx->SetRef("//Console");
			for (std::size_t i = 0; i < LOG_SEVERITY_COUNT; i++)
			{
				const auto severity = static_cast<LogSeverity>(i);
				IM_CHECK(console->isShown(severity));
				ctx->ItemClick(buttons[i]);
				IM_CHECK(!console->isShown(severity));
				ctx->ItemClick(buttons[i]);
				IM_CHECK(console->isShown(severity));
			}

			ctx->ItemClick("Clear");
			IM_CHECK(std::ranges::none_of(LogHistory::get().lines(), endsWith("Console test > info")));
		};
	}
}
