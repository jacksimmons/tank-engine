#include <cstring>
#include <glad/glad.h>
#include <Components/Light.h>
#include <Components/Transform.h>
#include <Transformations/MatrixTransformations.h>
#include "Lighting.h"


namespace
{
	using namespace Tank;

	// See: DirLight in shaders
	struct GPUDirLight
	{
		glm::vec3 Ia; float pad0;
		glm::vec3 Id; float pad1;
		glm::vec3 Is; float pad2;
		glm::vec3 dir; float pad3;
	};
	static_assert(sizeof(GPUDirLight) == 16 * 4);

	// See: PointLight in shaders
	struct GPUPointLight
	{
		glm::vec3 Ia; float pad0;
		glm::vec3 Id; float pad1;
		glm::vec3 Is; float pad2;
		glm::vec3 pos; float pad3;
		float constant;
		float linear;
		float quadratic;
		float pad4;
	};
	static_assert(sizeof(GPUPointLight) == (16 * 4) + (4 * 4));

	// Heading for a light buffer (SSBO).
	// Followed by a light array (GPUDirLight[] or GPUPointLight[]).
	// In std430 the array starts at the next 16-byte boundary (the alignment of the light structs),
	// so need to pad 16 bytes.
	struct GPULightBufferHeader
	{
		unsigned count;
		unsigned pad[3];
	};
	static_assert(sizeof(GPULightBufferHeader) == 16);


	template <typename GPULight>
	void setIntensity(GPULight &gpuLight, const LightIntensity &I)
	{
		gpuLight.Ia = I.ambient;
		gpuLight.Id = I.diffuse;
		gpuLight.Is = I.specular;
	}


	/// @brief Fills `buffer` (creating it if needed) with a header, followed by `lights`.
	/// Then binds it to layout (binding = `binding`).
	template <typename GPULight>
	void uploadLightBuffer(unsigned &buffer, unsigned binding, const std::vector<GPULight> &lights)
	{
		if (buffer == 0) glGenBuffers(1, &buffer);

		const GPULightBufferHeader header{ static_cast<unsigned>(lights.size()) };
		const size_t lightsSize = lights.size() * sizeof(GPULight);

		std::vector<std::byte> contents(sizeof(header) + lightsSize);
		std::memcpy(contents.data(), &header, sizeof(header));
		if (lightsSize > 0) std::memcpy(contents.data() + sizeof(header), lights.data(), lightsSize);

		// Reallocate on every upload, as the number of lights can change between frames.
		// As such use GL_DYNAMIC_DRAW to tell GL this SSBO is both modified and drawn frequently.
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
		glBufferData(GL_SHADER_STORAGE_BUFFER, contents.size(), contents.data(), GL_DYNAMIC_DRAW);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

		// Bind the buffer to layout(binding = `binding`).
		glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, buffer);
	}
}


namespace Tank
{
	Lighting::~Lighting()
	{
		// Only delete the buffers if they were created.
		// This is necessary in case the Lighting has never uploaded - the SSBOs only exist
		// after the first uploadLightBuffer call.
		if (m_dirLightBuffer != 0) glDeleteBuffers(1, &m_dirLightBuffer);
		if (m_pointLightBuffer != 0) glDeleteBuffers(1, &m_pointLightBuffer);
	}


	void Lighting::upload(entt::registry &registry)
	{
		// Directional Lights
		{
			std::vector<GPUDirLight> dirLights;
			for (auto [entity, light] : registry.view<DirectionalLightComponent>().each())
			{
				GPUDirLight &gpuLight = dirLights.emplace_back();
				setIntensity(gpuLight, light.intensity);
				gpuLight.dir = light.direction;
			}

			uploadLightBuffer(m_dirLightBuffer, DIRECTIONAL_BINDING, dirLights);
		}

		// Point Lights
		{
			std::vector<GPUPointLight> pointLights;
			for (auto [entity, light, transform] : registry.view<PointLightComponent, TransformComponent>().each())
			{
				GPUPointLight &gpuLight = pointLights.emplace_back();
				setIntensity(gpuLight, light.intensity);
				// World-space position of the light's entity.
				gpuLight.pos = glm::vec3(Matrix::modelToWorld(transform)[3]);
				// @todo No attenuation for now.
				gpuLight.constant = 1.0f;
				gpuLight.linear = 0.0f;
				gpuLight.quadratic = 0.0f;
			}

			uploadLightBuffer(m_pointLightBuffer, POINT_BINDING, pointLights);
		}
	}
}
