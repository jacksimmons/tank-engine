#include "Vec2.h"
#include <imgui.h>


namespace Tank::Vec2
{
	glm::vec2 toGlm(const ImVec2 &v)
	{
		return glm::vec2(v.x, v.y);
	}

	ImVec2 toImGui(const glm::vec2 &v)
	{
		return ImVec2(v.x, v.y);
	}

	glm::vec2 perp(const glm::vec2 &v)
	{
		return glm::vec2(-v.y, v.x);
	}

	float cross(const glm::vec2 &a, const glm::vec2 &b)
	{
		return a.x * b.y - a.y * b.x;
	}

	WindingOrder windingOrder(float z, bool screenSpace)
	{
		bool condition = screenSpace ? (z < 0) : (z > 0);
		return condition ? WindingOrder::AntiClockwise : WindingOrder::Clockwise;
	}
}