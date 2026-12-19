#pragma once
#include <optional>


namespace Tank
{
	/// @brief A snapshot of the memory the OS has given this process.
	struct ProcessMemoryUsage
	{
		/// @brief Bytes of this process' memory currently held in physical RAM.
		/// Linux: the resident set size (VmRSS). Windows: the working set.
		/// Both include shared memory, such as mapped libraries and driver memory.
		std::size_t residentBytes = 0;
		/// @brief The highest residentBytes has been since the process started.
		/// Linux: VmHWM. Windows: the peak working set.
		std::size_t peakResidentBytes = 0;
	};


	/// @brief Queries the OS for this process' memory usage.
	class TANK_API ProcessMemory
	{
	public:
		/// @brief What the OS calls ProcessMemoryUsage::residentBytes, for labels.
#ifdef _WIN32
		static constexpr const char *RESIDENT_NAME = "Working set";
#else
		static constexpr const char *RESIDENT_NAME = "Resident set (RSS)";
#endif

		/// @brief The current memory usage, or nullopt if the OS could not be queried.
		static std::optional<ProcessMemoryUsage> get();

		/// @brief Formats a number of bytes with binary units (B, KiB, MiB, GiB, TiB),
		/// to 2 decimal places (except for B). E.g. 1536 -> "1.50 KiB".
		static std::string formatBytes(std::size_t bytes);
	};
}
