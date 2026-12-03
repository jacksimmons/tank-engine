#pragma once
#include <type_traits>
#include "ui/Window.h"
#include "events/Event.h"


namespace Tank::Editor
{
	class Inspector_;
	class Hierarchy final : public Window
	{
		friend class EditorApp;
		friend class ProjectMenuBar_;
		friend class EditorScene;
		
		// Fields
	private:
		GameEntity *m_currentRoot;
		bool m_showEditorHierarchy;

		// Methods
		/// <summary>
		/// Draws a tree node for the node provided, then calls itself for each
		/// of its children. Draws a leaf instead if no children.
		/// </summary>
		void drawTreeNode(GameEntity *node, int *count);

		/// @brief Creates a sibling separator over the top strip of the last drawn
		/// row (`node`), which acts as a drag-drop target for nodes. When a node is
		/// dropped onto this, it becomes the preceding sibling of `node`.
		void drawSiblingSeparator(GameEntity *node, int count);

		void handleDragDrop(GameEntity *node);

		/// <summary>
		/// Handles drawing for node context menus. A node context menu is
		/// displayed when a node is right-clicked in the hierarchy.
		/// This allows the user to Delete Nodes (leading to *node
		/// = nullptr).
		/// Returns true if the node survives, false if it is destroyed.
		/// </summary>
		bool drawNodeContextMenu(GameEntity *node);

		/// <summary>
		/// Creates an empty entity named `name` under parent.
		/// </summary>
		GameEntity *addNewEntity(GameEntity *parent, const std::string &name) const;

		Hierarchy(entt::entity handle, Scene *scene);
	protected:
		/// <summary>
		/// Generates buttons for all children of the current node, at a given
		/// indentation depth (based on the generation depth).
		/// </summary>
		virtual void drawPanel() override;
	};
}
