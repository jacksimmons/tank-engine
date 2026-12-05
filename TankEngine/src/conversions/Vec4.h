#pragma once
#include <imgui.h>


namespace Tank
{
	/// @brief A 4D vector which converts implicitly to and from different 4D vector types.
	struct Vec4
	{
		float x, y, z, w;

		/// @brief Create conversion type vec4 from glm.
		Vec4(const glm::vec4 &v) : x(v.x), y(v.y), z(v.z), w(v.w) {}
		/// @brief Build glm vec4.
		operator glm::vec4() const { return glm::vec4(x, y, z, w); }

		/// @brief Create conversion type vec4 from ImGui.
		Vec4(const ImVec4 &v) : x(v.x), y(v.y), z(v.z), w(v.w) {}
		/// @brief Build glm vec4.
		operator ImVec4() const { return ImVec4(x, y, z, w); }

		/// @brief Create conversion type vec4 from ImGui.
		Vec4(const ImColor &v) : Vec4(v.Value) {}
		/// @brief Build glm vec4.
		operator ImColor() const { return ImVec4(x, y, z, w); }
	};
}