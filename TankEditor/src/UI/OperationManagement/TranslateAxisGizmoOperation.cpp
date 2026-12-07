#include <Log.h>
#include <Components/Transform.h>
#include <Scene/GameEntity.h>
#include "TranslateAxisGizmoOperation.h"


namespace Tank::Editor
{
	void TranslateAxisGizmoOperation::setTranslation(const glm::vec3 &translation) const
	{
		GameEntity *entity = GameEntity::fromUniqueId(m_entityId);
		if (!entity)
		{
			TE_CORE_WARN("Undo/Redo > Couldn't handle undo/redo for TranslateAxisGizmo, as the Entity has been destroyed.");
			return;
		}

		entity->transform().translation = translation;
	}
}
