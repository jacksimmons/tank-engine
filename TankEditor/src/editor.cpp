#include <GLFW/glfw3.h>
#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <nfd.h>

#include <Engine.h>
#include <scene/Entity.h>
#include <scene/GameEntity.h>
#include <scene/Scene.h>
#include <events/EventManager.h>
#include <events/EditorEventID.h>
#include <scripting/Script.h>
#include <project/Project.h>
#include <project/Export.h>
#include "Editor.h"
#include "Shader.h"
#include "Log.h"
#include "KeyInput.h"
#include "entity/EditorEntity.h"
#include "ui/Console.h"
#include "ui/SceneView.h"
#include "ui/Hierarchy.h"
#include "ui/inspector/Inspector.h"
#include "ui/Profiler.h"
#include "ui/menu/ProjectsMenu.h"
#include "ui/MenuBar/GlobalMenuBar.h"
#include "ui/MenuBar/ProjectMenuBar.h"


namespace Tank::Editor
{
	std::vector<std::string> EditorApp::s_windowNames = {
		"Hierarchy",
		"Inspector",
		"SceneView",
		"Console"
	};


	EditorApp::EditorApp() : Application(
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
		EventManager::addEvent(TANK_EVENT_CONSOLE_ADD_LINE, new Event<std::string, ImColor>());

		// Set the ImGui context, over DLL boundary
		ImGui::SetCurrentContext(getContext());

		m_initUI = std::make_unique<EditorScene>();
		m_projectUI = nullptr;
		m_scene = nullptr;
		m_project = nullptr;

		// Load Project (via New/Open Project)
		auto projectsMenu = m_initUI->createEditorEntity<ProjectsMenu>(
			"ProjectsMenu",
			[this](const fs::path &path)
			{
				// Try to load the project (exit if this fails)
				m_project = Project::loadFromDir(path);
				if (m_project == nullptr) return;

				// Update cwd to project path
				fs::current_path(path);

				// Load the scene
				Res scenePath = m_project->getSceneRes();
				if (Scene *rawScene = Scene::loadScene(scenePath.resolvePath()))
				{
					m_projectUI = std::make_unique<EditorScene>();
					auto &ui = m_projectUI->root()->transform();
					ui.addChild(m_projectUI->createEditorEntity<ProjectMenuBar_>("ProjectMenuBar", *this));
					ui.addChild(m_projectUI->createEditorEntity<SceneView>("SceneView", getWindowSize(), getWindowSize(), m_editorInput.get()));
					ui.addChild(m_projectUI->createEditorEntity<Console_>("Console"));
					ui.addChild(m_projectUI->createEditorEntity<Hierarchy>("Hierarchy"));
					ui.addChild(m_projectUI->createEditorEntity<Inspector_>("Inspector"));
					m_projectUI->root()->preupdate();

					setScene(std::unique_ptr<Scene>(rawScene));
				}
			}
		);

		m_initUI->root()->transform().addChild(m_initUI->createEditorEntity<GlobalMenuBar_>("GlobalMenuBar", *this));
		m_initUI->root()->transform().addChild(std::move(projectsMenu));
	}


	EditorApp::~EditorApp()
	{
		if (m_scene) m_scene->shutdown();
		if (Scene::s_activeScene == m_scene.get()) Scene::s_activeScene = nullptr;
	}


	void EditorApp::setScene(std::unique_ptr<Scene> scene)
	{
		// Stop the previous scene (if any) before replacing it.
		if (m_scene) m_scene->shutdown();

		m_scene = std::move(scene);
		Scene::s_activeScene = m_scene.get();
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
		// Update the UI root entities
		if (m_initUI)
		{
			m_initUI->root()->update();
		}

		if (m_projectUI)
		{
			m_projectUI->root()->update();
		}
	}


	void EditorApp::handleKeyInput()
	{
		if (!m_projectUI) return;

		if (auto *sceneView = dynamic_cast<SceneView *>(m_projectUI->root()->transform().getChild("SceneView")))
		{
			sceneView->handleKeyInput();
		}
	}
}


namespace Tank
{
	std::unique_ptr<Tank::Application> createApplication()
	{
		return std::make_unique<Editor::EditorApp>();
	}
}
