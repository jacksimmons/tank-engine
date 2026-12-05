#pragma once
#include <imgui.h>


namespace Tank
{
	/// @brief A 2D vector which converts implicitly to and from different 2D vector types.
	struct Vec2
	{
		float x, y;

		/// @brief Create conversion type vec2 from glm.
		Vec2(const glm::vec2 &v) : x(v.x), y(v.y) {}
		/// @brief Build glm vec2.
		operator glm::vec2() const { return glm::vec2(x, y); }
		
		/// @brief Create conversion type vec2 from ImGui.
		Vec2(const ImVec2 &v) : x(v.x), y(v.y) {}
		/// @brief Build glm vec2.
		operator ImVec2() const { return ImVec2(x, y); }
	};
}