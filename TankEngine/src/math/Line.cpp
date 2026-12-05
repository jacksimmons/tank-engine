#include <glm/glm.hpp>
#include "Line.h"


namespace Tank::Line2D
{
	float distanceBetweenPointAndSegment(const glm::vec2 &p, const glm::vec2 &a, const glm::vec2 &b)
	{
		// Get the line defined by a and b
		const glm::vec2 ab = b - a;

		// Calculate t - the fraction along the line segment where the closest point to p lies
		const float lengthSq = glm::dot(ab, ab);
		const float t = lengthSq > 0.0f ? glm::clamp(glm::dot(p - a, ab) / lengthSq, 0.0f, 1.0f) : 0.0f;

		// Get length of the vector from p to the closest point on the line segment
		return glm::length(p - (a + t * ab));
	}
}