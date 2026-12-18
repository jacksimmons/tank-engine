#pragma once
#include <deque>
#include <mutex>
#include <string>
#include <spdlog/sinks/base_sink.h>


namespace Tank::Editor
{
	/// @brief How severe a logged message is, from least to most severe.
	/// Each has its own log macro (e.g. TE_WARN and TE_CORE_WARN log Warn messages).
	enum class LogSeverity
	{
		Trace,
		Info,
		Warn,
		Error,
		Fatal
	};
	inline constexpr std::size_t LOG_SEVERITY_COUNT = static_cast<std::size_t>(LogSeverity::Fatal) + 1;


	/// @brief Records the lines that the engine's loggers (see Log) print to the terminal, so the Console can show them.
	/// Messages can be logged from any thread, but the recorded lines are only read on the main thread.
	class LogHistory final : public spdlog::sinks::base_sink<std::mutex>
	{
	public:
		/// @brief A line of a logged message, as printed to the terminal.
		/// A message with several lines (e.g. an exception and its stack trace) is recorded as one Line per line.
		struct Line
		{
			LogSeverity severity;
			std::string text;
		};

		/// @brief The most lines kept. After that, the oldest are dropped.
		static constexpr std::size_t MAX_LINES = 5000;

	private:
		// Singleton pattern.
		static std::shared_ptr<LogHistory> s_history;

		/// We need to add to the back, and pop from the front, so deque is perfect for the following lists.

		/// @brief Lines logged since the last `update` (from any thread). Guarded by `mutex_`.
		std::deque<Line> m_pending;
		/// @brief Lines logged before the last `update`. Main thread only.
		std::deque<Line> m_lines;

	public:
		LogHistory();

		/// @brief Starts recording what the engine's loggers print, for the rest of the program (if not already recording).
		/// Must be called on the main thread before any other thread logs, as it adds to the loggers' sinks
		/// (which isn't thread-safe).
		static void start();
		/// @brief The history singleton recorded since `start` was called. Must not be called before then.
		static LogHistory &get();

		/// @brief Adds the lines logged since the last call (from any thread) to `lines`.
		/// Must be called on the main thread.
		void update();
		/// @brief The recorded lines, oldest first, as of the last `update`. Main thread only.
		const std::deque<Line> &lines() const { return m_lines; }
		/// @brief Forgets every line logged so far. Must be called on the main thread.
		void clear();

	protected:
		void sink_it_(const spdlog::details::log_msg &msg) override;
		void flush_() override {}
	};
}
