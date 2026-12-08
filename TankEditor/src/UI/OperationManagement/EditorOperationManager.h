#pragma once


namespace Tank::Editor
{
	/// @brief Maps entities' unique IDs to new ones, for when a scene's entities are recreated
	/// (e.g. when a Play Mode snapshot is loaded).
	using EntityIdMap = std::unordered_map<std::uint64_t, std::uint64_t>;


	struct EditorOperation
	{
		virtual ~EditorOperation() = default;
		virtual void undo() = 0;
		virtual void redo() = 0;
		/// @brief Replaces the unique ID of each entity this operation acts on with its value in `newIds`, if it has one.
		virtual void remapEntityIds(const EntityIdMap &newIds) = 0;
	};

	class EditorOperationManager
	{
	private:
		/// @brief Perform A -> B -> C, then undo order is C -> B -> A.
		std::vector<std::unique_ptr<EditorOperation>> m_undoableOperations;
		/// @brief Perform undo C -> B -> A, then redo order is A -> B -> C.
		std::vector<std::unique_ptr<EditorOperation>> m_redoableOperations;

		/// @brief Clears redoable operations, because inserting an operation before redoing
		/// leads to unstable behaviour.
		void addOperation(std::unique_ptr<EditorOperation> op) { m_redoableOperations.clear(); m_undoableOperations.push_back(std::move(op)); }
	public:
		/// @brief Performs the operation (via ::redo), then adds it to the undoable stack.
		/// @param op 
		void handleOperation(std::unique_ptr<EditorOperation> op) { op->redo(); addOperation(std::move(op)); }

		bool canUndo() const noexcept { return !m_undoableOperations.empty(); }
		bool canRedo() const noexcept { return !m_redoableOperations.empty(); }

		/// @brief Removes every operation, e.g. when the scene they were performed on is destroyed.
		void clear() noexcept { m_undoableOperations.clear(); m_redoableOperations.clear(); }

		/// @brief Calls `op->remapEntityIds` on every operation, to update stale entity IDs.
		void remapEntityIds(const EntityIdMap &newIds);

		/// @brief Performs `undo` on the top operation on the undoable operations stack,
		/// and pops it from the stack.
		void undoOperation();
		/// @brief Performs `redo` on the top operation on the redoable operations stack,
		/// and pops it from the stack.
		void redoOperation();
	};
}