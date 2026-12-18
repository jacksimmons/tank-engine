#include <imgui.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_ui.h>
#include <Log.h>
#include <Editor.h>
#include <UI/FileDialog.h>
#include "UITestRunner.h"
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor
{
	std::optional<UITestRunner::Request> UITestRunner::parseArgs(const std::vector<std::string> &args)
	{
		const std::string runAll = "--ui-tests";
		const std::string runFiltered = "--ui-tests=";

		for (const std::string &arg : args)
		{
			if (arg == runAll) return Request { Mode::RunAll, "" };
			if (arg.starts_with(runFiltered)) return Request { Mode::RunAll, arg.substr(runFiltered.size()) };
			if (arg == "--ui-tests-gui") return Request { Mode::Interactive, "" };
		}
		return std::nullopt;
	}


	UITestRunner::UITestRunner(EditorApp &editor, const Request &request) : m_editor(editor), m_mode(request.mode)
	{
		// Tests mustn't depend on (or overwrite) the user's saved window layout, so always start from the default.
		ImGui::GetIO().IniFilename = nullptr;

		// Clear out temporary files left by previous runs. Errors are ignored.
		std::error_code ec;
		fs::remove_all(UITests::getTempDir(), ec);

		if (m_mode == Mode::RunAll)
		{
			// Any dialog a test doesn't answer (see UITests::DialogAnswer) is cancelled, as otherwise
			// the dialog would wait forever, and never receive input.
			FileDialog::exchangeTestHandler([](FileDialog::Kind)
			{
				TE_ERROR("A UI test opened a file dialog without answering it - cancelling it.");
				return fs::path();
			});
		}

		m_engine = ImGuiTestEngine_CreateContext();
		ImGuiTestEngineIO &io = ImGuiTestEngine_GetIO(m_engine);
		// The test engine's settings aren't saved.
		// This allows it to be destroyed before the ImGui context, which is necessary as
		// ImGui context is destroyed in Application, a superclass of Editor.
		io.ConfigSavedSettings = false;
		io.ConfigVerboseLevel = ImGuiTestVerboseLevel_Info;
		io.ConfigVerboseLevelOnError = ImGuiTestVerboseLevel_Debug;
		io.ConfigLogToTTY = true;
		io.ConfigRunSpeed = (m_mode == Mode::RunAll) ? ImGuiTestRunSpeed_Fast : ImGuiTestRunSpeed_Normal;

		ImGuiTestEngine_Start(m_engine, ImGui::GetCurrentContext());
		UITests::registerProjectTests(m_engine, editor);
		UITests::registerPlayModeTests(m_engine, editor);
		UITests::registerConsoleTests(m_engine, editor);
		UITests::registerHelpTests(m_engine, editor);
		UITests::registerProfilerTests(m_engine, editor);

		if (m_mode == Mode::RunAll)
		{
			const char *filter = request.filter.empty() ? nullptr : request.filter.c_str();
			ImGuiTestEngine_QueueTests(m_engine, ImGuiTestGroup_Tests, filter, ImGuiTestRunFlags_RunFromCommandLine);
		}
	}


	UITestRunner::~UITestRunner()
	{
		ImGuiTestEngine_Stop(m_engine);
		ImGuiTestEngine_DestroyContext(m_engine);
		// Restore FileDialog to normal - using real dialogs again.
		FileDialog::exchangeTestHandler(nullptr);
	}


	void UITestRunner::update()
	{
		if (m_mode == Mode::Interactive)
		{
			if (m_windowOpen) ImGuiTestEngine_ShowTestEngineWindows(m_engine, &m_windowOpen);
			return;
		}

		// If test completion has already been shown (m_finished), or tests are incomplete
		// (test queue is not empty), don't show test completions.
		if (m_finished || !ImGuiTestEngine_IsTestQueueEmpty(m_engine)) return;
		m_finished = true;

		int tested = 0;
		int passed = 0;
		ImGuiTestEngine_GetResult(m_engine, tested, passed);
		if (tested == 0) TE_ERROR("No UI tests matched the filter.");
		else TE_INFO(std::format("UI tests: {} of {} passed.", passed, tested));

		// Running no tests counts as failing, so a mistyped filter isn't mistaken for success.
		m_editor.close((tested > 0 && passed == tested) ? 0 : 1);
	}
}
