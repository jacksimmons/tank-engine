#pragma once
#include <optional>


struct ImGuiTestEngine;


namespace Tank::Editor
{
	class EditorApp;


	/// @brief Runs the editor's automated UI tests, with Dear ImGui Test Engine (include/imgui_test_engine).
	/// Tests drive the editor's real UI by simulating mouse and keyboard input, one frame at a time.
	/// Each test file in this folder registers its tests in Tests.h.
	///
	/// Started from the command line via:
	/// - `--ui-tests` runs every test, then exits with code 0 if they all passed (1 otherwise).
	///   `--ui-tests=<filter>` runs only the tests matching `filter` (e.g. `project` or `open_project`).
	/// - `--ui-tests-gui` shows the Test Engine window, to run tests by hand and watch them.
	class UITestRunner
	{
	public:
		enum class Mode
		{
			/// @brief Runs the tests, then closes the editor with the result as its exit code.
			RunAll,
			/// @brief Shows the Test Engine window.
			Interactive
		};

	private:
		EditorApp &m_editor;
		Mode m_mode;
		ImGuiTestEngine *m_engine;
		/// @brief Whether the Test Engine window is open (Interactive mode only).
		bool m_windowOpen = true;
		/// @brief Whether the queued tests have all finished (RunAll mode only).
		bool m_finished = false;

	public:
		/// @brief Request made by command line args - the test mode,
		/// and the filter for which tests to run (RunAll mode only).
		struct Request
		{
			Mode mode;
			std::string filter;
		};

		/// @brief Returns the test run requested by the command-line arguments `args`, if any.
		static std::optional<Request> parseArgs(const std::vector<std::string> &args);

		/// @brief Starts the test engine on the current ImGui context, and (in RunAll mode) queues the tests.
		/// Must be constructed before the first ImGui frame.
		UITestRunner(EditorApp &editor, const Request &request);
		~UITestRunner();
		UITestRunner(const UITestRunner &) = delete;
		UITestRunner &operator=(const UITestRunner &) = delete;

		/// @brief Shows the Test Engine window (Interactive mode), or closes the editor once the tests are done (RunAll mode).
		/// Must be called once per frame, inside the ImGui frame.
		void update();
	};
}
