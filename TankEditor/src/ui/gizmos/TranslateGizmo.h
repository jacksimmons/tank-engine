#pragma once
#include <imgui.h>


namespace Tank
{
	class GameEntity;
	class SceneCamera;
}
namespace Tank::Editor
{
	/// @brief An arrow of the gizmo, in screen space.
	struct ScreenArrow
	{
		int axis;
		glm::vec2 start;
		glm::vec2 end;
		/// @brief Clip-space w of the tip, used to draw further arrows first.
		float depth;
		/// @brief False if the arrow was cut short because its tip was behind the camera.
		bool hasHead;
	};

	struct TranslateGizmoInput
	{
		/// @brief Whether the mouse is over the scene image.
		bool hovered;
		/// @brief Whether the left mouse button was pressed on the scene image this frame.
		bool pressed;
		/// @brief Whether the left mouse button that was pressed on the scene image is still held.
		bool held;
		/// @brief Whether the camera is being moved this frame. If true, disables translation.
		bool cameraMoving;
	};


	/// @brief The arrow part of the translation gizmo set.
	/// Draws axis arrows over a scene image, and allows dragging them to move an entity along that axis.
	/// X: Red, Y: Green, Z: Blue
	class TranslateGizmo
	{
	private:
		class TranslateAxisGizmo
		{
		private:
			/// @brief Index of the axis being dragged (0 = X, 1 = Y, 2 = Z), or -1 if not dragging.
			int m_dragAxis = -1;
			/// @brief The entity being dragged.
			const GameEntity *m_dragEntity = nullptr;
			/// @brief World position of the entity when the drag started.
			glm::vec3 m_dragStartPos = glm::vec3(0.0f);
			/// @brief Where the mouse ray was along the axis (from m_dragStartPos) when the drag started.
			float m_dragStartParam = 0.0f;

			static void drawArrow(ImDrawList *drawList, const ScreenArrow &arrow, ImU32 colour);

			void dragArrow();
			int calculateHoveredAxis(const std::array<ScreenArrow, 3> &arrows, const TranslateGizmoInput &input, const glm::vec2 &mousePos) const;
			bool isDragging() const noexcept { return m_dragAxis >= 0; }
		public:
			/// @brief Draws the gizmo for `entity`, and moves it if an arrow is being dragged.
			/// Call after drawing the scene image, in the same window.
			/// @param camera The camera the scene image was rendered with.
			/// @param imageMin Screen position of the image's top-left corner.
			/// @param imageSize Size of the image on screen.
			void draw(GameEntity &entity, const SceneCamera &camera, ImVec2 imageMin, ImVec2 imageSize, const TranslateGizmoInput &input);

			void stopDragging() noexcept { m_dragAxis = -1; m_dragEntity = nullptr; }
		};

		TranslateAxisGizmo m_axisGizmo;
	public:
		TranslateGizmo() : m_axisGizmo() {}

		void draw(GameEntity &entity, const SceneCamera &camera, ImVec2 imageMin, ImVec2 imageSize, const TranslateGizmoInput &input);
		void stopDragging() noexcept;
	};
}
