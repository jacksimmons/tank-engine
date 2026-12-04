#pragma once


namespace Tank
{
	struct TransformComponent;

	class TANK_API ModelMatrix
	{
	public:
		/// @brief The world model matrix, calculated by a transform's local matrix recursively pre-multiplied by each ancestor's
		/// local matrix. The local matrix is calculated with T * R * S.
		static glm::mat4 world(const TransformComponent &transform);
	};
}