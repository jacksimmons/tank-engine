#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_context.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Editor.h>
#include <UI/Inspector/Inspector.h>
#include <UI/OperationManagement/TranslateAxisGizmoOperation.h>
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor::UITests
{
	void registerPlayModeTests(ImGuiTestEngine *engine, EditorApp &editor)
	{
		// Stop puts the scene back as it was when Play was pressed, undoing changes made in Play Mode (e.g. by scripts).
		// The editor state and scene from the snapshot are loaded.
		ImGuiTest *test = IM_REGISTER_TEST(engine, "play_mode", "stop_restores_scene");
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

			// These are destroyed when the scene is restored, so aren't used after Stop.
			Scene *scene = Scene::s_activeScene;
			IM_CHECK(scene != nullptr);
			GameEntity *player = scene->root()->transform().getChild("Player");
			GameEntity *doom = scene->root()->transform().getChild("Doom");
			IM_CHECK(player != nullptr && doom != nullptr);

			// Make an undoable change before Play: move the player from `before` to `after`.
			const glm::vec3 before = player->transform().translation;
			const glm::vec3 after = before + glm::vec3(1.0f, 2.0f, 3.0f);
			editor.getOperations().handleOperation(std::make_unique<TranslateAxisGizmoOperation>(player->uniqueId(), before, after));

			auto *inspector = dynamic_cast<Inspector_ *>(editor.getProjRoot()->transform().getChild("Inspector"));
			IM_CHECK(inspector != nullptr);
			inspector->select(player);

			const ImGuiWindow *sceneRender = ctx->WindowInfo("//SceneView/SceneRender").Window;
			IM_CHECK(sceneRender != nullptr);
			ctx->SetRef(const_cast<ImGuiWindow *>(sceneRender));
			ctx->ItemClick("Play");
			IM_CHECK(editor.isInPlayMode());

			// Change the scene, as is possible with scripts.
			// Move the player, and destroy an entity.
			player->transform().translation = glm::vec3(-100.0f);
			doom->destroy();
			// Destroyed entities are removed in their parent's next update.
			ctx->Yield(2);
			IM_CHECK(scene->root()->transform().getChild("Doom") == nullptr);

			ctx->ItemClick("Stop");
			IM_CHECK(!editor.isInPlayMode());

			// Check the scene and the above changed entities are restored.
			Scene *restored = Scene::s_activeScene;
			IM_CHECK(restored != nullptr);
			GameEntity *restoredPlayer = restored->root()->transform().getChild("Player");
			IM_CHECK(restoredPlayer != nullptr);
			IM_CHECK(restoredPlayer->transform().translation == after);
			IM_CHECK(restored->root()->transform().getChild("Doom") != nullptr);
			IM_CHECK(inspector->selected() == restoredPlayer);
			IM_CHECK(restored->activeCamera != nullptr);

			// The change made before Play can still be undone, on the restored player.
			ctx->SetRef("##MainMenuBar");
			ctx->MenuClick("Edit/Undo");
			IM_CHECK(restoredPlayer->transform().translation == before);
		};
	}
}
