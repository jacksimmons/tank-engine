#pragma once
#include <glm/gtx/quaternion.hpp>
#include <Serialisation/Serialisation.h>
#include <Scene/SceneCamera.h>
#include <Transformation.h>


namespace Tank
{
	class SceneCamera;


	struct TANK_API CameraComponent
	{
		SceneCamera camera;
		float panSpeed = 5;
		float rotationSpeed = 10;
		bool freeLookEnabled = true;

		CameraComponent() = default;
		CameraComponent(CameraComponent &) = default;
	};
}