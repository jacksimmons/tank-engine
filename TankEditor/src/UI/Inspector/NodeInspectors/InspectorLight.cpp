#include <imgui.h>
#include <Colours.h>
#include <UI/Inspector/Schema/SchemaGlm.h>
#include <Components/Light.h>
#include "NodeInspector.h"


namespace Tank::Editor
{
	template <>
	void NodeInspector_<PointLightComponent>::draw()
	{
		Schema::draw(m_node->intensity.ambient, "Ambient Intensity (RGB)", [this](const glm::vec3 &val)
		{
			m_node->intensity.ambient = val;
		});
		Schema::draw(m_node->intensity.diffuse, "Diffuse Intensity (RGB)", [this](const glm::vec3 &val)
		{
			m_node->intensity.diffuse = val;
		});
	}

	template <>
	void NodeInspector_<DirectionalLightComponent>::draw()
	{
		Schema::draw(m_node->intensity.ambient, "Ambient Intensity (RGB)", [this](const glm::vec3 &val)
		{
			m_node->intensity.ambient = val;
		});
		Schema::draw(m_node->intensity.diffuse, "Diffuse Intensity (RGB)", [this](const glm::vec3 &val)
		{
			m_node->intensity.diffuse = val;
		});
		Schema::draw(m_node->intensity.specular, "Specular Intensity (RGB)", [this](const glm::vec3 &val)
		{
			m_node->intensity.specular = val;
		});
		Schema::draw(m_node->direction, "Direction", [this](const glm::vec3 &dir)
		{
			m_node->direction = dir;
		});
	}
}
