#pragma once
#include <serialisation/Serialisation.h>


namespace Tank
{
	class Shader;
	struct ShaderSource;
	struct ShaderSources;
	class GlobalLight;
	class Scene;


	enum class LightType
	{
		Any,
		Point,
		Directional
	};


	struct LightIntensity
	{
		glm::vec3 ambient;
		glm::vec3 diffuse;
		glm::vec3 specular;
	};


	struct DirectionalLightComponent
	{
	public:
		LightIntensity intensity =
		{
			{ 0.02f, 0.02f, 0.02f },
			{ 0.1f, 0.1f, 0.1f },
			{ 0.2f, 0.2f, 0.2f }
		};
		glm::vec3 direction = { 0.0f, -1.0f, 0.0f };

		DirectionalLightComponent() = default;
		~DirectionalLightComponent() = default;
	};


	struct PointLightComponent
	{
	public:
		LightIntensity intensity =
		{
			{ 0.1f, 0.1f, 0.1f },
			{ 0.1f, 0.1f, 0.1f },
			{ 0.1f, 0.1f, 0.1f }
		};

		PointLightComponent() = default;
		~PointLightComponent() = default;
	};


	template <>
	json Serialisation::serialise<LightIntensity>(LightIntensity *);
	template <>
	LightIntensity Serialisation::deserialise(const json &);
}
