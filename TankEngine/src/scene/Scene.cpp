#include <fstream>
#include <Log.h>
#include <fs/File.h>
#include <serialisation/SceneSerialisation.h>
#include <static/Time.h>
#include <components/Name.h>
#include <components/Camera.h>
#include <components/Light.h>
#include <components/Collider.h>
#include <components/PhysicsBody.h>
#include <components/CubeMap.h>
#include <components/Model.h>
#include <components/Sprite.h>
#include <components/Hidden.h>
#include <physics/Physics.h>
#include <rendering/Renderer.h>
#include <rendering/Renderer2D.h>
#include <rendering/Lighting.h>
#include <Shader.h>
#include "Scene.h"
#include "GameEntity.h"


namespace Tank
{
	Scene *Scene::s_activeScene = nullptr;


	Scene::Scene(bool isActive)
	{
		activeCamera = nullptr;

		m_root = createEntity();
		m_root->getComponent<NameComponent>().Name = "Scene";

		if (isActive) Scene::s_activeScene = this;
		//scene->activeCamera = ((Camera *)scene->childFromTree(serialised["activeCam"]));
	}


	Scene::~Scene() = default;


	std::unique_ptr<GameEntity> Scene::createEntity()
	{
		// std::make_unique cannot access the protected constructor.
		auto entity = std::unique_ptr<GameEntity>(new GameEntity(m_registry.create(), this));

		attachBaseComponents(*entity);

		return entity;
	}


	void Scene::attachBaseComponents(GameEntity &entity, const std::string &name)
	{
		entity.addComponent<NameComponent>(name);
		entity.addComponent<TransformComponent>(&entity);
	}


	entt::entity Scene::createHandle()
	{
		return m_registry.create();
	}


	void Scene::startup()
	{
		if (m_root) m_root->startup();
	}


	void Scene::shutdown()
	{
		if (m_root) m_root->shutdown();
	}


	void Scene::update()
	{
		// Ignore updates if no camera is active.
		if (!activeCamera) return;

		// Update camera view
		/// <summary>
		/// 1. Rotate center around the eye("Universe rotates around camera")
		/// (Translate center by - eye, then rotate it around origin with R)
		/// (Then translate the new center by eye)
		/// 2. Translate the eye with the displacement matrix(Camera movement)
		/// 3. Rotate the up vector around origin with R.
		/// Combining these gives the view matrix.
		/// </summary>
		{
			glm::vec3 centre = activeCamera->camera.getTransformedCentre();
			glm::vec3 eye = activeCamera->camera.getTransformedEye();
			glm::vec3 up = activeCamera->camera.getTransformedUp();
			activeCamera->camera.m_view = glm::lookAt(eye, centre, up);
		}

		// Collisions
		{
			auto view = m_registry.view<ColliderComponent>();

			for (auto e : view)
			{
				GameEntity entity = { e, this };
				const auto &collider = entity.getComponent<ColliderComponent>();

				// Check for collisions against all colliders
				for (auto o : view)
				{
					// Ignore interactions with self
					if (e == o) continue;

					GameEntity other = { o, this };
					const auto &transform = other.getComponent<TransformComponent>();

					if (collider.shape->contains(transform.translation))
					{
						TE_CORE_INFO(std::format("Collision: Offender {}, Recipient {}", entity.name(), other.name()));
					}
				}
			}
		}

		// Physics
		{
			auto view = m_registry.view<PhysicsBodyComponent>();

			for (auto e : view)
			{
				Entity entity = { e, this };

				// Ensure velocities list is correct size before starting
				float dt = Time::getFrameDelta();

				// Handle gravity with `e` as M, applied to all other physics bodies, m.
				for (auto o : view)
				{
					// Ignore interactions with self
					if (e == o) continue;

					Entity other = { o, this };
					const auto &M = entity.getComponent<PhysicsBodyComponent>();
					const auto &m = other.getComponent<PhysicsBodyComponent>();

					Physics::handleGravity(o, M, m, dt);
				}
			}
		}

		// Rendering (CubeMaps)
		{
			// Hidden entities are excluded from the view, so that they aren't drawn.
			auto view = m_registry.view<CubeMapComponent>(entt::exclude<HiddenComponent>);

			for (auto e : view)
			{
				auto &cubeMap = view.get<CubeMapComponent>(e);
				Renderer::drawCubeMap(&cubeMap, activeCamera->camera);
			}
		}

		// Rendering (Models)
		{
			// Use views here - only one group may own a component type, which would cause interference
			// with the loop below.
			// Hidden entities are excluded from the view, so that they aren't drawn.
			auto view = m_registry.view<TransformComponent, ModelComponent>(entt::exclude<HiddenComponent>);
			for (auto e : view)
			{
				auto [transform, model] = view.get<TransformComponent, ModelComponent>(e);

				// Apply lighting
				const Shader &shader = model.shader;
				shader.use();
				applyLightsToShader(shader);
				shader.unuse();

				Renderer::drawModel(transform, model, activeCamera->camera);
			}
		}

		// Rendering (Sprites)
		{
			// Use views here - only one group may own a component type, which would cause interference
			// with the loop below.
			// Hidden entities are excluded from the view, so that they aren't drawn.
			auto view = m_registry.view<TransformComponent, SpriteComponent>(entt::exclude<HiddenComponent>);
			for (auto e : view)
			{
				auto [transform, sprite] = view.get<TransformComponent, SpriteComponent>(e);

				// Apply lighting
				const Shader &shader = sprite.shader;
				shader.use();
				applyLightsToShader(shader);
				shader.unuse();

				Renderer2D::drawSprite(transform, sprite, activeCamera->camera);
			}
		}
	}


	void Scene::applyLightsToShader(const Shader &shader)
	{
		// Directional Lights
		{
			auto view = m_registry.view<DirectionalLightComponent>();
			int index = -1;
			for (auto e : view)
			{
				index++;
				if (index >= LIGHT::DIRECTIONAL_ARRAY_SIZE)
				{
					TE_CORE_ERROR(std::format("Directional light limit ({}) exceeded!", LIGHT::DIRECTIONAL_ARRAY_SIZE));
					break;
				}

				auto [directionalLight] = view.get(e);
				Lighting::applyDirectionalLightToShader(directionalLight, shader, index);
			}

			shader.setInt("num_dir_lights", index + 1);
		}

		// Point Lights
		{
			auto view = m_registry.view<PointLightComponent>();
			int index = -1;
			for (auto e : view)
			{
				index++;
				if (index >= LIGHT::POINT_ARRAY_SIZE)
				{
					TE_CORE_ERROR(std::format("Point light limit ({}) exceeded!", LIGHT::POINT_ARRAY_SIZE));
					break;
				}


				auto [pointLight] = view.get(e);
				Lighting::applyPointLightToShader(pointLight, shader, index);
			}

			shader.setInt("num_point_lights", index + 1);
		}
	}


	void Scene::onNodeDeleted(Entity *deleted) noexcept
	{
		(void)deleted;
	}

	// =======================
	//		Serialisation
	// =======================
	Scene *Scene::loadScene(const std::filesystem::path &scenePath)
	{
		std::string sceneFile;
		if (File::readLines(scenePath, sceneFile) != File::ReadResult::Success)
		{
			TE_CORE_ERROR(std::format("Failed to read scene file {}", scenePath.string()));
			return nullptr;
		}

		json serialised;
		try
		{
			serialised = json::parse(sceneFile);
		}
		catch (const std::exception &e)
		{
			TE_CORE_ERROR(std::format("Couldn't parse {} into JSON: {}", scenePath.string(), e.what()));
			return nullptr;
		}

		auto *scene = new Scene(false);
		SceneSerialisation::deserialise(serialised, *scene);
		return scene;
	}


	void Scene::saveScene(Scene *scene, const std::filesystem::path &scenePath)
	{
		if (!scene)
		{
			TE_CORE_ERROR(std::format("No scene to save to {}", scenePath.string()));
			return;
		}

		json serialised;
		SceneSerialisation::serialise(serialised, *scene);

		std::ofstream out(scenePath);
		if (!out)
		{
			TE_CORE_ERROR(std::format("Failed to open {} for writing", scenePath.string()));
			return;
		}

		// Pretty print (indent=4)
		TE_CORE_INFO(std::format("Saving scene to {}", scenePath.string()));
		out << serialised.dump(4);
	}
}
