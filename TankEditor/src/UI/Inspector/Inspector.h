#pragma once
#include "UI/Window.h"
#include "NodeInspectors/NodeInspector.h"


namespace Tank::Editor
{
	class Inspector_ final : public Window
	{
		friend class EditorApp;
		friend class ProjectMenuBar_;
		friend class EditorScene;
	private:
		GameEntity *m_selectedEntity;
		std::vector<std::unique_ptr<NodeInspector_Base>> m_nodeInspectors;

		Inspector_(entt::entity handle, Scene *scene);

		/// <summary>
		/// Adds an inspector section for component T, if the selected entity has that component.
		/// </summary>
		template <class T>
		void tryAddSection();
	protected:
		virtual void drawPanel() override;
	public:
		GameEntity *selected() const noexcept { return m_selectedEntity; }
	};
}
