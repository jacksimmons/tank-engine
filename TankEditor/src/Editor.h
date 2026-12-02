#pragma once
#include <Application.h>
#include <scene/EditorScene.h>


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
	class EditorApp : public Application
	{
	private:
		static std::vector<std::string> s_windowNames;

		// Root for initial UI
		std::unique_ptr<EditorScene> m_initUI;
		// Root for project UI (Hierarchy, Inspector, SceneView, ...)
		std::unique_ptr<EditorScene> m_projectUI;
		// The loaded scene, if any. Lives outside either of the UI trees.
		std::unique_ptr<Scene> m_scene;

		// Keyboard input for the Editor only.
		std::unique_ptr<KeyInput> m_editorInput;
		std::unique_ptr<Project> m_project;
	public:
		EditorApp();
		~EditorApp();
	private:
		/// @brief Creates a named entity in the editor's UI scene, to act as the root of a group of editor UI entities.
		std::unique_ptr<GameEntity> createEditorRoot(const std::string &name);
	public:
		const Project &getProject() const { return *m_project; }
		GameEntity *getProjRoot() const { return (m_projectUI ? m_projectUI->root() : nullptr); }
		EditorScene &getProjScene() const { return *m_projectUI; }
		void setScene(std::unique_ptr<Scene> scene);
	protected:
		virtual void step() override;
		virtual void uiStep() override;
		virtual void handleKeyInput();
	};
}
