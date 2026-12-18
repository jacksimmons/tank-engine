#include <doctest/doctest.h>
#include <Components/Name.h>
#include <Components/Transform.h>
#include <Components/Camera.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Serialisation/SceneSerialisation.h>


namespace
{
	using namespace Tank;


	/// @brief Creates an entity named `name` as the last child of `parent`, with a camera if `hasCamera`.
	GameEntity *add(Scene &scene, GameEntity *parent, const std::string &name, bool hasCamera)
	{
		std::unique_ptr<GameEntity> child = scene.createEntity();
		GameEntity *raw = child.get();
		raw->getComponent<NameComponent>().Name = name;
		if (hasCamera) raw->addComponent<CameraComponent>();
		parent->transform().addChild(std::move(child));
		// Adoptions are deferred until the parent's next update, so perform it now.
		parent->preupdate();
		return raw;
	}
}


TEST_SUITE("SceneSerialisation")
{
	TEST_CASE("Saves which camera is active, and makes it active again when loaded")
	{
		// The active camera is neither the first nor the last camera created, so it isn't picked by chance.
		Scene scene;
		add(scene, scene.root(), "A", true);
		GameEntity *b = add(scene, scene.root(), "B", false);
		GameEntity *c = add(scene, b, "C", true);
		add(scene, b, "D", true);
		scene.activeCamera = &c->getComponent<CameraComponent>();

		json data;
		SceneSerialisation::serialise(data, scene);
		CHECK(data["activeCamera"] == json::array({ 1, 0 }));

		Scene loaded;
		SceneSerialisation::deserialise(data, loaded);
		GameEntity *loadedC = loaded.root()->transform().childFromTree({ 1, 0 });
		REQUIRE(loadedC != nullptr);
		CHECK(loadedC->name() == "C");
		CHECK(loaded.activeCamera == &loadedC->getComponent<CameraComponent>());
	}

	TEST_CASE("A scene with no active camera loads with none, even if it has cameras")
	{
		Scene scene;
		add(scene, scene.root(), "A", true);

		json data;
		SceneSerialisation::serialise(data, scene);
		CHECK(data["activeCamera"].is_null());

		Scene loaded;
		SceneSerialisation::deserialise(data, loaded);
		CHECK(loaded.activeCamera == nullptr);
	}

	TEST_CASE("A scene saved before the active camera was recorded uses a camera in the scene")
	{
		Scene scene;
		add(scene, scene.root(), "A", true);

		json data;
		SceneSerialisation::serialise(data, scene);
		data.erase("activeCamera");

		Scene loaded;
		SceneSerialisation::deserialise(data, loaded);
		GameEntity *loadedA = loaded.root()->transform().getChild("A");
		REQUIRE(loadedA != nullptr);
		CHECK(loaded.activeCamera == &loadedA->getComponent<CameraComponent>());
	}
}
