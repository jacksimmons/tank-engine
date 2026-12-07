#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <imgui.h>
#include <glm/gtc/epsilon.hpp>
#include <components/Transform.h>
#include <scene/GameEntity.h>
#include <scene/SceneCamera.h>
#include <vectors/Vec2.h>
#include <math/Line.h>
#include <math/Ray.h>
#include <transformations/VectorSpaces.h>
#include <ui/OperationManagement/TranslateAxisGizmoOperation.h>
#include "TranslateGizmo.h"


namespace
{
	// Sizes are in screen pixels, so the gizmo stays the same size on screen at any distance.
	constexpr float ARROW_LENGTH = 100.0f;
	constexpr float HEAD_LENGTH = 16.0f;
	constexpr float HEAD_HALF_WIDTH = 7.0f;
	constexpr float LINE_THICKNESS = 3.0f;
	constexpr float ORIGIN_RADIUS = 4.0f;
	/// @brief How close the mouse must be to an arrow to grab it.
	constexpr float PICK_RADIUS = 8.0f;
	/// @brief A drag which moves the entity less than this (on every axis) is treated as a click.
	/// Any such clicks do not move the entity.
	/// Even if the mouse doesn't move, converting an entity's translation to world space and back
	/// (the gizmo does this for entities with a parent) can move it slightly, due to floating point
	/// rounding error - this can cause a perfectly still click to still be considered a drag.
	constexpr float CLICK_TOLERANCE = 1e-5f;

	const std::array<glm::vec3, 3> AXES = { glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1) };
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


	void TranslateGizmo::draw(GameEntity &entity, const SceneCamera &camera, ImVec2 imImageMin, ImVec2 imImageSize, const TranslateGizmoInput &input)
	{
		m_axisGizmo.draw(entity, camera, imImageMin, imImageSize, input);
	}


	void TranslateGizmo::stopDragging()
	{
		m_axisGizmo.stopDragging();
	}


	void TranslateGizmo::TranslateAxisGizmo::stopDragging()
	{
		if (!isDragging()) return;

		const std::uint64_t entityId = m_dragEntityId;
		const glm::vec3 before = m_dragStartTranslation;
		m_dragAxis = -1;
		m_dragEntityId = 0;

		// The entity may have been destroyed mid-drag (e.g. by a script in Play Mode).
		GameEntity *entity = GameEntity::fromUniqueId(entityId);
		if (!entity) return;

		const glm::vec3 after = entity->transform().translation;
		// If all components of the vector difference are less than CLICK_TOLERANCE, this is considered
		// a click, not a drag, and we do a quick undo for any drift applied.
		if (glm::all(glm::epsilonEqual(before, after, CLICK_TOLERANCE)))
		{
			// Undo any drift from this click, and don't add an operation, as translation is now unchanged.
			entity->transform().translation = before;
			return;
		}

		// A successful drag has occurred. Store the drag as one operation, which moved `entityId` from
		// `before` to `after`.
		m_operations.handleOperation(std::make_unique<TranslateAxisGizmoOperation>(entityId, before, after));
	}


	void TranslateGizmo::TranslateAxisGizmo::draw(GameEntity &entity, const SceneCamera &camera, ImVec2 imImageMin, ImVec2 imImageSize, const TranslateGizmoInput &input)
	{
		if (imImageSize.x <= 0.0f || imImageSize.y <= 0.0f) return;

		// Stop dragging once the mouse is released, or if a different entity was selected mid-drag.
		if (isDragging() && (!input.held || m_dragEntityId != entity.uniqueId())) stopDragging();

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

		if (isDragging())
		{
			const glm::vec3 &axis = AXES[m_dragAxis];
			if (input.cameraMoving)
			{
				// Moving the camera moves the mouse ray, which would drag the entity along with it.
				// Instead, keep the entity still, and restart the drag from where it is now, so it
				// carries on from the mouse's position once the camera stops.
				const glm::vec3 current = glm::vec3(VectorSpaces::modelToWorld(entity.transform())[3]);
				if (std::optional<float> t = Line3D::closestParamOnLine(current, axis, rayOrigin, rayDir))
				{
					m_dragStartPos = current;
					m_dragStartParam = *t;
				}
				else
				{
					stopDragging();
				}
			}
			// Move the entity along the dragged axis, keeping the point that was grabbed under the mouse.
			else if (std::optional<float> t = Line3D::closestParamOnLine(m_dragStartPos, axis, rayOrigin, rayDir))
			{
				// Calculate new position with the line equation O + t * V.
				const glm::vec3 newPos = m_dragStartPos + (t.value() - m_dragStartParam) * axis;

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
		// Length of the arrow in world space.
		const float arrowLength = ARROW_LENGTH * imagePixelSizeInWorldSpace;

		const glm::vec2 originScreen = VectorSpaces::clipToScreen(originClip, imageMin, imageSize);
		std::array<ScreenArrow, 3> arrows;
		for (int i = 0; i < 3; i++)
		{
			glm::vec4 tipClip = PV * glm::vec4(origin + AXES[i] * arrowLength, 1.0f);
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

		int hoveredAxis = calculateHoveredAxis(arrows, input, mousePos);

		// Start dragging the arrow that was clicked.
		if (input.pressed && hoveredAxis >= 0)
		{
			if (std::optional<float> t = Line3D::closestParamOnLine(origin, AXES[hoveredAxis], rayOrigin, rayDir))
			{
				m_dragAxis = hoveredAxis;
				m_dragEntityId = entity.uniqueId();
				m_dragStartTranslation = entity.transform().translation;
				m_dragStartPos = origin;
				m_dragStartParam = t.value();
			}
		}

		const int activeAxis = isDragging() ? m_dragAxis : hoveredAxis;
		if (activeAxis >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

		ImDrawList *drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRect(imImageMin, ImVec2(imImageMin.x + imImageSize.x, imImageMin.y + imImageSize.y), true);
		{
			// Draw the furthest arrows first, so nearer arrows are drawn over them.
			std::sort(arrows.begin(), arrows.end(), [](const ScreenArrow &a, const ScreenArrow &b) { return a.depth > b.depth; });
			for (const ScreenArrow &arrow : arrows)
			{
				drawArrow(drawList, arrow, arrow.axis == activeAxis ? ACTIVE_COLOUR : AXIS_COLOURS[arrow.axis]);
			}
			drawList->AddCircleFilled(toImGui(originScreen), ORIGIN_RADIUS, ORIGIN_COLOUR);
		}
		drawList->PopClipRect();
	}

	void TranslateGizmo::TranslateAxisGizmo::drawArrow(ImDrawList *drawList, const ScreenArrow &arrow, ImU32 colour)
	{
		const glm::vec2 shaft = arrow.end - arrow.start;
		const float length = glm::length(shaft);

		// If specified, or shaft length is too short e.g. when the axis points (almost) straight at the camera,
		// don't render the head and exit here.
		if (!arrow.hasHead || length <= HEAD_LENGTH)
		{
			drawList->AddLine(toImGui(arrow.start), toImGui(arrow.end), colour, LINE_THICKNESS);
			return;
		}

		const glm::vec2 dir = shaft / length;
		const glm::vec2 normal = perp(dir);
		// Start the base at 0.5 head lengths before the end of the arrow shaft
		const glm::vec2 headBase = arrow.end - (dir * HEAD_LENGTH * 0.5f);

		drawList->AddLine(toImGui(arrow.start), toImGui(arrow.end), colour, LINE_THICKNESS);
		drawList->AddTriangleFilled(
			toImGui(arrow.end + (dir * HEAD_LENGTH * 0.5f)), // Set the tip of the arrow at 0.5 head lengths after the end of the arrow shaft
			toImGui(headBase + normal * HEAD_HALF_WIDTH), // Jut out the arrow base in positive `normal` direction
			toImGui(headBase - normal * HEAD_HALF_WIDTH), // Jut out the arrow base in negative `normal` direction
			colour
		);
	}

	int TranslateGizmo::TranslateAxisGizmo::calculateHoveredAxis(const std::array<ScreenArrow, 3> &arrows, const TranslateGizmoInput &input, const glm::vec2 &mousePos) const
	{
		// Find the arrow under the mouse, if any.
		int hoveredAxis = -1;
		if (!isDragging() && input.hovered)
		{
			float closest = PICK_RADIUS;
			for (const ScreenArrow &arrow : arrows)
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
}
