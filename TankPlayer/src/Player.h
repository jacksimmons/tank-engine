#pragma once
#include "Engine.h"


class ImGuiIO;
namespace Tank
{
	class Scene;
	class KeyInput;

	class Player : public Application
	{
	private:
		std::unique_ptr<Scene> m_scene;
		/// @brief If set, the player quits after running this many frames (see `--frames`).
		std::optional<unsigned> m_frameLimit;
		unsigned m_framesRun = 0;
	public:
		Player(std::optional<unsigned> frameLimit = std::nullopt);
		~Player();
	protected:
		virtual void step() override;
	};
}
