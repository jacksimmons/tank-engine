#include "ProcessMemory.h"
#include <format>
#include <fstream>
#include <limits>
#include <optional>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#ifdef _MSC_VER
#pragma comment(lib, "psapi.lib")
#endif
#endif


namespace Tank
{
	std::optional<ProcessMemoryUsage> ProcessMemory::get()
	{
#ifdef _WIN32
		PROCESS_MEMORY_COUNTERS_EX counters{};
		counters.cb = sizeof(counters);
		if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&counters), sizeof(counters)))
		{
			return std::nullopt;
		}

		ProcessMemoryUsage usage;
		usage.residentBytes = counters.WorkingSetSize;
		usage.peakResidentBytes = counters.PeakWorkingSetSize;
		return usage;
#else
		// Lines are of the form "VmRSS:	  123456 kB", where "kB" means KiB (1024 bytes).
		std::ifstream status("/proc/self/status");
		if (!status) return std::nullopt;

		std::optional<std::size_t> rssKiB, hwmKiB;
		std::string key;
		while (status >> key)
		{
			if (key == "VmRSS:" || key == "VmHWM:")
			{
				std::size_t value;
				if (!(status >> value)) return std::nullopt;
				(key == "VmRSS:" ? rssKiB : hwmKiB) = value;
			}
			status.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		}

		if (!rssKiB || !hwmKiB) return std::nullopt;

		ProcessMemoryUsage usage;
		usage.residentBytes = *rssKiB * 1024;
		usage.peakResidentBytes = *hwmKiB * 1024;
		return usage;
#endif
	}


	std::string ProcessMemory::formatBytes(std::size_t bytes)
	{
		constexpr std::array<const char *, 5> units = { "B", "KiB", "MiB", "GiB", "TiB" };

		if (bytes < 1024) return std::format("{} B", bytes);

		double value = (double)bytes;
		size_t unit = 0;
		while (value >= 1024 && unit < units.size() - 1)
		{
			value /= 1024;
			unit++;
		}
		return std::format("{:.2f} {}", value, units[unit]);
	}
}
