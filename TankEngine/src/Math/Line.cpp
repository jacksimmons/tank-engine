#include <glm/glm.hpp>
#include "Line.h"


namespace
{
	/// @brief The smallest sin^2 of the angle between the mouse ray and an axis, for dragging along it.
	/// Below this, the axis points (almost) along the ray, and the drag would be unstable.
	const float MIN_RAY_AXIS_SIN_SQ = 1e-3f;
}


namespace Tank::Line2D
{
	float shortestDistanceBetweenPointAndSegment(const glm::vec2 &p, const glm::vec2 &a, const glm::vec2 &b)
	{
		// Get the line defined by a and b
		const glm::vec2 ab = b - a;

		// Calculate parametric t - the fraction along the line segment where the closest point to p lies
		const float lengthSq = glm::dot(ab, ab);
		const float t = lengthSq > 0.0f ? glm::clamp(glm::dot(p - a, ab) / lengthSq, 0.0f, 1.0f) : 0.0f;

		// Get length of the vector from p to the closest point on the line segment
		return glm::length(p - (a + t * ab));
	}
}


namespace Tank::Line3D
{
	std::optional<float> closestParamOnLine(const glm::vec3 &Oa, const glm::vec3 &Va, const glm::vec3 &Ob, const glm::vec3 &Vb)
	{
		// A(t) = O_a + (t_a * V_a)
		// B(t) = O_b + (t_b * V_b)
		// Find t_a, t_b such that |A(t_a) - B(t_b)| is minimised. Let it be A(r), and B(s).
		// Then the vector A(r)B(s) is perpendicular to both lines.
		// 
		// Solve for A(r)B(s) . V_a = 0 and A(r)B(s) . V_b = 0, which gives two equations in two unknowns (r and s).
		// This is a linear system, which can be solved for r and s.
		// This function only cares about r, the parameter on the first line, so we can ignore the s equation.
		// 
		// r = [ (V_a . V_b)(V_b . (O_a - O_b)) - (V_a . (O_a - O_b)) ] / (1 - (V_a . V_b)^2)
		// r = [...] / (sin^2(theta))
		
		// V_a and V_b are assumed unit length, so V_a . V_b = |V_a||V_b| cos(theta) = cos(theta), where theta is the angle between V_a and V_b.
		// Calculate sin^2(theta): If it's very small, the solution is unstable, and we return nothing.
		// This happens when the lines are nearly parallel.
		const float cosTheta = glm::dot(Va, Vb);
		const float sin2Theta = 1.0f - (cosTheta * cosTheta);
		if (sin2Theta < MIN_RAY_AXIS_SIN_SQ)
		{
			TE_CORE_WARN("Line3D::closestParamOnLine: Unstable solution. Lines nearly parallel: sin^2 = {}", sin2Theta);
			return {};
		}

		// Simplify: Ob_Oa = Oa - Ob.
		const glm::vec3 Ob_Oa = Oa - Ob;
		// r = [ (cos(theta))(V_b . Ob_Oa) - (V_a . Ob_Oa) ] / sin^2(theta). FIN
		const float r = (cosTheta * glm::dot(Vb, Ob_Oa) - glm::dot(Va, Ob_Oa)) / sin2Theta;
		if (!std::isfinite(r))
		{
			TE_CORE_WARN("Line3D::closestParamOnLine: t param is not finite, sin^2 = {}, cos = {}", sin2Theta, cosTheta);
			return {};
		}
		return r;
	}
}