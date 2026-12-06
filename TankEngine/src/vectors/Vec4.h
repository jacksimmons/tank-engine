#pragma once


struct ImVec4;
struct ImColor;


namespace Tank::Vec4
{
	TANK_API glm::vec4 toGlm(const ImVec4 &v);
	TANK_API glm::vec4 toGlm(const ImColor &v);
	TANK_API ImVec4 toImVec4(const glm::vec4 &v);
	TANK_API ImColor toImColor(const glm::vec4 &v);
}