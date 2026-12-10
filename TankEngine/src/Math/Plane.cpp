#include "Plane.h"
#include "Line.h"


namespace Tank::Plane3D
{
	std::optional<glm::vec2> closestParamOnPlane(const glm::vec3 &Op, const glm::vec3 &axisA, const glm::vec3 &axisB, const glm::vec3 &Ol, const glm::vec3 &Vl)
	{
		const glm::vec3 n = glm::cross(axisA, axisB);
		const float denom = glm::dot(Vl, n);
		if (std::abs(denom) < 1e-6f) return {}; // Ray is parallel to the plane
		
		// Minimise `t`, 
		const float t = glm::dot(Op - Ol, n) / denom;
		// Distance between the line at `t`, and the plane's origin
		const glm::vec3 shortestDistance = (Ol + t * Vl) - Op;

		// Either the axes are orthonormal, or solve the dot product
		return glm::vec2 { glm::dot(shortestDistance, axisA), glm::dot(shortestDistance, axisB) };
	}
}