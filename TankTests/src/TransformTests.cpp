#include <doctest/doctest.h>
#include <Components/Name.h>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>


namespace
{
	using namespace Tank;


	/// A scene with no window or renderer, with helpers for building and inspecting its entity tree.
	struct TreeFixture
	{
		Scene scene;

		GameEntity *root() const { return scene.root(); }

		/// @brief Creates an entity named `name` as the last child of `parent`, and completes the adoption.
		GameEntity *add(GameEntity *parent, const std::string &name)
		{
			std::unique_ptr<GameEntity> child = scene.createEntity();
			GameEntity *raw = child.get();
			raw->getComponent<NameComponent>().Name = name;
			parent->transform().addChild(std::move(child));
			flush();
			return raw;
		}

		/// @brief Adoptions are deferred until the next update, so perform them (without updating anything else).
		void flush()
		{
			root()->transform().forEachDescendant([](GameEntity *entity) { entity->preupdate(); });
		}

		/// @brief The names of `parent`'s children, in sibling order.
		static std::vector<std::string> childNames(const GameEntity *parent)
		{
			std::vector<std::string> names;
			for (const GameEntity *child : parent->children()) names.push_back(child->name());
			return names;
		}
	};
}


TEST_SUITE("TransformComponent::setParent")
{
	TEST_CASE_FIXTURE(TreeFixture, "Moves an entity to a new parent")
	{
		GameEntity *a = add(root(), "A");
		GameEntity *b = add(root(), "B");

		CHECK(a->transform().setParent(b));
		flush();

		CHECK(a->transform().getParent() == b);
		CHECK(childNames(b) == std::vector<std::string>{ "A" });
		CHECK(childNames(root()) == std::vector<std::string>{ "B" });
	}

	TEST_CASE_FIXTURE(TreeFixture, "Adoption is deferred until preupdate, but the parent is set immediately")
	{
		GameEntity *a = add(root(), "A");
		GameEntity *b = add(root(), "B");

		REQUIRE(a->transform().setParent(b));

		// Already removed from the old parent, and pointing at the new one...
		CHECK(a->transform().getParent() == b);
		CHECK(childNames(root()) == std::vector<std::string>{ "B" });
		// ...but not in the new parent's children until the adoption is performed.
		CHECK(b->transform().getChildCount() == 0);

		flush();
		CHECK(childNames(b) == std::vector<std::string>{ "A" });
	}

	TEST_CASE_FIXTURE(TreeFixture, "Inserts at the given sibling index")
	{
		GameEntity *a = add(root(), "A");
		GameEntity *b = add(root(), "B");
		add(b, "X");
		add(b, "Y");

		CHECK(a->transform().setParent(b, 1));
		flush();

		CHECK(childNames(b) == std::vector<std::string>{ "X", "A", "Y" });
		CHECK(a->transform().getSiblingIndex() == 1);
	}

	TEST_CASE_FIXTURE(TreeFixture, "Moves the entity's descendants with it")
	{
		GameEntity *a = add(root(), "A");
		GameEntity *c = add(a, "C");
		GameEntity *b = add(root(), "B");

		CHECK(a->transform().setParent(b));
		flush();

		CHECK(c->transform().getParent() == a);
		CHECK(childNames(a) == std::vector<std::string>{ "C" });
		CHECK(childNames(b) == std::vector<std::string>{ "A" });
	}

	TEST_CASE_FIXTURE(TreeFixture, "Refuses to reparent when the new parent is no different")
	{
		GameEntity *a = add(root(), "A");
		add(root(), "B");

		CHECK_FALSE(a->transform().setParent(root()));
		flush();

		CHECK(a->transform().getParent() == root());
		CHECK(childNames(root()) == std::vector<std::string>{ "A", "B" });
	}

	TEST_CASE_FIXTURE(TreeFixture, "Refuses to reparent the root")
	{
		GameEntity *a = add(root(), "A");

		CHECK_FALSE(root()->transform().setParent(a));
		flush();

		CHECK(root()->transform().getParent() == nullptr);
		CHECK(childNames(root()) == std::vector<std::string>{ "A" });
		CHECK(a->transform().getChildCount() == 0);
	}

	TEST_CASE_FIXTURE(TreeFixture, "Refuses to reparent to a null parent")
	{
		GameEntity *a = add(root(), "A");

		CHECK_FALSE(a->transform().setParent(nullptr));
		flush();

		CHECK(a->transform().getParent() == root());
		CHECK(childNames(root()) == std::vector<std::string>{ "A" });
	}

	TEST_CASE_FIXTURE(TreeFixture, "Refuses to reparent an entity to itself")
	{
		GameEntity *a = add(root(), "A");

		CHECK_FALSE(a->transform().setParent(a));
		flush();

		CHECK(a->transform().getParent() == root());
		CHECK(childNames(root()) == std::vector<std::string>{ "A" });
		CHECK(a->transform().getChildCount() == 0);
	}

	TEST_CASE_FIXTURE(TreeFixture, "Refuses to parent an entity to one of its descendants")
	{
		GameEntity *a = add(root(), "A");
		GameEntity *c = add(a, "C");
		GameEntity *d = add(c, "D");

		SUBCASE("Child") { CHECK_FALSE(a->transform().setParent(c)); }
		SUBCASE("Grandchild") { CHECK_FALSE(a->transform().setParent(d)); }
		flush();

		// The tree is unchanged.
		CHECK(a->transform().getParent() == root());
		CHECK(childNames(root()) == std::vector<std::string>{ "A" });
		CHECK(childNames(a) == std::vector<std::string>{ "C" });
		CHECK(childNames(c) == std::vector<std::string>{ "D" });
	}
}


TEST_SUITE("GameEntity::destroy")
{
	TEST_CASE_FIXTURE(TreeFixture, "Removes an entity at its next preupdate, outside Play mode")
	{
		GameEntity *a = add(root(), "A");
		add(root(), "B");

		a->destroy();
		CHECK(childNames(root()) == std::vector<std::string>{ "A", "B" });

		flush();
		CHECK(childNames(root()) == std::vector<std::string>{ "B" });
	}

	TEST_CASE_FIXTURE(TreeFixture, "Removes a disabled entity")
	{
		GameEntity *a = add(root(), "A");
		a->setEnabled(false);

		a->destroy();
		flush();

		CHECK(root()->transform().getChildCount() == 0);
	}

	TEST_CASE_FIXTURE(TreeFixture, "Starting and stopping Play mode doesn't remove any entities")
	{
		GameEntity *a = add(root(), "A");
		add(a, "C");

		scene.startup();
		scene.shutdown();
		flush();

		CHECK(childNames(root()) == std::vector<std::string>{ "A" });
		CHECK(childNames(a) == std::vector<std::string>{ "C" });
	}
}
