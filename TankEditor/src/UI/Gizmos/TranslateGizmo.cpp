#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <imgui.h>
#include <glm/gtc/epsilon.hpp>
#include <Components/Transform.h>
#include <Scene/GameEntity.h>
#include <Scene/SceneCamera.h>
#include <Vectors/Vec2.h>
#include <Math/Line.h>
#include <Math/Ray.h>
#include <Transformations/MatrixTransformations.h>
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
	/// @brief Thickness of the two solid lines along a square's outer edges, joining its two axes.
	constexpr float PLANE_LINE_THICKNESS = 2.5f;
	/// @brief Opacity of a square's fill (0 = invisible, 1 = solid).
	constexpr float PLANE_FILL_ALPHA = 0.5f;
	/// @brief Gap between the origin and the square, applied to both axes, so the squares don't overlap at the origin.
	constexpr float PLANE_OFFSET = 0.0f;
	/// @brief Facing value at which a square is fully faded out.
	/// A value of 0 fades squares in from fully edge-on.
	/// Squares can't be grabbed until PLANE_PICK_OPACITY, which is what stops drags on near
	/// edge-on planes (where tiny mouse movements move the entity huge distances).
	constexpr float PLANE_MIN_FACING = 0.0f;
	/// @brief Squares fade in as their plane turns to face the camera:
	/// - Invisible at PLANE_MIN_FACING
	/// - Fully visible at PLANE_FULL_FACING
	/// A square is roughly PLANE_LENGTH * facing pixels wide on screen,
	/// so without this fade, squares can overlap with one of its arrows,
	/// due to the line thickness.
	constexpr float PLANE_FULL_FACING = 0.35f;
	static_assert(PLANE_MIN_FACING < PLANE_FULL_FACING);
	/// @brief A square can only be grabbed once it has faded in at least this much (0-1), 
	/// to prevent very thin squares from stealing input from arrows.
	constexpr float PLANE_PICK_OPACITY = 0.5f;

	constexpr float ORIGIN_RADIUS = 4.0f;
	/// @brief How close the mouse must be to a gizmo part to grab it.
	constexpr float PICK_RADIUS = 8.0f;
	/// @brief A drag which moves the entity less than this (on every axis) is treated as a click.
	/// Any such clicks do not move the entity.
	/// Even if the mouse doesn't move, converting an entity's translation to world space and back
	/// (the gizmo does this for entities with a parent) can move it slightly, due to floating point
	/// rounding error - this can cause a perfectly still click to still be considered a drag.
	constexpr float CLICK_TOLERANCE = 1e-5f;
	/// @brief An arrow can only be dragged if moving the entity one pixel's worth along its axis moves it
	/// at least this many pixels on screen. Below this, the axis points (almost) straight at the camera,
	/// so it has no clear direction on screen.
	constexpr float MIN_SCREEN_AXIS_LENGTH = 0.03f;
	/// @brief A square can only be dragged if its two axes (as in MIN_SCREEN_AXIS_LENGTH) span at least this
	/// area on screen. Below this, the square is (almost) edge-on, so its axes point (almost) the same way on screen.
	constexpr float MIN_SCREEN_PLANE_AREA = 1e-3f;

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

	/// @brief Returns `colour` with its alpha replaced by `alpha` (0-1).
	ImU32 withAlpha(ImU32 colour, float alpha)
	{
		const ImU32 a = static_cast<ImU32>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
		// RGB colour bits | Alpha colour bits
		return (colour & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
	}

	/// @brief Projects world positions onto the scene image.
	struct ScreenProjector
	{
		glm::mat4 PV;
		glm::vec2 imageMin;
		glm::vec2 imageSize;
		/// @brief projection[1][1] times the image's height in pixels.
		/// A world-space length L, facing the camera at clip-space depth w, is L * yClip / (2 * w) pixels long on screen.
		float yClip;

		ScreenProjector(const Tank::SceneCamera &camera, const glm::vec2 &imageMin, const glm::vec2 &imageSize)
			: PV(camera.getProjection() * camera.getView()), imageMin(imageMin), imageSize(imageSize),
			  yClip(camera.getProjection()[1][1] * imageSize.y) {}

		glm::vec2 toScreen(const glm::vec3 &worldPos) const
		{
			return Tank::Matrix::clipToScreen(PV * glm::vec4(worldPos, 1.0f), imageMin, imageSize);
		}

		/// @brief The size of a screen pixel in world space, at the depth of `worldPos`.
		float worldPerPixel(const glm::vec3 &worldPos) const
		{
			return 2.0f * (PV * glm::vec4(worldPos, 1.0f)).w / yClip;
		}

		/// @brief How far (in pixels) `worldPos` appears to move on screen, when it moves `distance` along `axis`.
		glm::vec2 screenAxis(const glm::vec3 &worldPos, const glm::vec3 &axis, float distance) const
		{
			return toScreen(worldPos + axis * distance) - toScreen(worldPos);
		}
	};

	/// @brief Starts (or restarts) dragging the arrow `state.base.index`, from the entity at `worldPos` and the
	/// mouse at `mousePos`.
	/// @return False if the arrow can't be dragged, as its axis points (almost) straight at the camera.
	bool startArrowDrag(Tank::Editor::ArrowDragState &state, const ScreenProjector &projector, const glm::vec3 &worldPos, const glm::vec2 &mousePos)
	{
		const float worldPerPixel = projector.worldPerPixel(worldPos);
		const glm::vec2 screenAxis = projector.screenAxis(worldPos, ARROW_AXES[state.base.index], worldPerPixel);
		const float screenLength = glm::length(screenAxis);
		// Written this way round so NaN fails too.
		if (!(screenLength >= MIN_SCREEN_AXIS_LENGTH)) return false;

		state.base.dragStartPos = worldPos;
		state.base.dragStartMouse = mousePos;
		state.base.worldPerPixel = worldPerPixel;
		state.screenAxisDir = screenAxis / screenLength;
		return true;
	}

	/// @brief Starts (or restarts) dragging the square `state.base.index`, from the entity at `worldPos` and the
	/// mouse at `mousePos`.
	/// @return False if the square can't be dragged, as it is (almost) edge-on to the camera.
	bool startPlaneDrag(Tank::Editor::PlaneDragState &state, const ScreenProjector &projector, const glm::vec3 &worldPos, const glm::vec2 &mousePos)
	{
		const float worldPerPixel = projector.worldPerPixel(worldPos);
		const glm::vec2 screenAxisX = projector.screenAxis(worldPos, PLANE_X_AXES[state.base.index], worldPerPixel);
		const glm::vec2 screenAxisY = projector.screenAxis(worldPos, PLANE_Y_AXES[state.base.index], worldPerPixel);
		// Written this way round so NaN fails too.
		if (!(std::abs(Tank::Vec2::cross(screenAxisX, screenAxisY)) >= MIN_SCREEN_PLANE_AREA)) return false;

		state.base.dragStartPos = worldPos;
		state.base.dragStartMouse = mousePos;
		state.base.worldPerPixel = worldPerPixel;
		state.screenAxisX = screenAxisX;
		state.screenAxisY = screenAxisY;
		return true;
	}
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

		const ScreenProjector projector(camera, toGlm(imImageMin), toGlm(imImageSize));
		const glm::mat4 &PV = projector.PV;
		glm::mat4 invPV = glm::inverse(PV);
		const glm::vec2 &imageMin = projector.imageMin;
		const glm::vec2 &imageSize = projector.imageSize;

		// The depth range the entity can be seen (and dragged) in.
		const float minClipW = std::max(camera.cullNear, 1e-3f);
		const float maxClipW = std::min(camera.cullFar, 1e4f);

		const glm::vec2 mousePos = toGlm(ImGui::GetIO().MousePos);
		target = getDragTarget();

		// Drags move the entity linearly with the mouse: each pixel the mouse moves, moves the entity by
		// (at most) one pixel's worth of world space, at its depth when the drag started.
		// Keeping the grabbed point exactly under the mouse instead (by casting the mouse ray onto the axis or
		// plane) moves the entity faster and faster as the mouse nears where the axis or plane vanishes on screen,
		// with the entity shooting off to (or past) the horizon, so isn't done.
		if (target == DragTarget::Axis)
		{
			const glm::vec3 &axis = ARROW_AXES[m_arrowDragState.base.index];
			if (input.cameraMoving)
			{
				// Moving the camera changes how the axis appears on screen, which would move the entity.
				// Instead, keep the entity still, and restart the drag from where it is now, so it
				// carries on from the mouse's position once the camera stops.
				const glm::vec3 current = glm::vec3(Matrix::modelToWorld(entity.transform())[3]);
				if (!startArrowDrag(m_arrowDragState, projector, current, mousePos)) stopDragging();
			}
			else
			{
				// Move the entity along the dragged axis, by however far the mouse has moved along the arrow on screen.
				const ArrowDragState &state = m_arrowDragState;
				const float distance = glm::dot(mousePos - state.base.dragStartMouse, state.screenAxisDir) * state.base.worldPerPixel;
				const glm::vec3 newPos = state.base.dragStartPos + distance * axis;

				// Only move the entity within the visible depth range; otherwise it stays where it last was.
				// Otherwise, the entity snaps behind the camera when it exceeds maxClipW, and vice versa
				// when it exceeds minClipW.
				const float depth = (PV * glm::vec4(newPos, 1.0f)).w;
				if (depth >= minClipW && depth <= maxClipW)
				{
					Matrix::setTranslationInWorldSpace(entity.transform(), newPos);
				}
			}
		}
		else if (target == DragTarget::Plane)
		{
			const glm::vec3 &axisX = PLANE_X_AXES[m_planeDragState.base.index];
			const glm::vec3 &axisY = PLANE_Y_AXES[m_planeDragState.base.index];
			if (input.cameraMoving)
			{
				// Moving the camera changes how the square appears on screen, which would move the entity.
				// Instead, keep the entity still, and restart the drag from where it is now, so it
				// carries on from the mouse's position once the camera stops.
				const glm::vec3 current = glm::vec3(Matrix::modelToWorld(entity.transform())[3]);
				if (!startPlaneDrag(m_planeDragState, projector, current, mousePos)) stopDragging();
			}
			else
			{
				const PlaneDragState &state = m_planeDragState;
				const glm::vec2 mouseDelta = mousePos - state.base.dragStartMouse;

				// Find the movement along the square's axes (in units of worldPerPixel) which moves the entity the same
				// way as the mouse on screen: move.x * screenAxisX + move.y * screenAxisY = mouseDelta.
				glm::vec2 move = glm::inverse(glm::mat2(state.screenAxisX, state.screenAxisY)) * mouseDelta;
				// Then keep that direction, but move the entity as far as the mouse moved. Matching the mouse exactly
				// would move the entity further than the mouse wherever the square is at an angle to the screen.
				const float moveLength = glm::length(move);
				if (moveLength > 0.0f) move *= glm::length(mouseDelta) / moveLength;

				const glm::vec3 newPos = state.base.dragStartPos + (move.x * axisX + move.y * axisY) * state.base.worldPerPixel;

				// Only move the entity within the visible depth range; otherwise it stays where it last was.
				// Otherwise, the entity snaps behind the camera when it exceeds maxClipW, and vice versa
				// when it exceeds minClipW.
				const float depth = (PV * glm::vec4(newPos, 1.0f)).w;
				if (depth >= minClipW && depth <= maxClipW)
				{
					Matrix::setTranslationInWorldSpace(entity.transform(), newPos);
				}
			}
		}

		const glm::vec3 origin = glm::vec3(Matrix::modelToWorld(entity.transform())[3]);
		const glm::vec4 originClip = PV * glm::vec4(origin, 1.0f);

		// Stop rendering gizmo if it leaves clip bounds
		if (originClip.w < minClipW || originClip.w > maxClipW) return;

		// The size of a pixel in world space at the depth of the entity, so we can scale the arrow to be a fixed size on screen.
		const float imagePixelSizeInWorldSpace = projector.worldPerPixel(origin);
		const glm::vec2 originScreen = Matrix::clipToScreen(originClip, imageMin, imageSize);
		ImDrawList *drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRect(imImageMin, ImVec2(imImageMin.x + imImageSize.x, imImageMin.y + imImageSize.y), true);

		// Build arrows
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
			arrows[i] = { i, originScreen, Matrix::clipToScreen(tipClip, imageMin, imageSize), tipClip.w, !clipped };
		}

		// Build squares
		std::array<ScreenAxisSquare, 3> squares;
		{
			// Direction from the camera to the entity (works for both perspective and orthographic cameras).
			glm::vec3 viewRayOrigin, viewDir;
			Ray::intoScreen(invPV, originScreen, imageMin, imageSize, viewRayOrigin, viewDir);

			// Gap from the origin, in world space.
			const float inner = PLANE_OFFSET * imagePixelSizeInWorldSpace;
			// Extent of the square, in world space.
			const float outer = (PLANE_OFFSET + PLANE_LENGTH) * imagePixelSizeInWorldSpace;
			for (int i = 0; i < 3; i++)
			{
				const glm::vec3 &axisX = PLANE_X_AXES[i];
				const glm::vec3 &axisY = PLANE_Y_AXES[i];

				// Project each corner of the world-space square, rather than building a parallelogram in
				// screen space, so the square has correct perspective and lines up with the arrows.
				const std::array<glm::vec3, 4> worldCorners = {
					origin + axisX * inner + axisY * inner,
					origin + axisX * outer + axisY * inner,
					origin + axisX * outer + axisY * outer,
					origin + axisX * inner + axisY * outer,
				};

				ScreenAxisSquare &square = squares[i];
				square.axis = i;

				// |cos| of the angle between the plane's normal and the view direction.
				// 0 when the plane is edge-on to the camera, 1 when it faces the camera.
				const float facing = std::abs(glm::dot(glm::cross(axisX, axisY), viewDir));
				
				// Fade the square in as its plane turns to face the camera.
				square.opacity = glm::smoothstep(PLANE_MIN_FACING, PLANE_FULL_FACING, facing);
				for (int cornerIdx = 0; cornerIdx < 4; cornerIdx++)
				{
					const glm::vec4 cornerClip = PV * glm::vec4(worldCorners[cornerIdx], 1.0f);
					if (cornerClip.w < minClipW) square.opacity = 0.0f;
					square.corners[cornerIdx] = Matrix::clipToScreen(cornerClip, imageMin, imageSize);
				}
				square.depth = (PV * glm::vec4(origin + (axisX + axisY) * ((inner + outer) * 0.5f), 1.0f)).w;

				// ImGui's anti-aliased fill expects clockwise winding order (on screen, where y points down).
				// We need to flip winding order depending on which side of the plane the camera is on.
				const glm::vec2 d1 = square.corners[2] - square.corners[0];
				const glm::vec2 d2 = square.corners[3] - square.corners[1];
				float z = Vec2::cross(d1, d2);
				if (Vec2::windingOrder(z, true) == WindingOrder::AntiClockwise)
				{
					std::swap(square.corners[1], square.corners[3]);
				}
			}
		}

		// The squares are small and sit right next to the arrow shafts, so they take priority over arrows
		// when hovered.
		int hoveredSquare = calculateHoveredSquare(squares, input, mousePos);
		int hoveredAxis = hoveredSquare >= 0 ? -1 : calculateHoveredArrow(arrows, input, mousePos);

		// Start dragging the arrow that was clicked.
		if (input.pressed && hoveredAxis >= 0)
		{
			ArrowDragState state =
			{
				.base =
				{
					.index = hoveredAxis,
					.entityDraggedId = entity.uniqueId(),
					.dragStartTranslation = entity.transform().translation,
				},
			};
			if (startArrowDrag(state, projector, origin, mousePos)) m_arrowDragState = state;
		}
		// Start dragging the square that was clicked.
		else if (input.pressed && hoveredSquare >= 0)
		{
			PlaneDragState state =
			{
				.base =
				{
					.index = hoveredSquare,
					.entityDraggedId = entity.uniqueId(),
					.dragStartTranslation = entity.transform().translation,
				},
			};
			if (startPlaneDrag(state, projector, origin, mousePos)) m_planeDragState = state;
		}

		target = getDragTarget();
		// Set the active arrow and square gizmo, and if either have a non-empty value,
		// change the mouse cursor.
		const int activeAxis = target == DragTarget::Axis ? m_arrowDragState.base.index : hoveredAxis;
		const int activeSquare = target == DragTarget::Plane ? m_planeDragState.base.index : hoveredSquare;
		if (activeAxis >= 0 || activeSquare >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

		// Draw squares
		// Squares are drawn under the arrows; each square's inner edges run along the middle of two arrow shafts,
		// so drawing it on top would paint over half of each shaft.
		// Draw the furthest squares first, so nearer squares are drawn over them.
		std::sort(squares.begin(), squares.end(), [](const ScreenAxisSquare &a, const ScreenAxisSquare &b) { return a.depth > b.depth; });
		for (const ScreenAxisSquare &square : squares)
		{
			if (square.opacity <= 0.0f) continue;
			drawSquare(drawList, square, square.axis == activeSquare ? ACTIVE_COLOUR : AXIS_COLOURS[square.axis]);
		}

		// Draw arrows
		// Draw the furthest arrows first, so nearer arrows are drawn over them.
		std::sort(arrows.begin(), arrows.end(), [](const ScreenAxisArrow &a, const ScreenAxisArrow &b) { return a.depth > b.depth; });
		for (const ScreenAxisArrow &arrow : arrows)
		{
			drawArrow(drawList, arrow, arrow.axis == activeAxis ? ACTIVE_COLOUR : AXIS_COLOURS[arrow.axis]);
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
		const std::array<ImVec2, 4> corners = {
			toImGui(square.corners[0]),
			toImGui(square.corners[1]),
			toImGui(square.corners[2]),
			toImGui(square.corners[3]),
		};

		// Translucent quad
		drawList->AddQuadFilled(corners[0], corners[1], corners[2], corners[3], withAlpha(colour, PLANE_FILL_ALPHA * square.opacity));

		// Solid lines along the two outer edges, from one axis, through the outer corner (corners[2]), to the other axis.
		// The ends meet the axes when PLANE_OFFSET is 0.
		const std::array<ImVec2, 3> outline = { corners[1], corners[2], corners[3] };
		drawList->AddPolyline(outline.data(), static_cast<int>(outline.size()), withAlpha(colour, square.opacity), ImDrawFlags_None, PLANE_LINE_THICKNESS);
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
		// Find the square under the mouse, if any. Where squares overlap on screen, pick the nearest.
		int hoveredAxis = -1;
		DragTarget target = getDragTarget();
		if (target == DragTarget::None && input.hovered)
		{
			float nearestDepth = std::numeric_limits<float>::max();
			for (const ScreenAxisSquare &square : squares)
			{
				if (square.opacity < PLANE_PICK_OPACITY || square.depth >= nearestDepth) continue;

				// The (convex, clockwise) square contains the mouse if the mouse is contained by
				// all sides.
				bool mouseContained = true;
				for (int cornerIdx = 0; cornerIdx < 4; cornerIdx++)
				{
					const glm::vec2 edge = square.corners[(cornerIdx + 1) % 4] - square.corners[cornerIdx];
					const glm::vec2 toMouse = mousePos - square.corners[cornerIdx];
					const float z = Vec2::cross(edge, toMouse);
					// If `toMouse` is ACW from `edge`, it is outside the square.
					if (Vec2::windingOrder(z, true) == WindingOrder::AntiClockwise)
					{
						mouseContained = false;
						break;
					}
				}

				// If the mouse is contained, this square is a candidate for `target`.
				if (mouseContained)
				{
					nearestDepth = square.depth;
					hoveredAxis = square.axis;
				}
			}
		}

		return hoveredAxis;
	}
}