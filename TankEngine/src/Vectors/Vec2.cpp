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
}