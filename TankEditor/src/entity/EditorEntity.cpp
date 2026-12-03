#include <memory>
#include <components/Name.h>
#include <components/Transform.h>
#include <scene/Scene.h>
#include "EditorEntity.h"


namespace Tank::Editor
{
	void EditorEntity::startup()
	{
		setVisible(false);
		for (auto *entity : children())
		{
			entity->setVisible(false);
		}
		GameEntity::startup();
	}


	void EditorEntity::shutdown()
	{
		setVisible(true);
		for (auto *entity : children())
		{
			entity->setVisible(true);
		}
		GameEntity::shutdown();
	}


	void EditorEntity::update()
	{
		GameEntity::update();

		drawUI();
	}
}
