#include <doctest/doctest.h>
#include <components/Camera.h>


namespace
{
	using namespace Tank;


	void checkVec3(const glm::vec3 &actual, const glm::vec3 &expected)
	{
		CAPTURE(actual);
		CAPTURE(expected);
		for (int i = 0; i < 3; i++)
		{
			CHECK(actual[i] == doctest::Approx(expected[i]));
		}
	}
}


TEST_SUITE("CameraComponent")
{
	TEST_CASE("A new camera's eye starts behind the origin, looking at the origin")
	{
		CameraComponent camera;
		checkVec3(camera.camera.getTransformedEye(), { 0.0f, 0.0f, 3.0f });
		checkVec3(camera.camera.getTransformedCentre(), { 0.0f, 0.0f, 0.0f });
		checkVec3(camera.camera.getTransformedUp(), { 0.0f, 1.0f, 0.0f });
	}
}
