#pragma once
#include <events/Event.h>
#include <events/EventManager.h>
#include <scene/GameEntity.h>
#include <scene/Scene.h>
#include <components/Components.h>
#include <ui/FileDialog.h>


namespace Tank::Editor
{
	class NodeInspector_Base
	{
	public:
		virtual ~NodeInspector_Base() = default;
		virtual void draw() = 0;
	};


	/// <summary>
	/// Draws the inspector section for one thing on the selected entity: either the
	/// entity itself (T = GameEntity), or one of its components (T = the component type).
	/// Each T has a draw specialisation, declared below and defined in NodeInspectors/.
	/// </summary>
	template <class T>
	class NodeInspector_ final : public NodeInspector_Base
	{
	private:
		T *m_node;
	public:
		NodeInspector_(T *node) : m_node(node) {}

		void draw() override;
		const T &getNode() { return *m_node; };
	};


	template <> void NodeInspector_<GameEntity>::draw();
	template <> void NodeInspector_<Scene>::draw();
	template <> void NodeInspector_<CameraComponent>::draw();
	template <> void NodeInspector_<DirectionalLightComponent>::draw();
	template <> void NodeInspector_<PointLightComponent>::draw();
	template <> void NodeInspector_<AudioComponent>::draw();
	template <> void NodeInspector_<SpriteComponent>::draw();
	template <> void NodeInspector_<ModelComponent>::draw();
}
