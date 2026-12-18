#pragma once
#include <array>
#include <imgui.h>
#include "TranslateGizmoInput.h"


namespace Tank
{
	class GameEntity;
	class SceneCamera;
}
namespace Tank::Editor
{
	class EditorOperationManager;

	/// @brief An arrow of the gizmo, in screen space.
	struct ScreenAxisArrow
	{
		int axis;
		// Origin of the arrow
		glm::vec2 start;
		// Tip of the arrow
		glm::vec2 end;
		/// @brief Clip-space w of the tip, used to draw further arrows first.
		float depth;
		/// @brief False if the arrow was cut short because its tip was behind the camera.
		bool hasHead;
	};

	/// @brief A square of the gizmo, in screen space.
	struct ScreenAxisSquare
	{
		int axis;
		/// @brief The square's corners, projected from world space, in clockwise order on screen
		/// starting from the origin.
		std::array<glm::vec2, 4> corners;
		/// @brief Clip-space w of the square's centre, used to draw further squares first.
		float depth;
		/// @brief How opaque to draw the square (0-1).
		float opacity;
	};

	/// @brief Represents a target for dragging, if any.
	enum class DragTarget
	{
		None,
		Axis,
		Plane
	};

	/// @brief A state representing the drag state for a single axis.
	struct BaseDragState
	{
		/// @brief
		/// Index of the arrow or plane being dragged, or -1 if not dragging any.
		int index = -1;
		/// @brief The entity being dragged; 0 if none.
		std::uint64_t entityDraggedId = 0;
		/// @brief Translation (relative to the parent) of the entity when the drag started.
		glm::vec3 dragStartTranslation = glm::vec3(0.0f);
		/// @brief World position of the entity when the drag started (or restarted, after the camera moved).
		glm::vec3 dragStartPos = glm::vec3(0.0f);
		/// @brief Screen position of the mouse when the drag started (or restarted).
		glm::vec2 dragStartMouse = glm::vec2(0.0f);
		/// @brief Size of a screen pixel in world space, at the entity's depth when the drag started (or restarted).
		/// Each pixel the mouse moves moves the entity by at most this much, so movement is linear in the mouse's.
		/// It is fixed for the whole drag: if it were measured each frame, it would grow as the entity moved away
		/// from the camera, so the entity would speed up the further it went.
		float worldPerPixel = 0.0f;
	};
	struct ArrowDragState
	{
		BaseDragState base = {};
		/// @brief Unit direction the dragged axis points in on screen, when the drag started (or restarted).
		glm::vec2 screenAxisDir = glm::vec2(0.0f);
	};
	struct PlaneDragState
	{
		BaseDragState base = {};
		/// @brief How far (in pixels) the entity appears to move on screen, when it moves `worldPerPixel`
		/// along each of the square's two axes, when the drag started (or restarted).
		glm::vec2 screenAxisX = glm::vec2(0.0f);
		glm::vec2 screenAxisY = glm::vec2(0.0f);
	};

	/// @brief The translation gizmo.
	/// Draws axis arrows over a scene image, and allows dragging them to move an entity along that axis.
	/// Draws planes orthogonal to each axis, to allow dragging across the other two axes.
	/// Arrow Colours:
	/// X: Red, Y: Green, Z: Blue
	/// Plane Colours:
	/// YZ: Red, XZ: Green, XY: Blue
	class TranslateGizmo
	{
	private:
		/// @brief Each finished drag is passed to this, so that it can be undone.
		EditorOperationManager &m_operations;

		ArrowDragState m_arrowDragState;
		PlaneDragState m_planeDragState;

		static void drawArrow(ImDrawList *drawList, const ScreenAxisArrow &arrow, ImU32 colour);
		static void drawSquare(ImDrawList *drawList, const ScreenAxisSquare &square, ImU32 colour);

		std::tuple<std::uint64_t, glm::vec3, glm::vec3> stopDraggingState(BaseDragState &dragState);

		int calculateHoveredArrow(const std::array<ScreenAxisArrow, 3> &arrows, const TranslateGizmoInput &input, const glm::vec2 &mousePos) const;
		int calculateHoveredSquare(const std::array<ScreenAxisSquare, 3> &squares, const TranslateGizmoInput &input, const glm::vec2 &mousePos) const;
		DragTarget getDragTarget() const noexcept;
		std::optional<BaseDragState &> getDragTargetState(DragTarget target) noexcept;
	public:
		explicit TranslateGizmo(EditorOperationManager &operations) : m_operations(operations) {}

		/// @brief Draws the gizmo for `entity`, and moves it if an arrow or plane is being dragged.
		/// Call after drawing the scene image, in the same window.
		/// @param camera The camera the scene image was rendered with.
		/// @param imageMin Screen position of the image's top-left corner.
		/// @param imageSize Size of the image on screen.
		void draw(GameEntity &entity, const SceneCamera &camera, ImVec2 imageMin, ImVec2 imageSize, const TranslateGizmoInput &input);

		/// @brief Ends the drag, if any, passing it to the operation manager as one operation, if successful.
		void stopDragging();
	};
}
