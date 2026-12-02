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
	public:
		Player();
		~Player();
	protected:
		virtual void step() override;
	};
}
