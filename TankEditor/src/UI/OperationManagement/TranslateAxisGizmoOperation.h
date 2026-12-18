#pragma once
#include "EditorOperationManager.h"


namespace Tank::Editor
{
	/// @brief A finished drag of a TranslateAxisGizmo arrow, which moved an entity from one translation to another.
	class TranslateAxisGizmoOperation final : public EditorOperation
	{
	private:
		/// @brief Unique ID of the moved entity
		std::uint64_t m_entityId;
		/// @brief Translation (relative to the parent) before the drag.
		glm::vec3 m_before;
		/// @brief Translation (relative to the parent) after the drag.
		glm::vec3 m_after;

		/// @brief Sets the entity's translation, if the entity still exists.
		void setTranslation(const glm::vec3 &translation) const;
	public:
		TranslateAxisGizmoOperation(std::uint64_t entityId, const glm::vec3 &before, const glm::vec3 &after)
			: m_entityId(entityId), m_before(before), m_after(after) {}

		void undo() override { setTranslation(m_before); }
		void redo() override { setTranslation(m_after); }

		/// @brief Updates our entity ID with its value in `newIds`.
		/// Use this to update a stale entity ID.
		void remapEntityIds(const EntityIdMap &newIds) override
		{
			auto it = newIds.find(m_entityId);
			if (it != newIds.end())
			{
				m_entityId = it->second;
			}
		}
	};
}
