#pragma once
#include <entt/entt.hpp>


namespace Tank
{
	/// @brief Sends a scene's lights to the GPU, in shader storage buffers (SSBOs) which every shader can read.
	/// Storage buffers can be any size; no fixed limit on the number of lights.
	///
	/// Each buffer holds a light count, followed by an array of lights (std430 layout).
	/// Shaders can read them using:
	/// layout(std430, binding = 0) readonly buffer DirLightBuffer { ... };
	/// layout(std430, binding = 1) readonly buffer PointLightBuffer { ... };
	class Lighting
	{
	public:
		/// @brief SSBO binding point for DirLights, accessed by `layout(binding = 0)`.
		static constexpr unsigned DIRECTIONAL_BINDING = 0;
		/// @brief SSBO binding point for PointLights, accessed by `layout(binding = 1)`.
		static constexpr unsigned POINT_BINDING = 1;

		Lighting() = default;
		~Lighting();
		// Non-copyable: a copy would share (and double-delete) the SSBOs.
		Lighting(const Lighting &) = delete;
		Lighting &operator=(const Lighting &) = delete;

		/// @brief Uploads every light component to the SSBOs, and binds them.
		/// To be called once per frame, before all drawing.
		void upload(entt::registry &registry);
	private:
		// SSBOs, created on the first upload, so a Scene can exist without a GL context.
		unsigned m_dirLightBuffer = 0;
		unsigned m_pointLightBuffer = 0;
	};
}
