#include <GLFW/glfw3.h>
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <nfd.h>

#include <Engine.h>
#include <Scene/Entity.h>
#include <Scene/GameEntity.h>
#include <Scene/Scene.h>
#include <Serialisation/SceneSerialisation.h>
#include <Events/EventManager.h>
#include <Events/EditorEventID.h>
#include <Scripting/Script.h>
#include <Scripting/LuaCodegen.h>
#include <Project/Project.h>
#include <Project/Export.h>
#include "Editor.h"
#include "Shader.h"
#include "Log.h"
#include "KeyInput.h"
#include "Entity/EditorEntity.h"
#include "UI/Console.h"
#include "UI/LogHistory.h"
#include "UI/SceneView.h"
#include "UI/Hierarchy.h"
#include "UI/Inspector/Inspector.h"
#include "UI/Profiler.h"
#include "UI/Assets.h"
#include "UI/FileDialog.h"
#include "UI/MenuBar/GlobalMenuBar.h"
#include "UI/MenuBar/ProjectMenuBar.h"
#include "UITests/UITestRunner.h"


namespace Tank::Editor
{
	std::vector<std::string> EditorApp::s_windowNames = {
		"Hierarchy",
		"Inspector",
		"SceneView",
		"Assets",
		"Console"
	};


	EditorApp::EditorApp(const std::vector<std::string> &args) : Application(
		true,
		{
			ImGuiConfigFlags_DockingEnable,
			ImGuiWindowFlags_NoResize
			| ImGuiWindowFlags_NoCollapse
			| ImGuiWindowFlags_NoTitleBar
			| ImGuiWindowFlags_NoBringToFrontOnFocus
		}
	)
	{
		TE_INFO("Editor > Constructor");

		// Must happen before anything else initialises COM on the main thread.
		FileDialog::init();
		TE_INFO(std::format("cwd: {}", fs::current_path().string()));
		TE_INFO(std::format("core-assets: {}", Res::getCoreAssetsPath().string()));

		// Create Editor KeyInput
		std::vector<int> registeredKeys = {
			// Function keys
			GLFW_KEY_F1, GLFW_KEY_F2, GLFW_KEY_F3, GLFW_KEY_F4, GLFW_KEY_F5, GLFW_KEY_F6,
			// Cam Movement keys
			GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_Q, GLFW_KEY_E,
			// Cam Rotation keys
			GLFW_KEY_I, GLFW_KEY_J, GLFW_KEY_K, GLFW_KEY_L, GLFW_KEY_U, GLFW_KEY_O,
		};
		m_editorInput = std::make_unique<KeyInput>(registeredKeys);

		// Add editor-specific events
		EventManager::addEvent(TANK_EVENT_HIERARCHY_NODE_SELECTED, new Event<GameEntity *>());
		EventManager::addEvent(TANK_EVENT_HIERARCHY_NODE_DELETED, new Event<GameEntity *>());

		// Set the ImGui context, over DLL boundary
		ImGui::SetCurrentContext(getContext());

		m_initUI = std::make_unique<EditorScene>();
		m_projectUI = nullptr;
		m_scene = nullptr;
		m_project = nullptr;

		// Projects are loaded via File > New/Open Project
		m_initUI->root()->transform().addChild(m_initUI->createEditorEntity<GlobalMenuBar_>("GlobalMenuBar", *this));

		if (std::optional<UITestRunner::Request> request = UITestRunner::parseArgs(args))
		{
			m_uiTests = std::make_unique<UITestRunner>(*this, request.value());
		}
	}


	void EditorApp::loadPendingProject()
	{
		const fs::path path = m_pendingProjectPath.value();
		m_pendingProjectPath.reset();

		// Try to load the project (exit if this fails)
		m_project = Project::loadFromDir(path);
		if (m_project == nullptr) return;

		// Update cwd to project path
		fs::current_path(path);

		// (Re)generate the Lua API docs in the project, so they match this version of the engine.
		LuaCodegen::writeDocs(path / LuaCodegen::DOCS_DIR);

		// Load the scene
		Res scenePath = m_project->getSceneRes();
		if (Scene *rawScene = Scene::loadScene(scenePath.resolvePath()))
		{
			m_projectUI = std::make_unique<EditorScene>();
			auto &ui = m_projectUI->root()->transform();
			ui.addChild(m_projectUI->createEditorEntity<ProjectMenuBar_>("ProjectMenuBar", *this));
			ui.addChild(m_projectUI->createEditorEntity<SceneView>("SceneView", getWindowSize(), getWindowSize(), m_editorInput.get(), *this));
			ui.addChild(m_projectUI->createEditorEntity<Assets>("Assets"));
			ui.addChild(m_projectUI->createEditorEntity<Console>("Console"));
			ui.addChild(m_projectUI->createEditorEntity<Hierarchy>("Hierarchy"));
			ui.addChild(m_projectUI->createEditorEntity<Inspector_>("Inspector"));
			m_projectUI->root()->preupdate();

			setScene(std::unique_ptr<Scene>(rawScene));
		}
	}


	EditorApp::~EditorApp()
	{
		// Stop the tests first, as they may still be using other parts of the editor.
		m_uiTests.reset();

		if (m_scene) m_scene->shutdown();
		if (Scene::s_activeScene == m_scene.get()) Scene::s_activeScene = nullptr;
	}


	void EditorApp::setScene(std::unique_ptr<Scene> scene)
	{
		exchangeScene(std::move(scene));

		// Clear operations performed on the replaced scene.
		m_operations.clear();

		// Reset the replaced scene's Play Mode snapshot; take a new one if appropriate.
		m_playModeSnapshot.reset();
		if (isInPlayMode()) savePlayModeSnapshot();
	}


	std::unique_ptr<Scene> EditorApp::exchangeScene(std::unique_ptr<Scene> scene)
	{
		// Stop the previous scene (if any) before replacing it.
		if (m_scene) m_scene->shutdown();

		auto oldScene = std::exchange(m_scene, std::move(scene));
		Scene::s_activeScene = m_scene.get();
		return oldScene;
	}


	void EditorApp::savePlayModeSnapshot()
	{
		if (!m_scene) return;

		PlayModeSnapshot snapshot;
		SceneSerialisation::serialise(snapshot.scene, *m_scene);
		m_scene->root()->transform().forEachDescendant([&snapshot](GameEntity *entity)
		{
			snapshot.entityIds.push_back(entity->uniqueId());
		});

		// Undo/redo is unavailable in Play Mode, so set the history aside until the scene it applies to is restored.
		// The gizmo may still add operations while playing, but those are discarded along with the changes they made.
		snapshot.operations = std::exchange(m_operations, EditorOperationManager());

		m_playModeSnapshot = std::move(snapshot);
	}


	void EditorApp::restorePlayModeSnapshot()
	{
		if (!m_playModeSnapshot) return;

		PlayModeSnapshot snapshot = std::move(m_playModeSnapshot.value());
		m_playModeSnapshot.reset();

		auto scene = std::make_unique<Scene>();
		SceneSerialisation::deserialise(snapshot.scene, *scene);

		// The restored entities have new unique IDs. Each tree has the same shape, so pair each saved ID with the
		// ID of the restored entity visited at the same point.
		EntityIdMap newIds;
		std::vector<std::uint64_t> restoredIds;
		scene->root()->transform().forEachDescendant([&restoredIds](GameEntity *entity)
		{
			restoredIds.push_back(entity->uniqueId());
		});
		if (restoredIds.size() == snapshot.entityIds.size())
		{
			for (size_t i = 0; i < restoredIds.size(); i++) newIds.emplace(snapshot.entityIds[i], restoredIds[i]);
		}
		else
		{
			// @todo Improve message
			TE_ERROR(std::format("Play Mode > The restored scene has {} entities, but {} were saved, so undo/redo "
				"and inspector selection won't carry over to it.", restoredIds.size(), snapshot.entityIds.size()));
		}

		// Clear the selection while the selected entity still exists (removing its outline), and select its copy after.
		Inspector_ *inspector = getInspector();
		std::uint64_t selectedId = 0;
		if (inspector && inspector->selected())
		{
			selectedId = inspector->selected()->uniqueId();
			inspector->select(nullptr);
		}

		// Load the snapshot scene, and remap all (stale) entity ID references.
		exchangeScene(std::move(scene));
		m_operations = std::move(snapshot.operations);
		m_operations.remapEntityIds(newIds);

		// Entities created in Play Mode have no copy, so only remap selected
		// entity in inspector if the corresponding entity ID has a remapping.
		auto it = newIds.find(selectedId);
		if (inspector && it != newIds.end())
		{
			inspector->select(GameEntity::fromUniqueId(it->second));
		}
	}


	void EditorApp::step()
	{
		if (m_editorInput)
		{
			handleKeyInput();
			// Decay input states (comes after handleKeyInput)
			m_editorInput->update();
		}

		// Run entity logic (scripts, adoption of new entities) for the loaded scene.
		// Rendering is done by the SceneView's framebuffer.
		if (m_scene)
		{
			m_scene->root()->update();
		}
	}


	// The editor UI is drawn with ImGui, which only accepts calls inside a frame.
	// `uiStep` runs inside that frame, so the UI roots are updated here.
	void EditorApp::uiStep()
	{
		// Load before anything is drawn, as this replaces existing project UI.
		if (m_pendingProjectPath)
		{
			loadPendingProject();
		}

		// Update the UI root entities.
		// Project UI menus come first in the main menu bar (File, Edit, View, then System, ...).
		if (m_projectUI)
		{
			// Must happen before the project UI windows are submitted, so docking is possible this frame.
			drawDockSpace();
			// Handle shortcuts before the UI is drawn, so (for example) the result of an undo/redo is shown this frame.
			handleShortcuts();
			m_projectUI->root()->update();
		}

		if (m_initUI)
		{
			m_initUI->root()->update();
		}

		if (m_uiTests)
		{
			m_uiTests->update();
		}
	}


	/// @brief Lays out the project UI windows within the dockspace `dockspaceId`.
	/// This default layout is:
	/// - Hierarchy on the left
	/// - Inspector on the right
	/// - Assets, Console (and Profiler, Help) along the bottom
	/// - SceneView in the centre
	static void buildDefaultDockLayout(ImGuiID dockspaceId, ImVec2 size)
	{
		ImGui::DockBuilderRemoveNode(dockspaceId);
		ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockspaceId, size);

		// Each split takes a fraction of what remains in the centre.
		ImGuiID centre = dockspaceId;
		const ImGuiID left = ImGui::DockBuilderSplitNode(centre, ImGuiDir_Left, 0.2f, nullptr, &centre);
		const ImGuiID right = ImGui::DockBuilderSplitNode(centre, ImGuiDir_Right, 0.25f, nullptr, &centre);
		const ImGuiID bottom = ImGui::DockBuilderSplitNode(centre, ImGuiDir_Down, 0.3f, nullptr, &centre);

		// Windows that don't exist yet (e.g. Profiler) dock here once opened.
		ImGui::DockBuilderDockWindow("Hierarchy", left);
		ImGui::DockBuilderDockWindow("Inspector", right);
		ImGui::DockBuilderDockWindow("Assets", bottom);
		ImGui::DockBuilderDockWindow("Console", bottom);
		ImGui::DockBuilderDockWindow("Profiler", bottom);
		ImGui::DockBuilderDockWindow("Help", bottom);
		ImGui::DockBuilderDockWindow("SceneView", centre);
		ImGui::DockBuilderFinish(dockspaceId);
	}


	void EditorApp::drawDockSpace()
	{
		const ImGuiViewport *viewport = ImGui::GetMainViewport();
		const ImGuiID dockspaceId = ImGui::GetID("EditorDockSpace");

		// Only build the default layout when there isn't one saved, so a user's own layout takes priority.
		if (ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
		{
			buildDefaultDockLayout(dockspaceId, viewport->WorkSize);
		}

		// Covers the viewport's work area, i.e. everything below the main menu bar.
		ImGui::DockSpaceOverViewport(dockspaceId, viewport);
	}


	void EditorApp::handleShortcuts()
	{
		// Global routes, so they work whichever window is focused.
		// Note: A text input that is being edited registers its own Ctrl+Z/Ctrl+Y (to undo typing),
		// which takes priority over these routes.
		const ImGuiInputFlags flags = ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_Repeat;
		const bool undo = ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, flags);
		const bool redo = ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, flags);

		// Ignore them while an item is in use (e.g. mid gizmo drag), as the change it's making isn't
		// yet a completed operation.
		// An undo now would be overwritten by the next frame of the drag.
		if (ImGui::IsAnyItemActive()) return;

		// Scripts also change the scene in Play Mode, so undo/redo would conflict with them.
		// Disable this shortcut, so undo/redo don't work in Play Mode.
		if (isInPlayMode())
		{
			if (undo || redo) TE_CORE_WARN("Undo and Redo are unavailable in Play Mode.");
			return;
		}

		if (undo) m_operations.undoOperation();
		else if (redo) m_operations.redoOperation();
	}


	SceneView *EditorApp::getSceneView() const
	{
		if (!m_projectUI) return nullptr;
		return dynamic_cast<SceneView *>(m_projectUI->root()->transform().getChild("SceneView"));
	}


	Inspector_ *EditorApp::getInspector() const
	{
		if (!m_projectUI) return nullptr;
		return dynamic_cast<Inspector_ *>(m_projectUI->root()->transform().getChild("Inspector"));
	}


	bool EditorApp::isInPlayMode() const
	{
		const SceneView *sceneView = getSceneView();
		return sceneView && sceneView->isInPlayMode();
	}


	void EditorApp::handleKeyInput()
	{
		if (SceneView *sceneView = getSceneView())
		{
			sceneView->handleKeyInput();
		}
	}
}


namespace Tank
{
	std::unique_ptr<Tank::Application> createApplication(const std::vector<std::string> &args)
	{
		// Started before the editor is constructed, so the Console also shows what's logged while it starts up.
		Editor::LogHistory::start();
		return std::make_unique<Editor::EditorApp>(args);
	}
}
