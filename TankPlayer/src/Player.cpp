#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Player.h"
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <FS/Dir.h>
#include <charconv>


namespace Tank
{
	Player::Player(std::optional<unsigned> frameLimit) : Application(false), m_frameLimit(frameLimit)
	{
		m_scene = std::unique_ptr<Scene>(Scene::loadScene("assets/scene.json"));
		if (!m_scene)
		{
			TE_CORE_FATAL("Couldn't load 'assets/scene.json'.");
			// There's nothing to play, so quit (with a failure exit code) rather than show an empty window.
			close(1);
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

		if (m_frameLimit && ++m_framesRun >= *m_frameLimit) close(0);
	}


	/// @brief Command-line options:
	/// --frames=N	Quits after running N frames (N > 0), with exit code 0. Used by the automated tests.
	/// Exit codes: 0 on success, 1 if the scene couldn't be loaded, 2 if the command line was invalid.
	std::unique_ptr<Application> createApplication(const std::vector<std::string> &args)
	{
		std::optional<unsigned> frameLimit;
		bool validArgs = true;
		for (const std::string &arg : args)
		{
			constexpr std::string_view framesOption = "--frames=";
			if (arg.starts_with(framesOption))
			{
				const std::string_view value = std::string_view(arg).substr(framesOption.size());
				unsigned frames = 0;
				const auto [end, ec] = std::from_chars(value.data(), value.data() + value.size(), frames);
				if (ec == std::errc() && end == value.data() + value.size() && frames > 0)
				{
					frameLimit = frames;
					continue;
				}
			}

			TE_CORE_ERROR(std::format("Player > Invalid argument '{}'. Expected --frames=N, where N > 0.", arg));
			validArgs = false;
		}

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

		auto player = std::make_unique<Player>(frameLimit);
		if (!validArgs) player->close(2);
		return player;
	}
}
