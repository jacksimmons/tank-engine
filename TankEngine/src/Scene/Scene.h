#pragma once
#include <entt/entt.hpp>
#include <Serialisation/Serialisation.h>
#include <Rendering/Lighting.h>


namespace Tank
{
	class Entity;
	class GameEntity;
	class GlobalLight;
	class Shader;
	struct CameraComponent;

	namespace Editor { class Hierarchy; }


	class TANK_API Scene
	{
		friend class Entity;
		friend class SceneSerialisation;
		// The Hierarchy may modify elements of the scene (lights, nodes).
		friend class Editor::Hierarchy;
	private:
		entt::registry m_registry;
		std::unique_ptr<GameEntity> m_root;
		// Manages SSBOs and handles uploading logic, for all lights in scene.
		Lighting m_lighting;

		void onNodeDeleted(Entity *deleted) noexcept;
	protected:
		entt::registry &registry() { return m_registry; }
		/// @brief Adds the base components required by every entity.
		void attachBaseComponents(GameEntity &entity, const std::string &name = "Entity");
	public:
		static Scene *s_activeScene;
		CameraComponent *activeCamera;
		
		static Scene *loadScene(const std::filesystem::path &scenePath);
		static void saveScene(Scene *scene, const std::filesystem::path &scenePath);
		
		Scene(bool isActive = false);
		~Scene();

		/// @brief (Hidden) Root of this scene's entity tree.
		/// Top-level entities are its children.
		GameEntity *root() const noexcept { return m_root.get(); }

		std::unique_ptr<GameEntity> createEntity();

		/// @brief Reserves a bare entity handle in this scene (no components yet).
		entt::entity createHandle();

		void startup();
		void shutdown();
		void update();
	};
}