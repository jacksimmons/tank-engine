#include <cmath>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_test_engine/imgui_te_engine.h>
#include <imgui_test_engine/imgui_te_context.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Scene/SceneCamera.h>
#include <Transformations/MatrixTransformations.h>
#include <Vectors/Vec2.h>
#include <Editor.h>
#include <UI/Inspector/Inspector.h>
#include "UITestUtils.h"
#include "Tests.h"


namespace Tank::Editor::UITests
{
	void registerGizmoTests(ImGuiTestEngine *engine, EditorApp &editor)
	{
		// Dragging the translate gizmo moves the entity linearly with the mouse: one pixel's worth of world space
		// (at the entity's depth when the drag started) per pixel the mouse moves.
		// - Arrows: per pixel the mouse moves along the arrow, on every axis.
		// - Squares: per pixel the mouse moves, in the direction the mouse moved on screen.
		// It used to keep the grabbed point under the mouse, which moved the entity faster and faster along axes
		// pointing away from (or towards) the camera.
		ImGuiTest *test = IM_REGISTER_TEST(engine, "gizmo", "translate_drag_is_linear");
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

			Scene *scene = Scene::s_activeScene;
			IM_CHECK(scene != nullptr && scene->activeCamera != nullptr);
			GameEntity *player = scene->root()->transform().getChild("Player");
			IM_CHECK(player != nullptr);

			auto *inspector = dynamic_cast<Inspector_ *>(editor.getProjRoot()->transform().getChild("Inspector"));
			IM_CHECK(inspector != nullptr);
			inspector->select(player);
			ctx->Yield();

			const ImGuiWindow *sceneRender = ctx->WindowInfo("//SceneView/SceneRender").Window;
			IM_CHECK(sceneRender != nullptr);
			ctx->SetRef(const_cast<ImGuiWindow *>(sceneRender));
			const ImRect image = ctx->ItemInfo("##SceneImage").RectFull;
			const glm::vec2 imageMin = { image.Min.x, image.Min.y };
			const glm::vec2 imageSize = { image.GetWidth(), image.GetHeight() };
			IM_CHECK(imageSize.x > 0.0f && imageSize.y > 0.0f);
			// The part of the image that can be clicked: it can extend past the bottom of its window.
			ImRect visible = image;
			visible.ClipWith(sceneRender->InnerClipRect);

			// Turn the camera to look down at the player from the side, so every axis points partly away from (or
			// towards) it. Those are the axes that moved the entity too fast.
			SceneCamera &camera = scene->activeCamera->camera;
			camera.setRotation(glm::quat(glm::vec3(glm::radians(-30.0f), glm::radians(45.0f), 0.0f)));
			// The view matrix is updated in the scene's next update.
			ctx->Yield();

			// Put the player in front of the camera, in the middle of the image, so its whole gizmo can be clicked.
			const glm::mat4 cameraToWorld = glm::inverse(camera.getView());
			const glm::vec3 cameraPos = glm::vec3(cameraToWorld[3]);
			// The camera looks down its -Z axis.
			const glm::vec3 cameraForward = -glm::normalize(glm::vec3(cameraToWorld[2]));
			Matrix::setTranslationInWorldSpace(player->transform(), cameraPos + cameraForward * 10.0f);
			ctx->Yield();

			const glm::mat4 PV = camera.getProjection() * camera.getView();
			const auto toScreen = [&](const glm::vec3 &worldPos)
			{
				return Matrix::clipToScreen(PV * glm::vec4(worldPos, 1.0f), imageMin, imageSize);
			};
			const auto contains = [&](const glm::vec2 &p)
			{
				return visible.Contains(ImVec2(p.x, p.y));
			};
			// The test engine rounds the mouse position to whole pixels, so read back where it actually is.
			const auto moveMouse = [&](const glm::vec2 &p)
			{
				ctx->MouseTeleportToPos(ImVec2(p.x, p.y));
				ctx->Yield();
				const ImVec2 mouse = ImGui::GetIO().MousePos;
				return glm::vec2(mouse.x, mouse.y);
			};

			// How far the mouse is moved along the arrow, in pixels, in each of two steps.
			constexpr float DRAG_STEP = 30.0f;
			// Where the arrow is grabbed, in pixels from the entity's origin. The arrows are 100 pixels long, and the
			// gizmo's squares (which take priority over arrows) reach 20 pixels from the origin.
			constexpr float GRAB_DISTANCE = 50.0f;

			for (int axis = 0; axis < 3; axis++)
			{
				glm::vec3 axisDir = glm::vec3(0.0f);
				axisDir[axis] = 1.0f;

				const glm::vec3 start = glm::vec3(Matrix::modelToWorld(player->transform())[3]);
				const glm::vec3 startTranslation = player->transform().translation;
				const float worldPerPixel = 2.0f * (PV * glm::vec4(start, 1.0f)).w / (camera.getProjection()[1][1] * imageSize.y);

				const glm::vec2 originScreen = toScreen(start);
				const glm::vec2 arrow = toScreen(start + axisDir * (100.0f * worldPerPixel)) - originScreen;
				ctx->LogInfo("Axis %d: arrow is %.1f pixels long on screen", axis, glm::length(arrow));
				IM_CHECK(glm::length(arrow) >= GRAB_DISTANCE + 10.0f);
				const glm::vec2 arrowDir = glm::normalize(arrow);
				const glm::vec2 grab = originScreen + arrowDir * GRAB_DISTANCE;

				// Drag along the arrow, or back towards (and past) the origin if that would leave the scene image.
				const glm::vec2 dragDir = contains(grab + arrowDir * (2.0f * DRAG_STEP)) ? arrowDir : -arrowDir;
				IM_CHECK(contains(grab) && contains(grab + dragDir * (2.0f * DRAG_STEP)));

				const glm::vec2 grabbed = moveMouse(grab);
				ctx->MouseDown();
				ctx->Yield();

				for (int step = 1; step <= 2; step++)
				{
					const glm::vec2 mouse = moveMouse(grab + dragDir * (DRAG_STEP * step));
					const glm::vec3 current = glm::vec3(Matrix::modelToWorld(player->transform())[3]);
					const float moved = glm::dot(current - start, axisDir);
					// One pixel's worth per pixel the mouse has moved along the arrow, however far it has gone.
					const float expected = glm::dot(mouse - grabbed, arrowDir) * worldPerPixel;
					ctx->LogInfo("Axis %d, step %d: moved %f, expected %f", axis, step, moved, expected);
					IM_CHECK(std::abs(moved - expected) <= DRAG_STEP * worldPerPixel * 0.01f);
					// It moved only along the dragged axis.
					IM_CHECK(glm::length(current - start - moved * axisDir) <= DRAG_STEP * worldPerPixel * 0.01f);
				}
				ctx->MouseUp();
				ctx->Yield();

				// The drag is one undoable operation.
				ctx->SetRef("##MainMenuBar");
				ctx->MenuClick("Edit/Undo");
				IM_CHECK(player->transform().translation == startTranslation);
				ctx->SetRef(const_cast<ImGuiWindow *>(sceneRender));
			}

			// Drag the square for the ground (ZX) plane, which the camera looks down on at an angle.
			{
				const glm::vec3 start = glm::vec3(Matrix::modelToWorld(player->transform())[3]);
				const glm::vec3 startTranslation = player->transform().translation;
				const float worldPerPixel = 2.0f * (PV * glm::vec4(start, 1.0f)).w / (camera.getProjection()[1][1] * imageSize.y);

				// Grab the middle of the square, which is 20 pixels' worth along each axis.
				const glm::vec2 grab = toScreen(start + glm::vec3(1.0f, 0.0f, 1.0f) * (10.0f * worldPerPixel));
				const glm::vec2 drag = glm::vec2(20.0f, -12.0f);
				IM_CHECK(contains(grab) && contains(grab + drag * 2.0f));

				const glm::vec2 grabbed = moveMouse(grab);
				ctx->MouseDown();
				ctx->Yield();

				for (int step = 1; step <= 2; step++)
				{
					const glm::vec2 mouseDelta = moveMouse(grab + drag * static_cast<float>(step)) - grabbed;
					const glm::vec3 moved = glm::vec3(Matrix::modelToWorld(player->transform())[3]) - start;
					ctx->LogInfo("Plane, step %d: moved (%f, %f, %f), %f, expected %f", step, moved.x, moved.y, moved.z,
						glm::length(moved), glm::length(mouseDelta) * worldPerPixel);
					// It stayed on the plane.
					IM_CHECK(std::abs(moved.y) <= worldPerPixel * 0.01f);
					// It moved as far as the mouse did.
					IM_CHECK(std::abs(glm::length(moved) - glm::length(mouseDelta) * worldPerPixel) <= glm::length(mouseDelta) * worldPerPixel * 0.01f);
					// It moved the same way as the mouse, on screen.
					const glm::vec2 screenMoved = toScreen(start + moved) - toScreen(start);
					IM_CHECK(std::abs(Vec2::cross(glm::normalize(screenMoved), glm::normalize(mouseDelta))) <= 0.02f);
					IM_CHECK(glm::dot(screenMoved, mouseDelta) > 0.0f);
				}
				ctx->MouseUp();
				ctx->Yield();

				ctx->SetRef("##MainMenuBar");
				ctx->MenuClick("Edit/Undo");
				IM_CHECK(player->transform().translation == startTranslation);
			}
		};
	}
}
