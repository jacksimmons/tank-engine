#include <cassert>
#include <spdlog/pattern_formatter.h>
#include <Log.h>
#include "LogHistory.h"


namespace Tank::Editor
{
	std::shared_ptr<LogHistory> LogHistory::s_history;


	/// @brief The severity of a message logged at `level`.
	static LogSeverity toSeverity(spdlog::level::level_enum level)
	{
		switch (level)
		{
		case spdlog::level::trace:
		case spdlog::level::debug: return LogSeverity::Trace;
		case spdlog::level::info: return LogSeverity::Info;
		case spdlog::level::warn: return LogSeverity::Warn;
		case spdlog::level::err: return LogSeverity::Error;
		default: return LogSeverity::Fatal;
		}
	}


	/// @brief Adds `line` to the end of `lines`, dropping the oldest line if that makes too many.
	static void push(std::deque<LogHistory::Line> &lines, LogHistory::Line line)
	{
		lines.push_back(std::move(line));
		if (lines.size() > LogHistory::MAX_LINES) lines.pop_front();
	}


	// Messages are formatted as the terminal shows them, but without a line ending, as each line is stored separately.
	LogHistory::LogHistory()
		: base_sink(std::make_unique<spdlog::pattern_formatter>(Log::PATTERN, spdlog::pattern_time_type::local, ""))
	{
	}


	void LogHistory::start()
	{
		if (s_history) return;

		s_history = std::make_shared<LogHistory>();
		Log::getCoreLogger()->sinks().push_back(s_history);
		Log::getClientLogger()->sinks().push_back(s_history);
	}


	LogHistory &LogHistory::get()
	{
		// Outputs the entire assertation: "s_history && ..."
		assert(s_history && "LogHistory::start hasn't been called.");
		return *s_history;
	}


	void LogHistory::update()
	{
		// Taken all at once, so other threads aren't kept waiting to log.
		std::deque<Line> pending;
		{
			// Create a lock which is released when this scope ends.
			std::lock_guard lock(mutex_);
			pending.swap(m_pending);
		} 

		for (Line &line : pending)
		{
			// std::move the line, to avoid copy-construction (as it's an lvalue, and `push` accepts a Line by value).
			// Safe because `pending` is discarded after this.
			push(m_lines, std::move(line));
		}
	}


	void LogHistory::clear()
	{
		{
			// Create a lock which is released when this scope ends.
			std::lock_guard lock(mutex_);
			m_pending.clear();
		}
		m_lines.clear();
	}


	// Called by base_sink::log, which locks `mutex_` first.
	void LogHistory::sink_it_(const spdlog::details::log_msg &msg)
	{
		spdlog::memory_buf_t formatted;
		formatter_->format(msg, formatted);

		// Each line is stored separately, so every Line is drawn one line tall.
		const LogSeverity severity = toSeverity(msg.level);
		std::string_view text(formatted.data(), formatted.size());
		while (true)
		{
			const std::size_t end = text.find('\n');
			std::string_view line = text.substr(0, end);

			// Strip the '\r' left over from CRLF ("\r\n") line endings, since we split on '\n' only.
			if (line.ends_with('\r')) line.remove_suffix(1);

			push(m_pending, { severity, std::string(line) });

			// If this was the last line, exit.
			if (end == std::string_view::npos) break;
			// Remove the current line and its \n from `text`.
			text.remove_prefix(end + 1);
		}
	}
}
