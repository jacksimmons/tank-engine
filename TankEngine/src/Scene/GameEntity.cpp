#include <unordered_map>
#include <GLFW/glfw3.h>
#include <KeyInput.h>
#include <Components/Name.h>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include <Scripting/Script.h>
#include <Events/EventManager.h>
#include <Events/EventID.h>
#include <Utils/Vector.h>
#include "GameEntity.h"
#include "Entity.h"


namespace Tank
{
	namespace
	{
		std::uint64_t s_nextUniqueId = 1;

		/// @brief Every entity that exists, mapped to its uniqueId().
		std::unordered_map<std::uint64_t, GameEntity *> &entitiesByUniqueId()
		{
			// Persistent static map, so that entities destroyed while the process exits can still self-remove.
			static auto *entities = new std::unordered_map<std::uint64_t, GameEntity *>();
			return *entities;
		}
	}


	GameEntity::GameEntity(entt::entity handle, Scene *scene) : Entity(handle, scene), m_uniqueId(s_nextUniqueId++)
	{
		entitiesByUniqueId().emplace(m_uniqueId, this);
	}


	GameEntity::GameEntity(EntityInfo info) : Entity(info), m_uniqueId(s_nextUniqueId++)
	{
		entitiesByUniqueId().emplace(m_uniqueId, this);
	}


	GameEntity::~GameEntity()
	{
		// Call script destructors first, before erasing the entity itself.
		m_scripts.clear();
		entitiesByUniqueId().erase(m_uniqueId);
	}


	GameEntity *GameEntity::fromUniqueId(std::uint64_t uniqueId)
	{
		auto &entities = entitiesByUniqueId();
		auto it = entities.find(uniqueId);
		return it != entities.end() ? it->second : nullptr;
	}


	const std::string &GameEntity::name() const { return getComponent<NameComponent>().Name; }

	void GameEntity::setName(const std::string &name) noexcept
	{
		auto &nc = getComponent<NameComponent>();
		nc.Name = name;

		// Get a vector of all sibling names
		std::vector<std::string> siblingNames;
		auto &transform = this->transform();
		for (const auto *sibling : transform.getSiblings())
		{
			if (sibling == this) continue;
			siblingNames.push_back(sibling->name());
		}

		std::vector<GameEntity *> siblings = transform.getSiblings();
		std::function<GameEntity *()> findSiblingWithSameName = [this, &siblings]()
		{
			auto it = std::find_if(siblings.begin(), siblings.end(),
				[this](const GameEntity *sibling)
			{
				return this != sibling && sibling->name() == this->name();
			});

			if (it != siblings.end()) return *it;
			return (GameEntity *)nullptr;
		};

		// If a sibling already uses this name, add a (1) [or (2) or (3) ... if necessary]
		if (findSiblingWithSameName() != nullptr)
		{
			int dupeIndex;
			std::string baseName = this->name();
			std::string dupeName;

			// Try each of NAME (1), NAME (2), ... NAME (NUM_SIBLINGS - 1)
			for (dupeIndex = 0; dupeIndex < this->transform().getSiblingCount(); dupeIndex++)
			{
				dupeName = std::format("{} ({})", baseName, dupeIndex);
				nc.Name = dupeName;
				if (findSiblingWithSameName() == nullptr) break;
			}

			// If even NAME (NUM_SIBLINGS - 1) didn't work, we have a problem
			if (dupeIndex == this->transform().getSiblingCount())
			{
				TE_CORE_FATAL(std::format("[Infinite loop error] Tried to assign a node a duplicate identifier. Tried (0), ..., ({})", dupeIndex - 1));
			}

			nc.Name = dupeName;
		}
	}


	KeyInput *GameEntity::keyInput() const { return m_keyInput.get(); }


	TransformComponent &GameEntity::transform() const { return getComponent<TransformComponent>(); }

	
	std::vector<GameEntity *> GameEntity::children() const
	{
		return Vector::UniquePtrs::toRawPtr(transform().m_children);
	}


	void GameEntity::setEnabled(bool enabled)
	{
		Entity::setEnabled(enabled);
		if (!enabled || m_started) return;

		// When `enabled` is set to true, check if we are in Play Mode (parent->m_started).
		// If so, and this entity is not awaiting destruction, then run `Start` on this entity.
		GameEntity *parent = transform().getParent();
		if (parent && parent->m_started && !isAwaitingDestroy()) start();
	}


	void GameEntity::start()
	{
		if (!isEnabled()) return;
		if (m_started) return;
		m_started = true;

		for (const auto &script : m_scripts)
		{
			// A script can stop the rest from running (e.g. by destroying its entity).
			// If this has happened (m_started is false), the rest mustn't then run.
			if (!m_started) break;
			script->start();
		}

		for (auto const &child : transform().m_children)
		{
			// A script can stop children from being `start`-able, e.g. by destroying its
			// entity; the parent of m_children.
			if (!m_started) break;
			child->start();
		}
	}


	void GameEntity::stop()
	{
		if (!m_started) return;
		m_started = false;

		for (const auto &script : m_scripts)
		{
			script->destroy();
		}

		for (auto const &child : transform().m_children)
		{
			child->stop();
		}
	}


	void GameEntity::addScript(std::unique_ptr<Script> script)
	{
		if (!m_keyInput)
		{
			// Create Editor KeyInput
			// (These must match TankCSharpBindings/Source/KeyInput.cs)
			std::vector<int> registeredKeys = {
				// Function keys
				GLFW_KEY_F1, GLFW_KEY_F2, GLFW_KEY_F3, GLFW_KEY_F4, GLFW_KEY_F5, GLFW_KEY_F6,
				// Cam Movement keys
				GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_Q, GLFW_KEY_E,
				// Cam Rotation keys
				GLFW_KEY_I, GLFW_KEY_J, GLFW_KEY_K, GLFW_KEY_L, GLFW_KEY_U, GLFW_KEY_O,
			};
			m_keyInput = std::make_unique<KeyInput>(registeredKeys);
		}

		m_scripts.push_back(std::move(script));
	}


	bool GameEntity::removeScript(const Res &path)
	{
		auto it = std::find_if(m_scripts.begin(), m_scripts.end(), [&path](std::unique_ptr<Script> &ownedScript)
		{
			if (ownedScript.get()->getPath() == path)
			{
				return true;
			}
			return false;
		});

		if (it == m_scripts.end()) return false;
		m_scripts.erase(it);
		return true;
	}


	std::vector<Res> GameEntity::getScriptPaths() const
	{
		std::vector<Res> scriptPaths;
		for (const auto &script : m_scripts)
		{
			scriptPaths.push_back(script->getPath());
		}
		return scriptPaths;
	}


	void GameEntity::preupdate()
	{
		// Disown all children waiting to be disowned
		auto &transform = this->transform();
		for (GameEntity *toDisown : transform.m_childrenAwaitingDisown)
		{
			EventManager::invokeEvent<GameEntity *>(TANK_EVENT_ENTITY_DISOWNED, toDisown);
			transform.m_children.erase(transform.m_children.begin() + toDisown->transform().getSiblingIndex());
		}
		transform.m_childrenAwaitingDisown.clear();

		// Adopt all children waiting to be adopted
		std::vector<GameEntity *> adoptedChildren;
		for (auto it = transform.m_childrenAwaitingAdopt.begin(); it != transform.m_childrenAwaitingAdopt.end(); ++it)
		{
			auto &[child, index] = *it;
			adoptedChildren.push_back(child.get());

			// Insert at `index` if provided, otherwise just push_back
			if (index.has_value())
			{
				TE_CORE_TRACE(std::format("{} insert child (index {})", name(), index.value()));
				transform.m_children.insert(transform.m_children.begin() + index.value(), std::move(child));
			}
			else
			{
				TE_CORE_TRACE(std::format("{} push_back child (index {})", name(), transform.m_children.size()));
				transform.m_children.push_back(std::move(child));
			}

			GameEntity *entity = adoptedChildren.back();
			// setName sets name to NAME (0) if any siblings share its name (then NAME (1) if NAME (0) already exists, etc...)
			entity->setName(entity->name());
			EventManager::invokeEvent<GameEntity *>(TANK_EVENT_ENTITY_ADOPTED, entity);
		}
		transform.m_childrenAwaitingAdopt.clear();

		// If this entity has started, start all newly adopted children.
		for (auto child : adoptedChildren)
		{
			// m_started must be checked before each child, in case a child destroys this entity,
			// in its `Start`.
			if (!m_started) break;
			child->start();
		}
	}


	void GameEntity::update()
	{
		if (!isEnabled()) return;

		preupdate();

		// Handle scripts
		if (m_started)
		{
			for (const auto &script : m_scripts)
			{
				// A script can stop the rest from running (e.g. by destroying its entity).
				// If this has happened (m_started is false), the rest mustn't then run.
				if (!m_started) break;

				if (script->getEnabled())
				{
					script->update();
				}
			}
		}

		// Update KeyInput (decay inputs)
		if (m_keyInput) m_keyInput->update();

		// Recursively update
		for (auto it = transform().m_children.begin(); it != transform().m_children.end(); ++it)
		{
			(*it)->update();
		}
	}


	void GameEntity::destroy()
	{
		GameEntity *parent = transform().getParent();
		if (!parent)
		{
			TE_CORE_ERROR(std::format("Can't destroy {}, as it's the scene's root.", name()));
			return;
		}

		// Don't destroy an object already awaiting destruction.
		if (isAwaitingDestroy()) return;

		// Stop its scripts (and its children's) now, rather than when it's deleted.
		// This means their OnDestroy runs while the scene is intact, and not in the middle of the
		// parent removing its children.
		stop();

		parent->transform().m_childrenAwaitingDisown.push_back(this);
	}


	bool GameEntity::isAwaitingDestroy() const
	{
		GameEntity *parent = transform().getParent();
		if (!parent) return false;

		const auto &awaitingDisown = parent->transform().m_childrenAwaitingDisown;
		return std::find(awaitingDisown.begin(), awaitingDisown.end(), this) != awaitingDisown.end();
	}
}