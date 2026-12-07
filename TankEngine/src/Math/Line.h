#pragma once


namespace Tank
{
	namespace Line2D
	{
		/// @brief https://en.wikipedia.org/wiki/Distance_from_a_point_to_a_line
		/// Uses the standard formula for the distance between a point and a line segment,
		/// which is the same as the distance to the infinite line if the closest point is on the segment.
		TANK_API float shortestDistanceBetweenPointAndSegment(const glm::vec2 &p, const glm::vec2 &a, const glm::vec2 &b);
	}

	namespace Line3D
	{
		/// @brief
		/// Calculates `t` in the parametric equation (`Oa` + t * `Va`), of the point on it closest to the other line (`Ob` + s * `Vb`).
		/// Both Va and Vb must be unit length.
		/// Useful for Ray calculations, e.g. for dragging a translation gizmo.
		/// @return Nothing if the ray is (almost) parallel to the line, so there is no stable closest point.
		TANK_API std::optional<float> closestParamOnLine(const glm::vec3 &Oa, const glm::vec3 &Va, const glm::vec3 &Ob, const glm::vec3 &Vb);
	}
}