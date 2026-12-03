#include <nfd.h>
#include <imgui.h>
#include <ui/FileDialog.h>
#include <scene/Scene.h>
#include <Log.h>
#include <fs/Dir.h>
#include "ProjectsMenu.h"


namespace Tank::Editor
{
    void ProjectsMenu::drawUI()
    {
        if (ImGui::Button("New Project"))
        {
            fs::path demoDir = Dir::getExecutableDir() / "demo-project";
            fs::path projectDir = FileDialog::open(FileDialog::Target::Directory);
            if (projectDir == "") return;

            if (Dir::tryCopy(demoDir, projectDir, fs::copy_options::recursive | fs::copy_options::overwrite_existing))
            {
                return;
            }

            m_loadProject(projectDir);
        }

        if (ImGui::Button("Open Project"))
        {
            fs::path projectDir = FileDialog::open(FileDialog::Target::Directory);
            if (projectDir == "") return;

            m_loadProject(projectDir);
        }
    }
}
