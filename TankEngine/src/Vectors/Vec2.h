#pragma once


struct ImVec2;


namespace Tank::Vec2
{
	TANK_API glm::vec2 toGlm(const ImVec2 &v);
	TANK_API ImVec2 toImGui(const glm::vec2 &v);
	TANK_API glm::vec2 perp(const glm::vec2 &v);
}