#pragma once


namespace Tank
{
	using TimePoint = std::chrono::system_clock::time_point;

	class TANK_API Time
	{
		friend class Scene;
	private:
		/// @brief A monotonic clock, for measuring time between frames (unaffected by changes to the system clock).
		using FrameClock = std::chrono::steady_clock;

		static TimePoint s_currentTime;

		/// @brief When the current frame started.
		static FrameClock::time_point s_frameStart;
		/// @brief The start of the frame in which Play mode last started.
		static FrameClock::time_point s_playStart;
		static float s_frameDelta;
		/// @brief Whether beginFrame has been called.
		static bool s_hasFrameStarted;

		/// @brief Called when Play mode starts. Play time is measured from the start of the current frame.
		static void startPlay();
	public:
		static const TimePoint &getCurrentTime();

		/// @brief Starts a new frame, measuring the (real) time since the previous frame started.
		/// Called by the Application at the start of each frame.
		static void beginFrame();

		/// @brief The time between the starts of the previous frame and this one, in seconds.
		/// (0 until the second frame.)
		static float getFrameDelta() { return s_frameDelta; }

		/// @brief The time from the start of the frame in which Play mode started, to the start of this frame,
		/// in seconds. It's the same throughout a frame, and is 0 in the first frame of Play mode.
		static float getTimeSincePlayStarted();
	};
}
