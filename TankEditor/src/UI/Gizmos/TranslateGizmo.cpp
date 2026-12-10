#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <imgui.h>
#include <glm/gtc/epsilon.hpp>
#include <Components/Transform.h>
#include <Scene/GameEntity.h>
#include <Scene/SceneCamera.h>
#include <Vectors/Vec2.h>
#include <Math/Line.h>
#include <Math/Plane.h>
#include <Math/Ray.h>
#include <Transformations/VectorSpaces.h>
#include <UI/OperationManagement/EditorOperationManager.h>
#include <UI/OperationManagement/TranslateAxisGizmoOperation.h>
#include "TranslateGizmo.h"


namespace
{
	// Sizes are in screen pixels, so the gizmo stays the same size on screen at any distance.
	constexpr float ARROW_LENGTH = 100.0f;
	constexpr float ARROW_HEAD_LENGTH = 16.0f;
	constexpr float ARROW_HEAD_HALF_WIDTH = 7.0f;
	constexpr float ARROW_LINE_THICKNESS = 3.0f;

	constexpr float PLANE_LENGTH = 20.0f;
	constexpr float PLANE_LINE_THICKNESS = 2.5f;

	constexpr float ORIGIN_RADIUS = 4.0f;
	/// @brief How close the mouse must be to a gizmo part to grab it.
	constexpr float PICK_RADIUS = 8.0f;
	/// @brief A drag which moves the entity less than this (on every axis) is treated as a click.
	/// Any such clicks do not move the entity.
	/// Even if the mouse doesn't move, converting an entity's translation to world space and back
	/// (the gizmo does this for entities with a parent) can move it slightly, due to floating point
	/// rounding error - this can cause a perfectly still click to still be considered a drag.
	constexpr float CLICK_TOLERANCE = 1e-5f;

	// X Y Z
	const std::array<glm::vec3, 3> ARROW_AXES = { glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1) };
	// YZ ZX YX
	const std::array<glm::vec3, 3> PLANE_X_AXES = { glm::vec3(0, 1, 0), glm::vec3(0, 0, 1), glm::vec3(0, 1, 0) };
	const std::array<glm::vec3, 3> PLANE_Y_AXES = { glm::vec3(0, 0, 1), glm::vec3(1, 0, 0), glm::vec3(1, 0, 0) };

	const std::array<ImU32, 3> AXIS_COLOURS = {
		IM_COL32(230, 60, 60, 255),  // X: red
		IM_COL32(70, 200, 70, 255),  // Y: green
		IM_COL32(70, 120, 245, 255), // Z: blue
	};
	const ImU32 ACTIVE_COLOUR = IM_COL32(255, 220, 60, 255);
	const ImU32 ORIGIN_COLOUR = IM_COL32(240, 240, 240, 255);
}


namespace Tank::Editor
{
	using namespace Vec2;


	DragTarget TranslateGizmo::getDragTarget() const noexcept
	{
		DragTarget target = DragTarget::None;
		if (m_arrowDragState.base.index >= 0) target = DragTarget::Axis;
		if (m_planeDragState.base.index >= 0)
		{
			if (target != DragTarget::None)
			{
				TE_ERROR("TranslateGizmo > Multiple drag targets: 0. Axis, 1. Plane");
			}
			target = DragTarget::Plane;
		}
		return target;
	}

	void TranslateGizmo::stopDragging()
	{
		DragTarget target = getDragTarget();

		// Handle stopDragging on all appropriate axes
		std::tuple<std::uint64_t, glm::vec3, glm::vec3> data;
		switch (target)
		{
		case DragTarget::Axis:
		{
			data = stopDraggingState(m_arrowDragState.base);
			break;
		}
		case DragTarget::Plane:
		{
			data = stopDraggingState(m_planeDragState.base);
			break;
		}
		default:
			return;
		}

		// Drag on an invalid entity.
		if (std::get<0>(data) == 0)
		{
			TE_WARN("Drag was stopped on an invalid entity (id 0).");
			return;
		}

		// A successful drag has occurred. Store the drag as one operation, which moved entity (`data[0]`) from before (`data[1]`) to after (`data[2]`).
		m_operations.handleOperation(std::make_unique<TranslateAxisGizmoOperation>(std::get<0>(data), std::get<1>(data), std::get<2>(data)));
	}

	std::tuple<std::uint64_t, glm::vec3, glm::vec3> TranslateGizmo::stopDraggingState(BaseDragState &state)
	{
		const std::uint64_t entityId = state.entityDraggedId;
		const glm::vec3 before = state.dragStartTranslation;
		state.index = -1;
		state.entityDraggedId = 0;

		// The entity may have been destroyed mid-drag (e.g. by a script in Play Mode).
		GameEntity *entity = GameEntity::fromUniqueId(entityId);
		if (!entity) return std::make_tuple(0, before, before);

		const glm::vec3 after = entity->transform().translation;
		// If all components of the vector difference are less than CLICK_TOLERANCE, this is considered
		// a click, not a drag, and we do a quick undo for any drift applied.
		if (glm::all(glm::epsilonEqual(before, after, CLICK_TOLERANCE)))
		{
			// Undo any drift from this click, and don't add an operation, as translation is now unchanged.
			entity->transform().translation = before;
		}

		return std::make_tuple(entityId, before, after);
	}

	void TranslateGizmo::draw(GameEntity &entity, const SceneCamera &camera, ImVec2 imImageMin, ImVec2 imImageSize, const TranslateGizmoInput &input)
	{
		if (imImageSize.x <= 0.0f || imImageSize.y <= 0.0f) return;

		DragTarget target = getDragTarget();

		// Stop dragging once the mouse is released, or if a different entity was selected mid-drag.
		// For arrows
		if (target == DragTarget::Axis && (!input.held || m_arrowDragState.base.entityDraggedId != entity.uniqueId())) stopDragging();
		// For planes
		if (target == DragTarget::Plane && (!input.held || m_planeDragState.base.entityDraggedId != entity.uniqueId())) stopDragging();

		glm::mat4 PV = camera.getProjection() * camera.getView();
		glm::mat4 invPV = glm::inverse(PV);
		glm::vec2 imageMin = toGlm(imImageMin);
		glm::vec2 imageSize = toGlm(imImageSize);

		// The depth range the entity can be seen (and dragged) in.
		const float minClipW = std::max(camera.cullNear, 1e-3f);
		const float maxClipW = std::min(camera.cullFar, 1e4f);

		const glm::vec2 mousePos = toGlm(ImGui::GetIO().MousePos);
		glm::vec3 rayOrigin, rayDir;
		Ray::intoScreen(invPV, mousePos, imageMin, imageSize, rayOrigin, rayDir);
		target = getDragTarget();

		if (target == DragTarget::Axis)
		{
			const glm::vec3 &axis = ARROW_AXES[m_arrowDragState.base.index];
			if (input.cameraMoving)
			{
				// Moving the camera moves the mouse ray, which would drag the entity along with it.
				// Instead, keep the entity still, and restart the drag from where it is now, so it
				// carries on from the mouse's position once the camera stops.
				const glm::vec3 current = glm::vec3(VectorSpaces::modelToWorld(entity.transform())[3]);
				if (std::optional<float> t = Line3D::closestParamOnLine(current, axis, rayOrigin, rayDir))
				{
					m_arrowDragState.base.dragStartPos = current;
					m_arrowDragState.dragStartParam = t.value();
				}
				else
				{
					stopDraggingState(m_arrowDragState.base);
				}
			}
			// Move the entity along the dragged axis, keeping the point that was grabbed under the mouse.
			else if (std::optional<float> t = Line3D::closestParamOnLine(m_arrowDragState.base.dragStartPos, axis, rayOrigin, rayDir))
			{
				// Calculate new position with the line equation O + t * V.
				const glm::vec3 newPos = m_arrowDragState.base.dragStartPos + (t.value() - m_arrowDragState.dragStartParam) * axis;

				// Only move the entity within the visible depth range; otherwise it stays where it last was.
				// Otherwise, the entity snaps behind the camera when it exceeds maxClipW, and vice versa
				// when it exceeds minClipW.
				const float depth = (PV * glm::vec4(newPos, 1.0f)).w;
				if (depth >= minClipW && depth <= maxClipW)
				{
					VectorSpaces::setTranslationInWorldSpace(entity.transform(), newPos);
				}
			}
		}
		else if (target == DragTarget::Plane)
		{
			const glm::vec3 &axisX = PLANE_X_AXES[m_planeDragState.base.index];
			const glm::vec3 &axisY = PLANE_Y_AXES[m_planeDragState.base.index];
			if (input.cameraMoving)
			{
				// Moving the camera moves the mouse ray, which would drag the entity along with it.
				// Instead, keep the entity still, and restart the drag from where it is now, so it
				// carries on from the mouse's position once the camera stops.
				const glm::vec3 current = glm::vec3(VectorSpaces::modelToWorld(entity.transform())[3]);
				if (std::optional<glm::vec2> t = Plane3D::closestParamOnPlane(current, axisX, axisY, rayOrigin, rayDir))
				{
					m_planeDragState.base.dragStartPos = current;
					m_planeDragState.dragStartParam = t.value();
				}
				else
				{
					stopDraggingState(m_planeDragState.base);
				}
			}
			// Move the entity along the dragged axis, keeping the point that was grabbed under the mouse.
			else if (std::optional<glm::vec2> t = Plane3D::closestParamOnPlane(m_planeDragState.base.dragStartPos, axisX, axisY, rayOrigin, rayDir))
			{
				// Calculate new position with the plane equation O + t.x * A + t.y * B.
				const glm::vec3 newPos = m_planeDragState.base.dragStartPos +
					(t.value() - m_planeDragState.dragStartParam).x * axisX +
					(t.value() - m_planeDragState.dragStartParam).y * axisY;

				// Only move the entity within the visible depth range; otherwise it stays where it last was.
				// Otherwise, the entity snaps behind the camera when it exceeds maxClipW, and vice versa
				// when it exceeds minClipW.
				const float depth = (PV * glm::vec4(newPos, 1.0f)).w;
				if (depth >= minClipW && depth <= maxClipW)
				{
					VectorSpaces::setTranslationInWorldSpace(entity.transform(), newPos);
				}
			}
		}

		const glm::vec3 origin = glm::vec3(VectorSpaces::modelToWorld(entity.transform())[3]);
		const glm::vec4 originClip = PV * glm::vec4(origin, 1.0f);

		// Stop rendering gizmo if it leaves clip bounds
		if (originClip.w < minClipW || originClip.w > maxClipW) return;

		const float yClip = camera.getProjection()[1][1] * imageSize.y;
		// The size of a pixel in world space at the depth of the entity, so we can scale the arrow to be a fixed size on screen.
		const float imagePixelSizeInWorldSpace = 2.0f * originClip.w / yClip;
		const glm::vec2 originScreen = VectorSpaces::clipToScreen(originClip, imageMin, imageSize);
		ImDrawList *drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRect(imImageMin, ImVec2(imImageMin.x + imImageSize.x, imImageMin.y + imImageSize.y), true);

		// Draw arrows
		{
			// Length of the arrow in world space.
			const float arrowLength = ARROW_LENGTH * imagePixelSizeInWorldSpace;
			std::array<ScreenAxisArrow, 3> arrows;
			for (int i = 0; i < 3; i++)
			{
				glm::vec4 tipClip = PV * glm::vec4(origin + ARROW_AXES[i] * arrowLength, 1.0f);
				bool clipped = false;
				if (tipClip.w < minClipW)
				{
					// The tip is behind the camera - cut the arrow short just in front of the camera.
					// Calculate the interpolation factor `t` such that the tip is at minClipW.
					const float t = (originClip.w - minClipW) / (originClip.w - tipClip.w);
					tipClip = glm::mix(originClip, tipClip, t);
					clipped = true;
				}
				arrows[i] = { i, originScreen, VectorSpaces::clipToScreen(tipClip, imageMin, imageSize), tipClip.w, !clipped };
			}

			int hoveredAxis = calculateHoveredArrow(arrows, input, mousePos);

			// Start dragging the arrow that was clicked.
			if (input.pressed && hoveredAxis >= 0)
			{
				if (std::optional<float> t = Line3D::closestParamOnLine(origin, ARROW_AXES[hoveredAxis], rayOrigin, rayDir))
				{
					m_arrowDragState =
					{
						.base =
						{
							.index = hoveredAxis,
							.entityDraggedId = entity.uniqueId(),
							.dragStartTranslation = entity.transform().translation,
							.dragStartPos = origin,
						},
						.dragStartParam = t.value()
					};
				}
			}

			target = getDragTarget();
			const int activeAxis = target == DragTarget::Axis ? m_arrowDragState.base.index : hoveredAxis;
			if (activeAxis >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

			// Draw the furthest arrows first, so nearer arrows are drawn over them.
			std::sort(arrows.begin(), arrows.end(), [](const ScreenAxisArrow &a, const ScreenAxisArrow &b) { return a.depth > b.depth; });
			for (const ScreenAxisArrow &arrow : arrows)
			{
				drawArrow(drawList, arrow, arrow.axis == activeAxis ? ACTIVE_COLOUR : AXIS_COLOURS[arrow.axis]);
			}
		}

		// Draw planes
		{
			// Length of a square edge in world space.
			const float squareLength = PLANE_LENGTH * imagePixelSizeInWorldSpace;

			std::array<ScreenAxisSquare, 3> squares;
			for (int i = 0; i < 3; i++)
			{
				glm::vec4 xTipClip = PV * glm::vec4(origin + PLANE_X_AXES[i] * squareLength, 1.0f);
				glm::vec4 yTipClip = PV * glm::vec4(origin + PLANE_Y_AXES[i] * squareLength, 1.0f);
				glm::vec4 tipClip = PV * glm::vec4(origin + (PLANE_X_AXES[i] + PLANE_Y_AXES[i]) * squareLength, 1.0f);
				squares[i] =
				{
					i,
					originScreen,
					VectorSpaces::clipToScreen(xTipClip, imageMin, imageSize),
					VectorSpaces::clipToScreen(yTipClip, imageMin, imageSize),
					tipClip.w
				};
			}

			int hoveredSquare = calculateHoveredSquare(squares, input, mousePos);

			// Start dragging the arrow that was clicked.
			if (input.pressed && hoveredSquare >= 0)
			{
				if (std::optional<glm::vec2> t = Plane3D::closestParamOnPlane(origin, PLANE_X_AXES[hoveredSquare], PLANE_Y_AXES[hoveredSquare], rayOrigin, rayDir))
				{
					m_planeDragState =
					{
						.base =
						{
							.index = hoveredSquare,
							.entityDraggedId = entity.uniqueId(),
							.dragStartTranslation = entity.transform().translation,
							.dragStartPos = origin,
						},
						.dragStartParam = t.value()
					};
				}
			}

			target = getDragTarget();
			const int activeAxis = target == DragTarget::Plane ? m_planeDragState.base.index : hoveredSquare;
			if (activeAxis >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

			// Draw the furthest squares first, so nearer squares are drawn over them.
			std::sort(squares.begin(), squares.end(), [](const ScreenAxisSquare &a, const ScreenAxisSquare &b) { return a.depth > b.depth; });
			for (const ScreenAxisSquare &square : squares)
			{
				drawSquare(drawList, square, square.axis == activeAxis ? ACTIVE_COLOUR : AXIS_COLOURS[square.axis]);
			}
		}

		// Draw origin
		drawList->AddCircleFilled(toImGui(originScreen), ORIGIN_RADIUS, ORIGIN_COLOUR);
		drawList->PopClipRect();
	}

	void TranslateGizmo::drawArrow(ImDrawList *drawList, const ScreenAxisArrow &arrow, ImU32 colour)
	{
		const glm::vec2 shaft = arrow.end - arrow.start;
		const float length = glm::length(shaft);

		// If specified, or shaft length is too short e.g. when the axis points (almost) straight at the camera,
		// don't render the head and exit here.
		if (!arrow.hasHead || length <= ARROW_HEAD_LENGTH)
		{
			drawList->AddLine(toImGui(arrow.start), toImGui(arrow.end), colour, ARROW_LINE_THICKNESS);
			return;
		}

		const glm::vec2 dir = shaft / length;
		const glm::vec2 normal = perp(dir);
		// Start the base at 0.5 head lengths before the end of the arrow shaft
		const glm::vec2 headBase = arrow.end - (dir * ARROW_HEAD_LENGTH * 0.5f);

		drawList->AddLine(toImGui(arrow.start), toImGui(arrow.end), colour, ARROW_LINE_THICKNESS);
		drawList->AddTriangleFilled(
			toImGui(arrow.end + (dir * ARROW_HEAD_LENGTH * 0.5f)), // Set the tip of the arrow at 0.5 head lengths after the end of the arrow shaft
			toImGui(headBase + normal * ARROW_HEAD_HALF_WIDTH), // Jut out the arrow base in positive `normal` direction
			toImGui(headBase - normal * ARROW_HEAD_HALF_WIDTH), // Jut out the arrow base in negative `normal` direction
			colour
		);
	}

	void TranslateGizmo::drawSquare(ImDrawList *drawList, const ScreenAxisSquare &square, ImU32 colour)
	{
		glm::vec2 offset = (square.endX - square.start) * 0.1f + (square.endY - square.start) * 0.1f;
		drawList->AddQuadFilled(
			toImGui(offset + square.start),
			toImGui(offset + square.endX),
			toImGui(offset + (square.endX + square.endY) - square.start),
			toImGui(offset + square.endY),
			colour
			//PLANE_LINE_THICKNESS
		);
	}

	int TranslateGizmo::calculateHoveredArrow(const std::array<ScreenAxisArrow, 3> &arrows, const TranslateGizmoInput &input, const glm::vec2 &mousePos) const
	{
		// Find the arrow under the mouse, if any.
		int hoveredAxis = -1;
		DragTarget target = getDragTarget();
		if (target == DragTarget::None && input.hovered)
		{
			float closest = PICK_RADIUS;
			for (const ScreenAxisArrow &arrow : arrows)
			{
				const float distance = Line2D::shortestDistanceBetweenPointAndSegment(mousePos, arrow.start, arrow.end);
				if (distance <= closest)
				{
					closest = distance;
					hoveredAxis = arrow.axis;
				}
			}
		}

		return hoveredAxis;
	}

	int TranslateGizmo::calculateHoveredSquare(const std::array<ScreenAxisSquare, 3> &squares, const TranslateGizmoInput &input, const glm::vec2 &mousePos) const
	{
		// Find the arrow under the mouse, if any.
		int hoveredAxis = -1;
		DragTarget target = getDragTarget();
		if (target == DragTarget::None && input.hovered)
		{
			float closest = PICK_RADIUS;
			for (const ScreenAxisSquare &square : squares)
			{
				const float distance = Line2D::shortestDistanceBetweenPointAndSegment(mousePos, square.start, (square.endX + square.endY) - square.start);
				if (distance <= closest)
				{
					closest = distance;
					hoveredAxis = square.axis;
				}
			}
		}

		return hoveredAxis;
	}
}