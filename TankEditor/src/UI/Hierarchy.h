#pragma once
#include <type_traits>
#include "UI/Window.h"
#include "Events/Event.h"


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
		/// @brief Draws a tree node for the node provided, then calls itself for each
		/// of its children. Draws a leaf instead if no children.
		void drawTreeNode(GameEntity *node, int *count);

		/// @brief Creates a sibling separator over the item-spacing gap above the last
		/// drawn row (`node`), which acts as a drag-drop target for nodes. When a node is
		/// dropped onto this, it becomes the preceding sibling of `node`.
		void drawSiblingSeparator(GameEntity *node, int count);

		/// @brief Creates a separator below the last visible descendant of
		/// `node`, at the indentation of its children. When a node is dropped
		/// onto this, it becomes the last child of `node`.
		void drawEndSeparator(GameEntity *node, int count);

		/// @brief Creates a separator drag-drop target over the item-spacing gap
		/// whose bottom edge is at `gapBottomY`, from `minX` to the window's right
		/// edge, and draws an insertion line while a node hovers over it.
		/// @return The node dropped onto the separator this frame, or nullptr.
		GameEntity *separatorDropTarget(float minX, float gapBottomY, const std::string &id);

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
