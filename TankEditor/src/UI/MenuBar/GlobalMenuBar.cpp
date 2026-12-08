#include <glad/glad.h>
#include <imgui/imgui.h>
#include <FS/Dir.h>
#include <UI/FileDialog.h>
#include <Editor.h>
#include "GlobalMenuBar.h"


namespace Tank::Editor
{
	void GlobalMenuBar_::drawMainMenuBar()
	{
		// If a project is loaded, this appends to its File menu.
		if (ImGui::BeginMenu("File"))
		{
			drawFile();
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("System"))
		{
			drawSystem();
			ImGui::EndMenu();
		}
	}


	void GlobalMenuBar_::drawFile()
	{
		// Separate these from the project's File items, if there are any.
		if (m_editor.getProjRoot()) ImGui::Separator();

		if (ImGui::MenuItem("New Project"))
		{
			fs::path demoDir = Dir::getModuleDir(Dir::Module::Client) / "demo-project";
			fs::path projectDir = FileDialog::open(FileDialog::Kind::OpenDirectory);
			if (projectDir == "") return;

			// New projects start as a copy of the demo project
			if (Dir::tryCopy(demoDir, projectDir, fs::copy_options::recursive | fs::copy_options::overwrite_existing))
			{
				return;
			}

			m_editor.loadProject(projectDir);
		}

		if (ImGui::MenuItem("Open Project"))
		{
			fs::path projectDir = FileDialog::open(FileDialog::Kind::OpenDirectory);
			if (projectDir == "") return;

			m_editor.loadProject(projectDir);
		}
	}


	void GlobalMenuBar_::drawSystem()
	{
		// GPU manufacturer (e.g. NVIDIA Corporation)
		ImGui::Text(std::format("GPU manufacturer: {}", (const char *)glGetString(GL_VENDOR)).c_str());
		// GPU hardware name (e.g. NVIDIA GeForce RTX 5090)
		ImGui::Text(std::format("GPU device: {}", (const char *)glGetString(GL_RENDERER)).c_str());
		// OpenGL version & driver (e.g. 4.3.0 NVIDIA 591.86)
		ImGui::Text(std::format("OpenGL version: {}", (const char *)glGetString(GL_VERSION)).c_str());
	}
}