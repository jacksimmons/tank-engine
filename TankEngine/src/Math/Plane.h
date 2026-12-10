#pragma once


namespace Tank
{
	namespace Plane3D
	{
		/// @brief `closestParamOnLine`, but for a plane.
		/// @param Op Origin of the plane.
		/// @param axisA One of the two perpendicular plane axes.
		/// @param axisB The other plane axis.
		/// @param Ol Origin of the line.
		/// @param Vl Vector of the line.
		/// @return 
		TANK_API std::optional<glm::vec2> closestParamOnPlane(const glm::vec3 &Op, const glm::vec3 &axisA, const glm::vec3 &axisB, const glm::vec3 &Ol, const glm::vec3 &Vl);
	}
}