#pragma once


namespace Tank
{
	struct TransformComponent;

	namespace VectorSpaces
	{
		/// @brief The world model matrix, calculated by a transform's local matrix recursively pre-multiplied by each ancestor's
		/// local matrix. The local matrix is calculated with T * R * S.
		TANK_API glm::mat4 modelToWorld(const TransformComponent &transform);
		/// @brief Inverse of modelToWorld.
		TANK_API glm::mat4 worldToModel(const TransformComponent &transform);
		/// @brief Moves `transform` so its translation is `worldPos`, in world space.
		TANK_API void setTranslationInWorldSpace(TransformComponent &transform, const glm::vec3 &worldPos);

		/// @brief Converts a clip-space position (e.g. PV * worldPos) to the screen position it is drawn at.
		/// Only valid for positions in front of the camera (clip.w > 0).
		/// @param clip The clip-space position.
		/// @param screenMin Screen position of the top-left corner of the area the scene is drawn in.
		/// @param screenSize Size of the area the scene is drawn in, on screen.
		/// @return The screen position, with y increasing downwards.
		TANK_API glm::vec2 clipToScreen(const glm::vec4 &clip, const glm::vec2 &screenMin, const glm::vec2 &screenSize);
	};
}