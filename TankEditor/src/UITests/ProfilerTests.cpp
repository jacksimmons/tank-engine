#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_context.h>
#include <Editor.h>
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor::UITests
{
	void registerProfilerTests(ImGuiTestEngine *engine, EditorApp &editor)
	{
		// View > Profiler opens the Profiler window, which measures memory every frame while open.
		ImGuiTest *test = IM_REGISTER_TEST(engine, "profiler", "open_and_close");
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
			// The Profiler isn't part of the default layout.
			IM_CHECK(editor.getProjRoot()->transform().getChild("Profiler") == nullptr);

			ctx->MenuClick("View/Profiler");
			// New windows are drawn from their parent's next update. Draw a few frames of it.
			ctx->Yield(5);
			IM_CHECK(editor.getProjRoot()->transform().getChild("Profiler") != nullptr);
			const ImGuiWindow *window = ctx->GetWindowByRef("//Profiler");
			IM_CHECK(window != nullptr && window->WasActive);

			ctx->WindowClose("//Profiler");
			// Closed windows are removed in their parent's next update.
			ctx->Yield(2);
			IM_CHECK(editor.getProjRoot()->transform().getChild("Profiler") == nullptr);
		};
	}
}
