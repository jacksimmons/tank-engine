#include <glad/glad.h>
#include "imgui.h"
#include <FS/File.h>
#include <FS/Dir.h>
#include <Scene/Entity.h>
#include <Scene/Scene.h>
#include <UI/FileDialog.h>
#include <UI/Hierarchy.h>
#include <UI/Inspector/Inspector.h>
#include <UI/SceneView.h>
#include <UI/Console.h>
#include <UI/Profiler.h>
#include <UI/Assets.h>
#include <UI/Help.h>
#include <Project/Export.h>
#include <Project/Project.h>
#include <Serialisation/SceneSerialisation.h>
#include <Colours.h>
#include <Log.h>
#include <Editor.h>
#include "ProjectMenuBar.h"


namespace Tank::Editor
{
	void ProjectMenuBar_::drawMainMenuBar()
	{
		if (ImGui::BeginMenu("File"))
		{
			drawFile();
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("Edit"))
		{
			drawEdit();
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("View"))
		{
			drawView();
			ImGui::EndMenu();
		}
	}


	void ProjectMenuBar_::drawFile()
	{
		bool resetInspector = false;

		if (ImGui::MenuItem("New Scene"))
		{
			fs::path scenePath = FileDialog::open(FileDialog::Kind::SaveAs);
			if (scenePath == "") return;

			// Copy demo scene to the selected path
			TE_INFO(std::format("New scene > {}", scenePath.string()));
			File::tryCopy(
				Dir::getModuleDir(Dir::Module::Client) / "demo-project" / "assets" / "scene.json",
				scenePath,
				fs::copy_options::overwrite_existing
			);

			// Load the scene
			auto scene = std::unique_ptr<Scene>(Scene::loadScene(scenePath));
			m_editor.setScene(std::move(scene));

			resetInspector = true;
		}

		if (ImGui::MenuItem("Open Scene"))
		{
			fs::path scenePath = FileDialog::open(FileDialog::Kind::OpenFile);
			if (scenePath == "") return;

			TE_INFO(std::format("Open scene > {}", scenePath.string()));

			// Load the scene
			auto scene = std::unique_ptr<Scene>(Scene::loadScene(scenePath));
			m_editor.setScene(std::move(scene));

			resetInspector = true;
		}

		if (ImGui::MenuItem("Save Scene"))
		{
			fs::path scenePath = FileDialog::open(FileDialog::Kind::SaveAs);
			if (scenePath == "") return;

			TE_INFO(std::format("Save scene > {}", scenePath.string()));

			// Save the scene
			Scene::saveScene(Scene::s_activeScene, scenePath);
		}

		if (ImGui::MenuItem("Export Project"))
		{
			fs::path exportPath = FileDialog::open(FileDialog::Kind::OpenDirectory);
			if (exportPath == "") return;

			TE_INFO(std::format("Export > {}", exportPath.string()));

			// Force save of current scene
			Scene::saveScene(Scene::s_activeScene, m_editor.getProject().getSceneRes().resolvePath());

			// Export
			Export::project(
				m_editor.getProject(),
				exportPath
			);
		}

		// If we did anything that would corrupt the inspector's inspected node, reset the inspector.
		if (resetInspector)
		{
			Inspector_ *inspector = dynamic_cast<Inspector_ *>(m_editor.getProjRoot()->transform().getChild("Inspector"));
			assert(inspector != nullptr);

			inspector->m_selectedEntity = nullptr;
		}
	}


	void ProjectMenuBar_::drawEdit()
	{
		EditorOperationManager &operations = m_editor.getOperations();
		// Scripts also change the scene in Play Mode, so undo/redo would conflict with them.
		// Prevent undo/redo from working during Play Mode.
		const bool playing = m_editor.isInPlayMode();

		if (ImGui::MenuItem("Undo", "Ctrl+Z", false, !playing && operations.canUndo()))
		{
			operations.undoOperation();
		}
		if (playing) ImGui::SetItemTooltip("Unavailable in Play Mode");

		if (ImGui::MenuItem("Redo", "Ctrl+Y", false, !playing && operations.canRedo()))
		{
			operations.redoOperation();
		}
		if (playing) ImGui::SetItemTooltip("Unavailable in Play Mode");
	}


	void ProjectMenuBar_::drawView()
	{
		TransformComponent *root;
		if (GameEntity *rootEntity = m_editor.getProjRoot())
		{
			root = &rootEntity->transform();
		}
		else
		{
			return;
		}
		
		if (spawnerMenuItem("Hierarchy"))
		{
			root->addChild(m_editor.getProjScene().createEditorEntity<Hierarchy>("Hierarchy"));
		}

		if (spawnerMenuItem("Inspector"))
		{
			root->addChild(m_editor.getProjScene().createEditorEntity<Inspector_>("Inspector"));
		}

		if (spawnerMenuItem("SceneView"))
		{
			//root->addChild(std::unique_ptr<SceneView_>(new SceneView_()));
		}

		if (spawnerMenuItem("Console"))
		{
			root->addChild(m_editor.getProjScene().createEditorEntity<Console>("Console"));
		}

		if (spawnerMenuItem("Profiler"))
		{
			root->addChild(m_editor.getProjScene().createEditorEntity<Profiler_>("Profiler"));
		}

		if (spawnerMenuItem("Assets"))
		{
			root->addChild(m_editor.getProjScene().createEditorEntity<Assets>("Assets"));
		}

		if (spawnerMenuItem("Help"))
		{
			root->addChild(m_editor.getProjScene().createEditorEntity<Help>("Help"));
		}
	}


	bool ProjectMenuBar_::spawnerMenuItem(const std::string& nodeName)
	{
		return ImGui::MenuItem(nodeName.c_str(), 0, false, !m_editor.getProjRoot()->transform().getChild(nodeName));
	}
}
