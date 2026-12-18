#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_context.h>
#include <Editor.h>
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor::UITests
{
	void registerHelpTests(ImGuiTestEngine *engine, EditorApp &editor)
	{
		// View > Help opens the Help window, which can then be closed.
		ImGuiTest *test = IM_REGISTER_TEST(engine, "help", "open_and_close");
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
			// Help isn't part of the default layout.
			IM_CHECK(editor.getProjRoot()->transform().getChild("Help") == nullptr);

			ctx->MenuClick("View/Help");
			// New windows are drawn from their parent's next update.
			ctx->Yield(3);
			IM_CHECK(editor.getProjRoot()->transform().getChild("Help") != nullptr);
			const ImGuiWindow *window = ctx->GetWindowByRef("//Help");
			IM_CHECK(window != nullptr && window->WasActive);

			ctx->WindowClose("//Help");
			// Closed windows are removed in their parent's next update.
			ctx->Yield(2);
			IM_CHECK(editor.getProjRoot()->transform().getChild("Help") == nullptr);
		};
	}
}
