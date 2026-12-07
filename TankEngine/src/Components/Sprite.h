#pragma once
#include <Components/Interfaces/MeshContainer.h>
#include <Serialisation/Serialisation.h>
#include <Shader.h>


namespace Tank
{
	struct TANK_API SpriteComponent : public IMeshContainer
	{
	private:
		Resource m_texPath;
	public:
		Shader shader;

		SpriteComponent(const Resource &texPath = Resource("textures/awesomeface.png", true));
		SpriteComponent(const SpriteComponent &sc) = default;
		~SpriteComponent() = default;

		bool setTexPath(const Resource &texPath);
		const Resource& getTexPath() { return m_texPath; }
	};
}
