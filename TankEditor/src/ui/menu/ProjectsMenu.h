#pragma once
#include <entity/EditorEntity.h>


namespace Tank
{
	class Scene;
}

namespace Tank::Editor
{
    class ProjectsMenu final : public EditorEntity
    {
    private:
        std::function<void(fs::path)> m_loadProject;
    public:
		ProjectsMenu(entt::entity handle, Scene *scene, std::function<void(fs::path)> loadProject)
			: EditorEntity(handle, scene), m_loadProject(loadProject) {}

        void drawUI() override;
    };
}