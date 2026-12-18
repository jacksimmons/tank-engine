#pragma once


struct ImGuiTestEngine;


namespace Tank::Editor
{
	class EditorApp;
}


/// @brief Each UI test file registers its tests with one of these functions, which UITestRunner then calls.
/// Tests are registered with IM_REGISTER_TEST(engine, category, name).
/// They are then given a TestFunc and ImGuiTestContext, which drive the UI.
namespace Tank::Editor::UITests
{
	/// @brief Tests for creating and opening projects.
	void registerProjectTests(ImGuiTestEngine *engine, EditorApp &editor);
	/// @brief Tests for Play Mode (starting and stopping the scene's scripts).
	void registerPlayModeTests(ImGuiTestEngine *engine, EditorApp &editor);
	/// @brief Tests for the Console window (showing and filtering what's logged).
	void registerConsoleTests(ImGuiTestEngine *engine, EditorApp &editor);
	/// @brief Tests for the Help window.
	void registerHelpTests(ImGuiTestEngine *engine, EditorApp &editor);
	/// @brief Tests for the scene view's gizmos.
	void registerGizmoTests(ImGuiTestEngine *engine, EditorApp &editor);
}
