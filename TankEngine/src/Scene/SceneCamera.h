#pragma once
#include <Serialisation/Serialisation.h>


namespace Tank
{
	class TANK_API SceneCamera
	{
		friend class Scene;
		friend class CameraComponent;
		friend class Renderer;
		friend class Renderer2D;
		friend class Serialisation;

		// Standard camera matrices
		glm::mat4 m_projection;
		glm::mat4 m_view;

		glm::mat4 m_rotation;
		glm::mat4 m_translation;

		// glm::look_at params
		glm::vec3 m_eye;
		glm::vec3 m_centre;
		glm::vec3 m_up;

	public:
		float cullNear;
		float cullFar;
		
		SceneCamera(glm::vec3 eye = { 0, 0, 3 }, glm::vec3 centre = { 0, 0, 0 }, glm::vec3 up = { 0, 1, 0 });

		void updateProj() { m_projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, cullNear, cullFar); }

		const glm::mat4 &getProjection() const noexcept { return m_projection; }
		const glm::mat4 &getView() const noexcept { return m_view; }

		void setPosition(const glm::vec3 &pos);
		void translate(const glm::vec3 &vec);

		void setRotation(const glm::quat &rot);
		void rotate(const glm::vec3 &vec);

		glm::vec3 getTransformedCentre() const;
		glm::vec3 getTransformedEye() const;
		glm::vec3 getTransformedUp() const;
	};


	template <>
	json Serialisation::serialise<SceneCamera>(SceneCamera *);
	template <>
	SceneCamera Serialisation::deserialise<SceneCamera>(const json &);
}