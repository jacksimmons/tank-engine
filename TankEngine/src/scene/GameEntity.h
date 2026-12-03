#pragma once
#include <scripting/Script.h>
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
		std::unique_ptr<KeyInput> m_keyInput;
		std::vector<std::unique_ptr<Script>> m_scripts;

	protected:
		/// @brief Whether or not user scripts have started running.
		bool m_started = false;

		GameEntity(entt::entity handle, Scene *scene) : Entity(handle, scene) {}
		GameEntity(EntityInfo info) : Entity(info) {}
	public:
		// Non-copyable, for the same reason as Entity.
		GameEntity(const GameEntity &) = delete;
		GameEntity &operator=(const GameEntity &) = delete;
		~GameEntity() = default;

		const std::string &name() const;
		void setName(const std::string &name) noexcept;

		KeyInput *keyInput() const;
		TransformComponent &transform() const;

		std::vector<GameEntity *> children() const;

		virtual void startup();
		virtual void shutdown();
		virtual void preupdate();
		virtual void update();
		virtual void destroy();

		void addScript(std::unique_ptr<Script>);
		bool removeScript(const Res &path);

		std::vector<Res> getScriptPaths() const;
	};
}