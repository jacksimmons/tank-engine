#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_context.h>
#include <Editor.h>
#include <Project/Export.h>
#include <Scripting/LuaCodegen.h>
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor::UITests
{
	/// @brief The windows that make up a loaded project's UI.
	static const char *const PROJECT_WINDOWS[] = { "Hierarchy", "Inspector", "SceneView", "Assets", "Console" };


	/// @brief Opens a copy of the demo project, with File > Open Project.
	static void openDemoProject(ImGuiTestContext *ctx, EditorApp &editor)
	{
		const fs::path project = copyDemoProject();
		IM_CHECK(!project.empty());

		DialogAnswer answer(project);
		ctx->SetRef("##MainMenuBar");
		ctx->MenuClick("File/Open Project");
		// Projects are loaded at the start of the next frame, so wait until the frame after that.
		ctx->Yield(2);
		IM_CHECK(editor.getProjRoot() != nullptr);
	}


	void registerProjectTests(ImGuiTestEngine *engine, EditorApp &editor)
	{
		// File > Open Project loads the chosen project, and shows its UI.
		ImGuiTest *test = IM_REGISTER_TEST(engine, "project", "open_project");
		test->TestFunc = [&editor](ImGuiTestContext *ctx)
		{
			const fs::path project = copyDemoProject();
			IM_CHECK(!project.empty());

			DialogAnswer answer(project);
			ctx->SetRef("##MainMenuBar");
			ctx->MenuClick("File/Open Project");
			// Projects are loaded at the start of the next frame, so wait until the frame after that.
			ctx->Yield(2);

			// Only one FileDialog so far; it was an OpenDirectory kind; project has loaded successfully.
			IM_CHECK(answer.requested().size() == 1);
			IM_CHECK(answer.requested()[0] == FileDialog::Kind::OpenDirectory);
			IM_CHECK(editor.getProjRoot() != nullptr);
			std::error_code ec;
			IM_CHECK(fs::equivalent(fs::current_path(), project, ec));

			// The Lua API's docs are generated into the project.
			IM_CHECK(fs::is_regular_file(project / LuaCodegen::DOCS_DIR / "Vec3.lua"));
			IM_CHECK(fs::is_regular_file(project / LuaCodegen::DOCS_DIR / "Time.lua"));

			// Check all windows are shown
			for (const char *name : PROJECT_WINDOWS)
			{
				// "//" makes the window's name absolute, rather than relative to the menu bar.
				const ImGuiWindow *window = ctx->GetWindowByRef(std::format("//{}", name).c_str());
				if (window == nullptr || !window->WasActive) IM_ERRORF("The %s window isn't shown.", name);
			}
		};

		// Cancelling File > Open Project keeps the current project (or lack of one).
		test = IM_REGISTER_TEST(engine, "project", "open_project_cancelled");
		test->TestFunc = [&editor](ImGuiTestContext *ctx)
		{
			const GameEntity *projRoot = editor.getProjRoot();
			const fs::path cwd = fs::current_path();

			DialogAnswer answer({});
			ctx->SetRef("##MainMenuBar");
			ctx->MenuClick("File/Open Project");
			ctx->Yield(2);

			IM_CHECK(answer.requested().size() == 1);
			IM_CHECK(editor.getProjRoot() == projRoot);
			IM_CHECK(fs::current_path() == cwd);
		};

		// File > Export Project > Export... exports the project for the editor's own platform (the default).
		test = IM_REGISTER_TEST(engine, "project", "export_project");
		test->TestFunc = [&editor](ImGuiTestContext *ctx)
		{
			openDemoProject(ctx, editor);
			const fs::path exportDir = getTempDir() / "export-host";

			DialogAnswer answer(exportDir);
			ctx->SetRef("##MainMenuBar");
			ctx->MenuClick("File/Export Project/Export...");
			ctx->Yield();

			IM_CHECK(answer.requested().size() == 1);
			IM_CHECK(fs::is_regular_file(exportDir / Export::playerFile(Export::hostPlatform())));
			IM_CHECK(fs::is_regular_file(exportDir / "assets" / "scene.json"));
		};

		// Exporting for another platform without its player runtime fails, and writes nothing.
		test = IM_REGISTER_TEST(engine, "project", "export_project_other_platform_without_runtime");
		test->TestFunc = [&editor](ImGuiTestContext *ctx)
		{
			const Export::Platform other = Export::hostPlatform() == Export::Platform::WindowsX64 ?
				Export::Platform::LinuxX64 : Export::Platform::WindowsX64;
			if (fs::exists(Export::runtimeDir(other)))
			{
				ctx->LogWarning("Skipped, as the editor has a player runtime for %s.", std::string(Export::platformName(other)).c_str());
				return;
			}

			openDemoProject(ctx, editor);
			const fs::path exportDir = getTempDir() / "export-other";

			DialogAnswer answer(exportDir);
			ctx->SetRef("##MainMenuBar");
			ctx->MenuAction(ImGuiTestAction_Open, "File/Export Project");
			// The Export Project menu is the second menu open (after File).
			ctx->SetRef("//##Menu_01");
			ctx->ComboClick(std::format("Platform/{}", Export::platformName(other)).c_str());
			ctx->ItemClick("Export...");
			ctx->Yield();

			IM_CHECK(answer.requested().size() == 1);
			IM_CHECK(!fs::exists(exportDir));
		};
	}
}
