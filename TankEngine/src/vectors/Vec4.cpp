#include "Vec4.h"
#include <imgui.h>


namespace Tank::Vec4
{
	glm::vec4 toGlm(const ImVec4 &v)
	{
		return glm::vec4(v.x, v.y, v.z, v.w);
	}
	
	glm::vec4 toGlm(const ImColor &v)
	{
		return glm::vec4(v.Value.x, v.Value.y, v.Value.z, v.Value.w);
	}

	ImVec4 toImVec4(const glm::vec4 &v)
	{
		return ImVec4(v.x, v.y, v.z, v.w);
	}

	ImColor toImColor(const glm::vec4 &v)
	{
		return ImColor(v.x, v.y, v.z, v.w);
	}
}