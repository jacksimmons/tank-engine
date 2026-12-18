#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Player.h"
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <FS/Dir.h>


namespace Tank
{
	Player::Player() : Application(false)
	{
		m_scene = std::unique_ptr<Scene>(Scene::loadScene("assets/scene.json"));
		if (!m_scene)
		{
			TE_CORE_FATAL("Couldn't load 'assets/scene.json'.");
			return;
		}
		Scene::s_activeScene = m_scene.get();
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
		// An exported game's assets sit beside the player, and asset paths are relative to the
		// working directory. So work from the player's folder, wherever it was launched from
		// (e.g. a file manager or desktop shortcut).
		const fs::path playerDir = Dir::getModuleDir(Dir::Module::Client);
		if (playerDir.empty())
		{
			TE_CORE_ERROR("Player > Couldn't find the player's folder, so using the working directory.");
		}
		else
		{
			std::error_code ec;
			fs::current_path(playerDir, ec);
			if (ec)
			{
				TE_CORE_ERROR(std::format("Player > Couldn't change the working directory to {}: {}",
					playerDir.string(), ec.message()));
			}
		}

		return std::make_unique<Player>();
	}
}
