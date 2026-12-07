#include <doctest/doctest.h>
#include <Components/Transform.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Transformations/VectorSpaces.h>


namespace
{
	using namespace Tank;


	/// A scene with no window or renderer, with helpers for building a tree of transforms.
	struct ModelMatrixFixture
	{
		Scene scene;

		ModelMatrixFixture() { setTransform(root()); }

		GameEntity *root() const { return scene.root(); }

		static void setTransform(
			GameEntity *entity,
			glm::vec3 translation = glm::vec3(0.0f),
			glm::quat rotation = glm::identity<glm::quat>(),
			glm::vec3 scale = glm::vec3(1.0f)
		)
		{
			TransformComponent &transform = entity->transform();
			transform.translation = translation;
			transform.rotation = rotation;
			transform.scale = scale;
		}

		/// @brief Adds a child to `parent`, then completes the adoption.
		GameEntity *addChildTo(GameEntity *parent)
		{
			std::unique_ptr<GameEntity> child = scene.createEntity();
			GameEntity *raw = child.get();
			setTransform(raw);
			parent->transform().addChild(std::move(child));
			// Adoptions are deferred until the next update, so perform them (without updating anything else).
			root()->transform().forEachDescendant([](GameEntity *entity) { entity->preupdate(); });
			return raw;
		}

		/// @brief Where an entity's local origin ends up in world space.
		static glm::vec3 worldOrigin(const GameEntity *entity)
		{
			return glm::vec3(VectorSpaces::modelToWorld(entity->transform()) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
		}

		static void checkVec3(glm::vec3 actual, glm::vec3 expected)
		{
			CHECK(actual.x == doctest::Approx(expected.x));
			CHECK(actual.y == doctest::Approx(expected.y));
			CHECK(actual.z == doctest::Approx(expected.z));
		}

		static void checkMat4(const glm::mat4 &actual, const glm::mat4 &expected)
		{
			for (int col = 0; col < 4; col++)
			{
				for (int row = 0; row < 4; row++)
				{
					CAPTURE(col);
					CAPTURE(row);
					CHECK(actual[col][row] == doctest::Approx(expected[col][row]));
				}
			}
		}
	};


	/// @brief A rotation of `degrees` about the Z axis (anticlockwise looking down -Z).
	glm::quat rotationZ(float degrees)
	{
		return glm::angleAxis(glm::radians(degrees), glm::vec3(0.0f, 0.0f, 1.0f));
	}
}


TEST_SUITE("TransformComponent::toMatrix")
{
	TEST_CASE("Is set to identity for a new entity, and the scene root")
	{
		// Deliberately not using ModelMatrixFixture, which would set the root's transform itself.
		Scene scene;
		std::unique_ptr<GameEntity> entity = scene.createEntity();
		ModelMatrixFixture::checkMat4((glm::mat4)scene.root()->transform(), glm::identity<glm::mat4>());
		ModelMatrixFixture::checkMat4((glm::mat4)entity->transform(), glm::identity<glm::mat4>());
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Checks origin in model space is only modified by translation")
	{
		GameEntity *entity = addChildTo(root());
		setTransform(entity, { 3.0f, 0.0f, 0.0f }, rotationZ(90.0f), glm::vec3(2.0f));
		glm::mat4 transform = (glm::mat4)entity->transform();
		CAPTURE(transform);
		// Expect the origin is unaffected by rotation and scale
		checkVec3(
			transform * glm::vec4 { 0.0f, 0.0f, 0.0f, 1.0f },
			{ 3.0f, 0.0f, 0.0f }
		);
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Checks points in model space are transformed by model matrix in the order S * R * T")
	{
		GameEntity *entity = addChildTo(root());
		setTransform(entity, { 3.0f, 0.0f, 0.0f }, rotationZ(90.0f), glm::vec3(2.0f));
		glm::mat4 transform = (glm::mat4)entity->transform();
		CAPTURE(transform);
		// Expect the point is scaled, then rotated, then translated: (1, 0, 0) -> (2, 0, 0) -> (0, 2, 0) -> (3, 2, 0).
		glm::vec3 point = glm::vec3(transform * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
		checkVec3(point, { 3.0f, 2.0f, 0.0f });
	}
}


TEST_SUITE("VectorSpaces::modelToWorld")
{
	TEST_CASE_FIXTURE(ModelMatrixFixture, "Is equal to the local matrix, for root entities")
	{
		setTransform(root(), { 1.0f, 2.0f, 3.0f }, rotationZ(30.0f), glm::vec3(2.0f));
		checkMat4(VectorSpaces::modelToWorld(root()->transform()), (glm::mat4)root()->transform());
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Is the identity for a tree of identity transforms")
	{
		GameEntity *child = addChildTo(root());
		GameEntity *grandchild = addChildTo(child);

		checkMat4(VectorSpaces::modelToWorld(grandchild->transform()), glm::identity<glm::mat4>());
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Accumulates ancestors' translations")
	{
		GameEntity *parent = addChildTo(root());
		GameEntity *child = addChildTo(parent);
		GameEntity *grandchild = addChildTo(child);
		setTransform(parent, { 10.0f, 0.0f, 0.0f });
		setTransform(child, { 0.0f, 5.0f, 0.0f });
		setTransform(grandchild, { 0.0f, 0.0f, -2.0f });

		checkVec3(worldOrigin(parent), { 10.0f, 0.0f, 0.0f });
		checkVec3(worldOrigin(child), { 10.0f, 5.0f, 0.0f });
		checkVec3(worldOrigin(grandchild), { 10.0f, 5.0f, -2.0f });
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Applies a parent's scale to its children's translations")
	{
		GameEntity *parent = addChildTo(root());
		GameEntity *child = addChildTo(parent);
		GameEntity *grandchild = addChildTo(child);
		setTransform(parent, glm::vec3(0.0f), glm::identity<glm::quat>(), glm::vec3(2.0f));
		setTransform(child, { 1.0f, 0.0f, 0.0f }, glm::identity<glm::quat>(), glm::vec3(3.0f));
		setTransform(grandchild, { 0.0f, 1.0f, 0.0f });

		// Child: (1, 0, 0) scaled by the parent's 2.
		checkVec3(worldOrigin(child), { 2.0f, 0.0f, 0.0f });
		// Grandchild: (0, 1, 0) scaled by the child's 3 then the parent's 2, plus the child's world position.
		checkVec3(worldOrigin(grandchild), { 2.0f, 6.0f, 0.0f });
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Applies a parent's rotation to its children (parent * child order)")
	{
		GameEntity *parent = addChildTo(root());
		GameEntity *child = addChildTo(parent);
		setTransform(parent, glm::vec3(0.0f), rotationZ(90.0f));
		setTransform(child, { 1.0f, 0.0f, 0.0f });

		// The parent's rotation turns the child's +X offset into +Y. Multiplying in the wrong order (child * parent)
		// would leave the child at (1, 0, 0).
		checkVec3(worldOrigin(child), { 0.0f, 1.0f, 0.0f });
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Is the product of every ancestor's local matrix, root first")
	{
		GameEntity *parent = addChildTo(root());
		GameEntity *child = addChildTo(parent);
		setTransform(root(), { 1.0f, -2.0f, 0.5f }, rotationZ(15.0f), { 1.0f, 2.0f, 1.0f });
		setTransform(parent, { 0.0f, 3.0f, 0.0f }, rotationZ(-40.0f), glm::vec3(0.5f));
		setTransform(child, { 4.0f, 0.0f, 1.0f }, rotationZ(120.0f), { 2.0f, 1.0f, 3.0f });

		glm::mat4 expected = (glm::mat4)root()->transform() * (glm::mat4)parent->transform() * (glm::mat4)child->transform();
		checkMat4(VectorSpaces::modelToWorld(child->transform()), expected);
	}

	TEST_CASE_FIXTURE(ModelMatrixFixture, "Reflects a change of parent")
	{
		GameEntity *a = addChildTo(root());
		GameEntity *b = addChildTo(root());
		GameEntity *child = addChildTo(a);
		setTransform(a, { 5.0f, 0.0f, 0.0f });
		setTransform(b, { 0.0f, 0.0f, 7.0f });
		setTransform(child, { 0.0f, 1.0f, 0.0f });

		checkVec3(worldOrigin(child), { 5.0f, 1.0f, 0.0f });

		REQUIRE(child->transform().setParent(b));
		checkVec3(worldOrigin(child), { 0.0f, 1.0f, 7.0f });
	}
}
