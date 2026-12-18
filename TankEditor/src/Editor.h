#pragma once
#include <optional>
#include <Application.h>
#include <Scene/EditorScene.h>
#include <UI/OperationManagement/EditorOperationManager.h>


class ImGuiIO;
namespace Tank
{
	class GameEntity;
	class Scene;
	class Project;
	class KeyInput;
}
namespace Tank::Editor
{
	class ProjectMenuBar_;
	class SceneView;
	class Inspector_;
	class UITestRunner;
	class EditorApp : public Application
	{
	private:
		static std::vector<std::string> s_windowNames;

		// Undo/redo history for the loaded scene. Is declared before the UI, so the UI (which uses it) is destroyed first.
		EditorOperationManager m_operations;
		// Root for initial UI
		std::unique_ptr<EditorScene> m_initUI;
		// Root for project UI (Hierarchy, Inspector, SceneView, ...)
		std::unique_ptr<EditorScene> m_projectUI;
		// The loaded scene, if any. Lives outside either of the UI trees.
		std::unique_ptr<Scene> m_scene;

		/// @brief The scene as it was when Play Mode started, to be restored when Play Mode stops.
		struct PlayModeSnapshot
		{
			json scene;
			/// @brief The unique ID of each of the scene's entities, in the order the root's
			/// TransformComponent::forEachDescendant visits them.
			std::vector<std::uint64_t> entityIds;
			/// @brief The undo/redo history from before Play Mode.
			EditorOperationManager operations;
		};
		// Saved when Play Mode starts, if a scene is loaded.
		std::optional<PlayModeSnapshot> m_playModeSnapshot;

		// Keyboard input for the Editor only.
		std::unique_ptr<KeyInput> m_editorInput;
		std::unique_ptr<Project> m_project;
		// Project to load at the start of the next UI step, if any.
		std::optional<fs::path> m_pendingProjectPath;
		// Runs the automated UI tests, if requested via command line args.
		std::unique_ptr<UITestRunner> m_uiTests;
	private:
		/// @brief Creates a named entity in the editor's UI scene, to act as the root of a group of editor UI entities.
		std::unique_ptr<GameEntity> createEditorRoot(const std::string &name);
		/// @brief The project UI's SceneView, or nullptr if there isn't one.
		SceneView *getSceneView() const;
		/// @brief The project UI's Inspector, or nullptr if there isn't one (e.g. it was closed).
		Inspector_ *getInspector() const;
		/// @brief Stops the loaded scene (if any), then replaces it with `scene`, making that the active scene.
		/// Returns unique ptr to the old scene.
		std::unique_ptr<Scene> exchangeScene(std::unique_ptr<Scene> scene);
		/// @brief Loads the project requested by `loadProject`.
		void loadPendingProject();
		/// @brief Submits a dockspace filling the main viewport, which the project UI windows dock into.
		/// Sets the layout if imgui.ini doesn't already have one.
		void drawDockSpace();
		/// @brief Handles editor-wide keyboard shortcuts (e.g. Ctrl+Z to undo, Ctrl+Y to redo).
		/// Uses ImGui's shortcut routing, so must be called inside an ImGui frame.
		void handleShortcuts();
	protected:
		virtual void step() override;
		virtual void uiStep() override;
		virtual void handleKeyInput();
	public:
		/// @param args The command-line arguments, excluding the program name.
		EditorApp(const std::vector<std::string> &args);
		~EditorApp();

		const Project &getProject() const { return *m_project; }
		GameEntity *getProjRoot() const { return (m_projectUI ? m_projectUI->root() : nullptr); }
		EditorScene &getProjScene() const { return *m_projectUI; }
		EditorOperationManager &getOperations() noexcept { return m_operations; }
		/// @brief Whether the scene is in Play Mode (running its scripts).
		bool isInPlayMode() const;
		/// @brief Replaces the loaded scene, and clears the undo/redo history (which belonged to the old scene).
		/// In Play Mode, also replaces the Play Mode snapshot with the new scene.
		void setScene(std::unique_ptr<Scene> scene);
		/// @brief Creates a snapshot of the scene and editor operations history (e.g. undo/redo history).
		/// Call as Play Mode starts, before the scene's scripts start.
		void savePlayModeSnapshot();
		/// @brief Restores scene to its pre-Play Mode state, via a `PlayModeSnapshot`.
		/// This replaces the current scene, and the editor operations history with values from the snapshot.
		/// Call as Play Mode stops, after the scene's scripts have stopped.
		void restorePlayModeSnapshot();
		/// @brief Loads the project at `path` and its scene, replacing any loaded project and UI.
		/// This load happens at the start of the next UI step, so the current UI remains intact until then.
		void loadProject(const fs::path &path) { m_pendingProjectPath = path; }
	};
}
