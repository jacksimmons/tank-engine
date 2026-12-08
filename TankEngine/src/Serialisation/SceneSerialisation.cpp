#include <Log.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Components/Components.h>
#include "SceneSerialisation.h"
#include "EntitySerialisation.h"


namespace Tank
{
	namespace
	{
		/// @brief The entity whose camera is `scene`'s active camera, or nullptr if no camera is active.
		GameEntity *findActiveCameraEntity(Scene &scene)
		{
			if (!scene.activeCamera) return nullptr;

			GameEntity *found = nullptr;
			scene.root()->transform().forEachDescendant(
				[&scene, &found](GameEntity *entity)
				{
					if (entity->hasComponent<CameraComponent>() && &entity->getComponent<CameraComponent>() == scene.activeCamera)
					{
						found = entity;
					}
				},
				[&found]() { return found != nullptr; }
			);
			return found;
		}
	}


	void SceneSerialisation::serialise(json &outData, Scene &scene)
	{
		outData["isActiveScene"] = Scene::s_activeScene == &scene;

		// The active camera is saved as the tree traversal from the root to its entity,
		// or null if no camera is active.
		if (GameEntity *activeCamera = findActiveCameraEntity(scene))
		{
			outData["activeCamera"] = scene.root()->transform().treeFromChild(activeCamera);
		}
		else
		{
			outData["activeCamera"] = nullptr;
		}

		// Write top-level entities, then each entity recursively serialises its children.
		json entities = json::array();
		for (GameEntity *child : scene.root()->children())
		{
			json entityData;
			EntitySerialisation::serialise(entityData, scene, *child);
			entities.push_back(entityData);
		}

		outData["entities"] = entities;
	}


	void SceneSerialisation::deserialise(const json &data, Scene &outScene)
	{
		if (!data.contains("entities") || !data["entities"].is_array())
		{
			TE_CORE_ERROR("Deserialise: Scene has no 'entities' array");
			return;
		}

		GameEntity *root = outScene.root();

		for (const json &entityData : data["entities"])
		{
			auto entity = outScene.createEntity();
			EntitySerialisation::deserialise(entityData, outScene, *entity);
			root->transform().addChild(std::move(entity));
		}

		// Adopt the top-level entities now, so they're in the Hierarchy straight after loading.
		root->preupdate();

		// Load the active camera, if there is one in the scene.
		if (data.contains("activeCamera"))
		{
			const json &path = data["activeCamera"];
			// No camera was active.
			if (path.is_null()) return;

			GameEntity *entity = path.is_array() ? root->transform().childFromTree(path.get<std::vector<int>>()) : nullptr;
			if (entity && entity->hasComponent<CameraComponent>())
			{
				outScene.activeCamera = &entity->getComponent<CameraComponent>();
				return;
			}

			TE_CORE_ERROR("Deserialise: The scene's 'activeCamera' isn't a valid path to a camera.");
		}

		// Scenes saved before the active camera was recorded don't have it, so use the first camera in the scene.
		auto cameras = outScene.m_registry.view<CameraComponent>();
		for (auto handle : cameras)
		{
			TE_CORE_WARN("Deserialise: No active camera, but one was found in the scene. Setting it as the active camera now.");
			outScene.activeCamera = &cameras.get<CameraComponent>(handle);
			break;
		}
	}
}
