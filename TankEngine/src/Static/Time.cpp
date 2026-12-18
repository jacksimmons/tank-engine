#include "Time.h"
#include <chrono>


namespace Tank
{
	// Initialise the current time.
	TimePoint Time::s_currentTime = std::chrono::system_clock::now();
	Time::FrameClock::time_point Time::s_frameStart = Time::FrameClock::now();
	Time::FrameClock::time_point Time::s_playStart = Time::s_frameStart;
	// Set time between frames to 0 until the second frame has started.
	float Time::s_frameDelta = 0;
	bool Time::s_hasFrameStarted = false;


	const TimePoint &Time::getCurrentTime()
	{
		Time::s_currentTime = std::chrono::system_clock::now();
		return Time::s_currentTime;
	}


	void Time::beginFrame()
	{
		// Real (wall-clock) time is used, rather than processor time (std::clock), which doesn't count
		// time spent waiting (e.g. for vsync), and counts time spent on every thread.
		const FrameClock::time_point now = FrameClock::now();
		// The first frame has no previous frame (the time since startup would include loading).
		s_frameDelta = s_hasFrameStarted ? std::chrono::duration<float>(now - s_frameStart).count() : 0;
		s_frameStart = now;
		s_hasFrameStarted = true;
	}


	void Time::startPlay()
	{
		s_playStart = s_frameStart;
	}


	float Time::getTimeSincePlayStarted()
	{
		return std::chrono::duration<float>(s_frameStart - s_playStart).count();
	}
}
