#include <typeinfo>
#include <imgui.h>
#include <imgui_internal.h>
#include <Events/EventManager.h>
#include <Events/EditorEventID.h>
#include <Components/Components.h>
#include <Components/Collider.h>
#include <Scene/Scene.h>
#include <Shapes/CollisionSphere.h>
#include <Log.h>
#include <Colours.h>
#include "Console.h"
#include "Hierarchy.h"


namespace Tank::Editor
{
	const WindowOpts WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		true,
		false
	};


	/// The root entity of the active scene, or null if there is no active scene.
	static GameEntity *activeSceneRoot()
	{
		return Scene::s_activeScene ? Scene::s_activeScene->root() : nullptr;
	}


	Hierarchy::Hierarchy(entt::entity handle, Scene *scene)
		: Window(handle, scene, WINDOW_OPTS)
	{
		m_showEditorHierarchy = false;
		m_currentRoot = activeSceneRoot();
	}


	void Hierarchy::drawPanel()
	{
		// Start from the active scene's root every frame, as the scene may have been replaced since
		// the last frame (e.g. when Play Mode stops), causing the previous root to be destroyed.
		m_currentRoot = activeSceneRoot();
		if (m_showEditorHierarchy)
		{
			// Get the rootiest of roots.
			while (m_currentRoot)
			{
				GameEntity *parent = m_currentRoot->transform().getParent();
				if (parent) m_currentRoot = parent;
				else break;
			}
		}

		int count = 0;
		drawTreeNode(m_currentRoot, &count);
	}


	/// <summary>
	/// Generates buttons for all children of the current node, at a given
	/// indentation depth (based on the generation depth).
	/// </summary>
	void Hierarchy::drawTreeNode(GameEntity *node, int *count)
	{
		// Base case.
		if (!node) return;

		int nodeCount = *count;

		size_t childCount = node->transform().getChildCount();

		// Determine if leaf node.
		ImGuiTreeNodeFlags flags = 0;
		if (childCount == 0)
			flags |= ImGuiTreeNodeFlags_Leaf;
		flags |= ImGuiTreeNodeFlags_OpenOnArrow;

		// Add node name to the tree, clicking on this node will set `nodeExpanded` to true if not a leaf node.
		ImVec4 nodeNameCol = Colour::NORMAL;
		if (!node->isEnabled()) nodeNameCol = Colour::DISABLED;
		if (node->isEditorControlled()) nodeNameCol = Colour::ERR;

		ImGui::PushStyleColor(ImGuiCol_Text, nodeNameCol);
		// Use a hash of the Entity address (stable, as Entities are non-movable), seeded with the window ID
		// So a node's open state remains constant after tree changes (renames, reparents, etc.)
		std::uint32_t entityId = node->id();
		ImGuiID nodeId = ImHashData(&entityId, sizeof(entityId), ImGui::GetCurrentWindow()->ID);
		const std::string &name = node->name();
		bool nodeExpanded = ImGui::TreeNodeBehavior(nodeId, flags, name.c_str(), name.c_str() + name.size());
		ImGui::PopStyleColor();
		drawSiblingSeparator(node, *count);

		// Set the inspected node if necessary: If clicking the non-arrow part of the tree-node, and once the
		// click is complete, and if the tree-node's corresponding node differs from the inspected node.
		if (
			!ImGui::IsItemToggledOpen() &&
			ImGui::IsItemFocused() &&
			ImGui::IsMouseReleased(ImGuiMouseButton_Left)
		)
		{
			EventManager::invokeEvent(TANK_EVENT_HIERARCHY_NODE_SELECTED, node);
		}

		// Draw the right-click options, if user is right-clicking and hovering. If node gets deleted here, return.
		if (!drawNodeContextMenu(node)) goto cleanup;
		handleDragDrop(node);

		// If node was clicked on in the tree, display its children (and further descendants if their parent has previously been expanded).
		if (nodeExpanded)
		{
			// Nodes can be deleted during iteration, so cannot use for-each or iterator syntax.
			for (int i = 0; i < (int)node->transform().getChildCount(); i++)
			{
				drawTreeNode(node->transform().getChild(i), &(++(*count)));
			}

			if (node->transform().getChildCount() > 0)
			{
				drawEndSeparator(node, nodeCount);
			}
		}

	cleanup:
		if (nodeExpanded)
		{
			// Need to pop tree even if node was deleted.
			ImGui::TreePop();
		}
	}


	GameEntity *Hierarchy::separatorDropTarget(float minX, float gapBottomY, const std::string &id)
	{
		// The separator spans the gap above `gapBottomY`, from `minX` to the right edge of the window.
		// ImGui picks the smallest rect, when resolving overlapping drop targets.
		// The more indented separator is always the smaller rect.
		float gap = ImGui::GetStyle().ItemSpacing.y;
		float maxX = ImGui::GetCurrentWindow()->WorkRect.Max.x;

		ImRect stripRect(
			// y: Start at the top of the gap
			ImVec2(minX, gapBottomY - gap),
			// y: Extend downward to fill the gap
			ImVec2(maxX, gapBottomY)
		);

		GameEntity *dropped = nullptr;
		if (ImGui::BeginDragDropTargetCustom(stripRect, ImGui::GetID(id.c_str())))
		{
			// Draw an insertion line in the middle of the gap instead of the default highlight box, which would overlap
			// the neighbouring rows.
			const ImGuiPayload *p = ImGui::AcceptDragDropPayload(
				"HIERARCHY_NODE",
				ImGuiDragDropFlags_AcceptBeforeDelivery | ImGuiDragDropFlags_AcceptNoDrawDefaultRect
			);
			if (p)
			{
				float lineY = gapBottomY - gap * 0.5f;
				ImGui::GetWindowDrawList()->AddLine(
					ImVec2(minX, lineY),
					ImVec2(maxX, lineY),
					ImGui::GetColorU32(ImGuiCol_DragDropTarget),
					2.0f
				);

				if (p->IsDelivery()) dropped = *(GameEntity **)p->Data;
			}
			ImGui::EndDragDropTarget();
		}
		return dropped;
	}


	void Hierarchy::drawSiblingSeparator(GameEntity *node, int count)
	{
		// The spacing above the node's row acts as the drag and drop target for re-ordering.
		ImVec2 rowMin = ImGui::GetItemRectMin();
		GameEntity *incoming = separatorDropTarget(rowMin.x, rowMin.y, "##HIERARCHY_SEPARATOR" + std::to_string(count));
		if (!incoming) return;

		// The node was dropped here, move it before `node`.
		size_t nodeIndex = (size_t)node->transform().getSiblingIndex();
		GameEntity *parent = node->transform().getParent();

		// `node` is the root, which cannot have siblings.
		if (!parent) return;

		TE_INFO(std::format("Hierarchy: {} moves to sibling index {}, under {}", incoming->name(), nodeIndex, parent->name()));
		// If `incoming` is not already under `parent`, try to re-parent it (which can be refused).
		// Otherwise, just reorder it.
		if (incoming->transform().getParent() != parent)
		{
			incoming->transform().setParent(parent, nodeIndex);
		}
		else
		{
			size_t incomingIndex = (size_t)incoming->transform().getSiblingIndex();

			// If we are increasing `incoming`'s index, we need to subtract 1 from the index supplied.
			// Moving `incomingIndex` to `nodeIndex` would put it *ahead* of `node` (only in this case).
			if (incomingIndex < nodeIndex)
				incoming->transform().setSiblingIndex(nodeIndex - 1);
			else
				incoming->transform().setSiblingIndex(nodeIndex);
		}
	}


	void Hierarchy::drawEndSeparator(GameEntity *node, int count)
	{
		// The ImGui cursor (current output position) is just below the gap that follows the last rendered descendant
		// of `node`, and is indented to the `node` child level.
		ImVec2 cursor = ImGui::GetCursorScreenPos();
		GameEntity *incoming = separatorDropTarget(cursor.x, cursor.y, "##HIERARCHY_END_SEPARATOR" + std::to_string(count));
		if (!incoming) return;

		// The node was dropped here, move it to the end of `node`'s children.
		TE_INFO(std::format("Hierarchy: {} moves to the end of {}'s children", incoming->name(), node->name()));
		// If `incoming` is not already a child of `node`, try to re-parent it (which can be refused).
		// Otherwise, just move it to the end. 
		if (incoming->transform().getParent() != node)
		{
			incoming->transform().setParent(node);
		}
		else
		{
			incoming->transform().setSiblingIndex(node->transform().getChildCount() - 1);
		}
	}


	void Hierarchy::handleDragDrop(GameEntity *node)
	{
		// Setup the Node payload created when dragging `node`.
		if (ImGui::BeginDragDropSource())
		{
			ImGui::SetDragDropPayload("HIERARCHY_NODE", &node, sizeof(GameEntity *));
			ImGui::EndDragDropSource();
		}

		// Setup what happens when a Node payload gets dropped on `node`.
		if (ImGui::BeginDragDropTarget())
		{
			// If the node was dropped onto `node`.
			if (const ImGuiPayload *p = ImGui::AcceptDragDropPayload("HIERARCHY_NODE"))
			{
				GameEntity *incoming = *(GameEntity **)p->Data;
				TE_INFO(std::format("Hierarchy: {} adopts {}", node->name(), incoming->name()));
				// If `incoming` is not already a child of `node`, re-parent it (which can be refused).
				// Otherwise, just move it to the end of `node`'s children.
				if (incoming->transform().getParent() != node)
				{
					incoming->transform().setParent(node);
				}
				else
				{
					incoming->transform().setSiblingIndex(node->transform().getChildCount() - 1);
				}
			}
			ImGui::EndDragDropTarget();
		}
	}


	bool Hierarchy::drawNodeContextMenu(GameEntity *node)
	{
		bool nodeSurvives = true;

		// If item (node) is hovered and right-clicked...
		if (ImGui::BeginPopupContextItem())
		{
			Scene *activeScene = Scene::s_activeScene;
			bool isEditorControlled = node->isEditorControlled();

			// If the node is not the root, not the current scene, and not an editor node, allow deletion
			bool deletionAllowed = node != m_currentRoot && node != activeSceneRoot() && !isEditorControlled;
			if (deletionAllowed && ImGui::MenuItem("Delete Node"))
			{
				activeScene->onNodeDeleted(node);

				// Handle graceful degradation before node removal.
				EventManager::invokeEvent(TANK_EVENT_HIERARCHY_NODE_DELETED, node);

				// Detach child from its parent.
				node->destroy();
				nodeSurvives = false;
			}

			// If the node is the root, allow toggling of editor node display
			bool toggleHierarchyAllowed = node == m_currentRoot;
			if (toggleHierarchyAllowed && ImGui::MenuItem("Toggle Editor Hierarchy"))
			{
				m_showEditorHierarchy = !m_showEditorHierarchy;
			}

			// If the node is not an editor node, allow child creation
			bool addChildAllowed = !isEditorControlled;
			if (addChildAllowed && ImGui::BeginMenu("Add Child Node"))
			{
				// Each item creates an entity, then attaches the component(s) for that kind of node.
				if (ImGui::MenuItem("Node")) addNewEntity(node, "Node");
				if (ImGui::MenuItem("Sprite (2D)")) addNewEntity(node, "Sprite")->addComponent<SpriteComponent>();
				if (ImGui::MenuItem("Model (3D)")) addNewEntity(node, "Model")->addComponent<ModelComponent>();
				if (ImGui::MenuItem("Skybox (CubeMap)")) addNewEntity(node, "Skybox")->addComponent<CubeMapComponent>();
				if (ImGui::MenuItem("Point Light"))
				{
					GameEntity *light = addNewEntity(node, "Point Light");
					light->addComponent<PointLightComponent>();
					addNewEntity(light, "Gizmo")->addComponent<SpriteComponent>(Res("textures/gizmo/dir_light.png", true));
				}
				if (ImGui::MenuItem("Directional Light"))
				{
					GameEntity *light = addNewEntity(node, "Directional Light");
					light->addComponent<DirectionalLightComponent>();
					addNewEntity(light, "Gizmo")->addComponent<SpriteComponent>(Res("textures/gizmo/dir_light.png", true));
				}
				if (ImGui::MenuItem("Camera"))
				{
					GameEntity *camera = addNewEntity(node, "Camera");
					camera->addComponent<CameraComponent>();
					addNewEntity(camera, "Gizmo")->addComponent<SpriteComponent>(Res("textures/gizmo/camera.png", true));
				}
				if (ImGui::BeginMenu("Collider"))
				{
					if (ImGui::MenuItem("Sphere"))
					{
						addNewEntity(node, "Collider: Sphere")->addComponent<ColliderComponent>(
							std::make_unique<CollisionSphere>(node->transform(), 3, false)
						);
					}
					ImGui::EndMenu();
				}

				ImGui::EndMenu();
			}

			ImGui::EndPopup();
		}

		return nodeSurvives;
	}


	GameEntity *Hierarchy::addNewEntity(GameEntity *parent, const std::string &name) const
	{
		auto child = Scene::s_activeScene->createEntity();
		GameEntity *raw = child.get();
		// Add to the parent before naming, so duplicate-name handling can see siblings.
		parent->transform().addChild(std::move(child));
		raw->setName(name);
		return raw;
	}
}
