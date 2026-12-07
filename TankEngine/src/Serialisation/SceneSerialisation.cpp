#include <Log.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Components/Components.h>
#include "SceneSerialisation.h"
#include "EntitySerialisation.h"


namespace Tank
{
	void SceneSerialisation::serialise(json &outData, Scene &scene)
	{
		outData["isActiveScene"] = Scene::s_activeScene == &scene;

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

		// @todo
		// The active camera isn't saved, so the first camera in the scene is used.
		auto cameras = outScene.m_registry.view<CameraComponent>();
		for (auto handle : cameras)
		{
			outScene.activeCamera = &cameras.get<CameraComponent>(handle);
			break;
		}
	}
}
