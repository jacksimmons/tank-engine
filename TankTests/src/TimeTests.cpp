#include <doctest/doctest.h>
#include <thread>
#include <Scene/Scene.h>
#include <Static/Time.h>


TEST_SUITE("Time")
{
	using namespace Tank;


	// Regression test: the delta was the processor time used by the previous frame (std::clock), which doesn't count
	// time spent waiting (e.g. for vsync), so time-based movement in scripts was far too slow.
	TEST_CASE("The frame delta is the real time between the starts of the previous frame and this one")
	{
		Time::beginFrame();
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
		Time::beginFrame();

		CHECK(Time::getFrameDelta() >= 0.05f);
		CHECK(Time::getFrameDelta() < 5.0f);
	}

	TEST_CASE("The time since Play mode started is measured from the start of the frame in which it started")
	{
		Scene scene;
		Time::beginFrame();
		scene.startup();
		CHECK(Time::getTimeSincePlayStarted() == 0.0f);

		std::this_thread::sleep_for(std::chrono::milliseconds(50));
		// It doesn't change within a frame
		CHECK(Time::getTimeSincePlayStarted() == 0.0f);

		Time::beginFrame();
		scene.startup(); // (Called every frame in Play mode)
		const float sincePlayStarted = Time::getTimeSincePlayStarted();
		CHECK(sincePlayStarted >= 0.05f);
		CHECK(sincePlayStarted == doctest::Approx(Time::getFrameDelta()));

		// Restarting Play mode starts from 0 again.
		scene.shutdown();
		Time::beginFrame();
		scene.startup();
		CHECK(Time::getTimeSincePlayStarted() == 0.0f);

		scene.shutdown();
	}
}
