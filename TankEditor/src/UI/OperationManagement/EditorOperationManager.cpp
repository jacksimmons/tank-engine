#include <Log.h>
#include "EditorOperationManager.h"


namespace Tank::Editor
{
	void EditorOperationManager::undoOperation()
	{
		if (!canUndo())
		{
			TE_CORE_WARN("No operations to undo.");
			return;
		}

		std::unique_ptr<EditorOperation> op = std::move(m_undoableOperations.back());
		m_undoableOperations.pop_back();
		op->undo();
		m_redoableOperations.push_back(std::move(op));
	}


	void EditorOperationManager::redoOperation()
	{
		if (!canRedo())
		{
			TE_CORE_WARN("No operations to redo.");
			return;
		}

		std::unique_ptr<EditorOperation> op = std::move(m_redoableOperations.back());
		m_redoableOperations.pop_back();
		op->redo();
		m_undoableOperations.push_back(std::move(op));
	}


	void EditorOperationManager::remapEntityIds(const EntityIdMap &newIds)
	{
		for (const auto &op : m_undoableOperations) op->remapEntityIds(newIds);
		for (const auto &op : m_redoableOperations) op->remapEntityIds(newIds);
	}
}
