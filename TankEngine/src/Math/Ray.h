#pragma once


namespace Tank
{
	namespace Ray
	{
		/// @brief Casts a ray into the screen at position `screen`, using the inverse PV to transform back to world space.
		/// The ray starts on the near plane, and passes through whatever is drawn at `screen`.
		/// @param invPV Inverse of the projection * view matrix the scene was drawn with.
		/// @param screen Screen position to cast the ray through, e.g. the mouse position.
		/// @param screenMin Screen position of the top-left corner of the area the scene is drawn in.
		/// @param screenSize Size of the area the scene is drawn in, on screen.
		/// @param outOrigin Set to the ray's origin, on the near plane, in world space.
		/// @param outDir Set to the ray's direction in world space, normalised.
		TANK_API void intoScreen(const glm::mat4 &invPV, const glm::vec2 &screen, const glm::vec2 &screenMin, const glm::vec2 &screenSize, glm::vec3 &outOrigin, glm::vec3 &outDir);
	}
}