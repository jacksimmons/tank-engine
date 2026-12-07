#include <memory>
#include <Components/Name.h>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include "EditorEntity.h"


namespace Tank::Editor
{
	void EditorEntity::start()
	{
		setVisible(false);
		for (auto *entity : children())
		{
			entity->setVisible(false);
		}
		GameEntity::start();
	}


	void EditorEntity::stop()
	{
		setVisible(true);
		for (auto *entity : children())
		{
			entity->setVisible(true);
		}
		GameEntity::stop();
	}


	void EditorEntity::update()
	{
		GameEntity::update();

		drawUI();
	}
}
