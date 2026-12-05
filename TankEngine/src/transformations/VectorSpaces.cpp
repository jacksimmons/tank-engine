#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <components/Transform.h>
#include "VectorSpaces.h"


namespace Tank::VectorSpaces
{
	glm::mat4 modelToWorld(const TransformComponent &transform)
	{
		// If this transform has a parent, pre-multiply by VectorSpaces::modelToWorld(parent).
		auto parent = transform.getParent();
		if (parent != nullptr)
		{
			return VectorSpaces::modelToWorld(parent->getComponent<TransformComponent>()) * (glm::mat4)transform;
		}

		// Otherwise, this transform is a root, return operator().
		return (glm::mat4)transform;
	}

	glm::mat4 worldToModel(const TransformComponent &transform)
	{
		return glm::inverse(modelToWorld(transform));
	}

	void setTranslationInWorldSpace(TransformComponent &transform, const glm::vec3 &worldPos)
	{
		// Transformation from world to parent model space, or identity if this transform has no parent.
		glm::mat4 worldToModel = glm::mat4(1.0f);
		if (GameEntity *parent = transform.getParent())
		{
			worldToModel = VectorSpaces::worldToModel(parent->transform());
		}

		// Transform the world position into the transform's parent model space, which gives us the
		// offset from the parent, i.e. translation of this transform.
		const glm::vec3 translation = glm::vec3(worldToModel * glm::vec4(worldPos, 1.0f));

		// A parent with zero scale may cause infinite translation. Skip if so.
		if (std::isfinite(translation.x) && std::isfinite(translation.y) && std::isfinite(translation.z))
		{
			transform.translation = translation;
		}
	}

	glm::vec2 clipToScreen(const glm::vec4 &clip, const glm::vec2 &screenMin, const glm::vec2 &screenSize)
	{
		// Normalised device coordinates [(-1, -1) at bottom-left, (1, 1) at top-right].
		const glm::vec2 ndc = glm::vec2(clip) / clip.w;

		// Use NDC to find the position within the screen, from (0, 0) at the top-left to (1, 1) at the bottom-right.
		return {
			screenMin.x + (ndc.x * 0.5f + 0.5f) * screenSize.x,
			screenMin.y + (0.5f - ndc.y * 0.5f) * screenSize.y
		};
	}
}