#pragma once


namespace Tank
{
	namespace Line2D
	{
		/// @brief https://en.wikipedia.org/wiki/Distance_from_a_point_to_a_line
		/// Uses the standard formula for the distance between a point and a line segment,
		/// which is the same as the distance to the infinite line if the closest point is on the segment.
		TANK_API float distanceBetweenPointAndSegment(const glm::vec2 &p, const glm::vec2 &a, const glm::vec2 &b);
	}
}