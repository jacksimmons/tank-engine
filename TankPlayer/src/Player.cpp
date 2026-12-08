#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Player.h"
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Components/Components.h>


namespace Tank
{
	Player::Player() : Application(false)
	{
		TE_INFO("Loading scene (hope it's in this directory)");

		m_scene = std::unique_ptr<Scene>(Scene::loadScene("assets/scene.json"));
		if (!m_scene)
		{
			TE_CORE_FATAL("Couldn't load 'assets/scene.json'.");
			return;
		}
		Scene::s_activeScene = m_scene.get();

		// Lights can only be added after the scene loads
		auto light = m_scene->createEntity();
		light->setName("DirLight");
		auto &dirLight = light->addComponent<DirectionalLightComponent>();
		dirLight.direction = { 0.0f, -1.0f, 0.0f };
		dirLight.intensity = {
			{ 0.02f, 0.02f, 0.02f }, // ambient
			{ 0.2f, 0.2f, 0.2f },    // diffuse
			{ 0.1f, 0.1f, 0.1f },    // specular
		};
		m_scene->root()->transform().addChild(std::move(light));
		m_scene->root()->preupdate();
	}


	Player::~Player()
	{
		if (m_scene) m_scene->shutdown();
	}


	void Player::step()
	{
		if (!m_scene) return;

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		glStencilMask(0x00); // Don't write to stencil by default

		m_scene->startup();
		m_scene->root()->update();
		m_scene->update();
	}


	std::unique_ptr<Application> createApplication(const std::vector<std::string> &)
	{
		return std::make_unique<Player>();
	}
}
