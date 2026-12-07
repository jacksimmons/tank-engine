#pragma once
#include <Scripting/Script.h>
#include <KeyInput.h>
#include "Entity.h"


namespace Tank
{
	class NameComponent;
	class TransformComponent;
	class KeyInput;
	class Scene;


	/// @brief Implementation for a practical Entity in a scene.
	class TANK_API GameEntity : public Entity
	{
		friend class Scene;
	private:
		std::uint64_t m_uniqueId;
		std::unique_ptr<KeyInput> m_keyInput;
		std::vector<std::unique_ptr<Script>> m_scripts;

	protected:
		/// @brief Whether or not user scripts have started running.
		bool m_started = false;

		GameEntity(entt::entity handle, Scene *scene);
		GameEntity(EntityInfo info);
	public:
		// Non-copyable, for the same reason as Entity.
		GameEntity(const GameEntity &) = delete;
		GameEntity &operator=(const GameEntity &) = delete;
		~GameEntity();

		/// @brief An id which no other entity has while the engine runs, even after this one is
		/// destroyed (unlike addresses, which are reused).
		/// C# scripts use this as a reference, allowing us to detect when the use of a destroyed
		/// entity is attempted.
		std::uint64_t uniqueId() const noexcept { return m_uniqueId; }

		/// @brief The entity whose uniqueId() is `uniqueId`, or nullptr if it doesn't exist
		/// (e.g. it's been destroyed).
		static GameEntity *fromUniqueId(std::uint64_t uniqueId);

		const std::string &name() const;
		void setName(const std::string &name) noexcept;

		KeyInput *keyInput() const;
		TransformComponent &transform() const;

		std::vector<GameEntity *> children() const;

		virtual void startup();
		virtual void shutdown();
		virtual void preupdate();
		virtual void update();
		/// @brief Removes this entity (and its children) from the scene, then destroys it, at the start
		/// of its parent's next update. The scene root cannot be destroyed.
		virtual void destroy();

		void addScript(std::unique_ptr<Script>);
		bool removeScript(const Res &path);

		std::vector<Res> getScriptPaths() const;
	};
}