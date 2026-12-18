#pragma once


namespace Tank::Editor
{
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
}