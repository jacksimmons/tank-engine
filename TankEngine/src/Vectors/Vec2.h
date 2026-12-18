#pragma once


struct ImVec2;


namespace Tank::Vec2
{
	enum class WindingOrder
	{
		AntiClockwise,
		Clockwise
	};

	TANK_API glm::vec2 toGlm(const ImVec2 &v);
	TANK_API ImVec2 toImGui(const glm::vec2 &v);
	TANK_API glm::vec2 perp(const glm::vec2 &v);
	/// @brief Gives the z-component of (a.x, a.y, 0) X (b.x, b.y, 0)
	TANK_API float cross(const glm::vec2 &a, const glm::vec2 &b);
	TANK_API WindingOrder windingOrder(float z, bool screenSpace);
}