#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtx/quaternion.hpp>
#include <Log.h>
#include <KeyInput.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Components/Camera.h>
#include <Components/Transform.h>
#include <Static/Time.h>
#include "UserTypes.h"
#include "Glue.h"


#define KEY(x) std::pair<std::string_view, int> { #x, GLFW_KEY_##x }


// Every binding is described as it's bound, so its docs come from the same code.
// Types in the descriptions are LuaLS types: https://luals.github.io/wiki/annotations/
namespace Tank::UserTypes
{
	namespace
	{
		using LuaDocs::Params;
		using LuaDocs::Signature;


		/// @brief A type for the Log class, which only has static functions.
		struct LuaLog {};


		void bindVec3(Glue &glue)
		{
			glue.newClass<glm::vec3>("Vec3", "A 3D vector.")
				.constructors({ Params{}, Params{ { "x", "number" }, { "y", "number" }, { "z", "number" } } },
					[] { return glm::vec3(0.0f); },
					[](float x, float y, float z) { return glm::vec3(x, y, z); })
				.field("x", "number", "", &glm::vec3::x)
				.field("y", "number", "", &glm::vec3::y)
				.field("z", "number", "", &glm::vec3::z)
				.op(sol::meta_function::addition, "Vec3", "Vec3",
					[](const glm::vec3 &a, const glm::vec3 &b) { return a + b; })
				.op(sol::meta_function::subtraction, "Vec3", "Vec3",
					[](const glm::vec3 &a, const glm::vec3 &b) { return a - b; })
				.op(sol::meta_function::multiplication, "number", "Vec3",
					[](const glm::vec3 &v, float scalar) { return v * scalar; })
				.op(sol::meta_function::division, "number", "Vec3",
					[](const glm::vec3 &v, float scalar) { return v / scalar; })
				.op(sol::meta_function::unary_minus, "", "Vec3",
					[](const glm::vec3 &v) { return -v; })
				.op(sol::meta_function::equal_to, "Vec3", "boolean",
					[](const glm::vec3 &a, const glm::vec3 &b) { return a == b; })
				.op(sol::meta_function::to_string, "", "string",
					[](const glm::vec3 &v) { return std::format("Vec3({}, {}, {})", v.x, v.y, v.z); });
		}


		void bindKeyInput(Glue &glue)
		{
			// The keys must be ones that GameEntity::addScript monitors.
			glue.newEnum("KeyCode", "A keyboard key (its GLFW key code).", {
				KEY(W),
				KEY(A),
				KEY(S),
				KEY(D),
			});

			glue.newEnum<KeyState>("KeyState", "A key's input state, in the current frame.", {
				{ "Pressed", KeyState::Pressed },
				{ "Held", KeyState::Held },
				{ "Released", KeyState::Released },
				{ "NotPressed", KeyState::NotPressed },
			});

			glue.newClass<KeyInput>("KeyInput", "The keyboard input an entity receives.")
				.method("get_key_state", "Gets a key's state, in the current frame.",
					{ { { { "code", "KeyCode" } }, "KeyState" } },
					&KeyInput::getKeyState);
		}


		void bindEntity(Glue &glue)
		{
			glue.newClass<GameEntity>("GameEntity", "An entity in the scene.")
				.field("name", "string", "", sol::property(&GameEntity::name, &GameEntity::setName))
				.field("transform", "Transform", "(Read-only)",
					sol::readonly_property([](GameEntity &entity) { return &entity.transform(); }))
				.field("key_input", "KeyInput", "(Read-only)", sol::readonly_property(&GameEntity::keyInput));

			glue.newClass<TransformComponent>("Transform", "An entity's position, rotation and scale, relative to its parent.")
				.field("translation", "Vec3", "", &TransformComponent::translation)
				.field("rotation", "Vec3", "As Euler angles (pitch, yaw, roll), in radians.", sol::property(
					[](const TransformComponent &transform) { return glm::eulerAngles(transform.rotation); },
					[](TransformComponent &transform, const glm::vec3 &euler) { transform.rotation = glm::quat(euler); }))
				.field("scale", "Vec3", "", &TransformComponent::scale)
				.method("get_child", "Gets a child, by its index (from 0) or its name. Returns nil if it doesn't exist.",
					{
						{ { { "index", "integer" } }, "GameEntity?" },
						{ { { "name", "string" } }, "GameEntity?" },
					},
					static_cast<GameEntity *(TransformComponent::*)(int) const>(&TransformComponent::getChild),
					static_cast<GameEntity *(TransformComponent::*)(const std::string &) const>(&TransformComponent::getChild));
		}


		void bindScene(Glue &glue)
		{
			glue.newClass<CameraComponent>("Camera", "A camera in the scene.")
				.method("set_pos", "Moves the camera to `pos`.",
					{ { { { "pos", "Vec3" } } } },
					[](CameraComponent &camera, const glm::vec3 &pos) { camera.camera.setPosition(pos); });

			glue.newClass<Scene>("Scene", "A scene: a tree of entities.")
				.field("active_camera", "Camera?", "The camera the scene is viewed from. (Read-only)",
					sol::readonly(&Scene::activeCamera))
				.staticField("current", "Scene?", "The scene that's playing. (Read-only)",
					sol::readonly_property([] { return Scene::s_activeScene; }));
		}


		void bindTime(Glue &glue)
		{
			glue.newClass<Time>("Time", "The time, in Play mode.")
				.staticField("delta", "number", "The time between the starts of the previous frame and this one, in seconds. (Read-only)",
					sol::readonly_property(&Time::getFrameDelta))
				.staticField("since_play_started", "number",
					"The time from the start of the first frame of Play mode, to the start of this frame, in seconds. (Read-only)",
					sol::readonly_property(&Time::getTimeSincePlayStarted));
		}


		void bindLog(Glue &glue)
		{
			const std::vector<Signature> message = { { { { "message", "string" } } } };
			glue.newClass<LuaLog>("Log", "Writes messages to the engine's log, which is shown in the Console.")
				.staticFunction("trace", "", message, [](const std::string &text) { TE_TRACE(text); })
				.staticFunction("info", "", message, [](const std::string &text) { TE_INFO(text); })
				.staticFunction("warn", "", message, [](const std::string &text) { TE_WARN(text); })
				.staticFunction("error", "", message, [](const std::string &text) { TE_ERROR(text); });
		}
	}


	LuaDocs::Api bind(sol::state &lua, GameEntity *entity)
	{
		LuaDocs::Api api;
		Glue glue(lua, api);

		bindVec3(glue);
		bindKeyInput(glue);
		bindEntity(glue);
		bindScene(glue);
		bindTime(glue);
		bindLog(glue);

		glue.global("entity", "GameEntity", "The entity this script is attached to.", entity);

		return api;
	}


	LuaDocs::Api describe()
	{
		sol::state lua;
		return UserTypes::bind(lua, nullptr);
	}
}
