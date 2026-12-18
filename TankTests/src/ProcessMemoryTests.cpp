#include <doctest/doctest.h>
#include <Static/ProcessMemory.h>
#include <cstring>
#include <fstream>
#ifndef _WIN32
#include <unistd.h>
#endif


namespace
{
	using namespace Tank;

	constexpr std::size_t MiB = 1024 * 1024;


	/// @brief Absolute difference between two sizes.
	std::size_t diff(std::size_t a, std::size_t b) { return a > b ? a - b : b - a; }


#ifndef _WIN32
	/// @brief Resident set size, from /proc/self/statm (a page count) rather than ProcessMemory's
	/// source (/proc/self/status), as an independent ground truth.
	std::size_t statmResidentBytes()
	{
		std::ifstream statm("/proc/self/statm");
		std::size_t sizePages = 0, residentPages = 0;
		statm >> sizePages >> residentPages;
		REQUIRE(statm);
		return residentPages * (std::size_t)sysconf(_SC_PAGESIZE);
	}
#endif
}


TEST_CASE("ProcessMemory::formatBytes uses binary units")
{
	CHECK(ProcessMemory::formatBytes(0) == "0 B");
	CHECK(ProcessMemory::formatBytes(1023) == "1023 B");
	CHECK(ProcessMemory::formatBytes(1024) == "1.00 KiB");
	CHECK(ProcessMemory::formatBytes(1536) == "1.50 KiB");
	CHECK(ProcessMemory::formatBytes(200 * MiB) == "200.00 MiB");
	CHECK(ProcessMemory::formatBytes(3 * 1024 * MiB) == "3.00 GiB");
	// Larger than an int can hold.
	CHECK(ProcessMemory::formatBytes(5ull * 1024 * 1024 * MiB) == "5.00 TiB");
}


TEST_CASE("ProcessMemory::get measures resident memory")
{
	const auto before = ProcessMemory::get();
	REQUIRE(before.has_value());
	CHECK(before->residentBytes > 0);
	CHECK(before->peakResidentBytes >= before->residentBytes);

#ifndef _WIN32
	SUBCASE("Matches /proc/self/statm")
	{
		const std::size_t truth = statmResidentBytes();
		const auto usage = ProcessMemory::get();
		REQUIRE(usage.has_value());
		// Both are read from the same kernel counters, a moment apart.
		CHECK(diff(usage->residentBytes, truth) < 4 * MiB);
	}
#endif

	SUBCASE("Rises by the size of a large allocation once it is touched")
	{
		constexpr std::size_t size = 200 * MiB;

		// Untouched pages aren't resident, so allocate and then write to every byte.
		auto block = std::make_unique<unsigned char[]>(size);
		std::memset(block.get(), 0xAB, size);
		// Read some back, so the writes can't be optimised away.
		REQUIRE(block[0] == 0xAB);
		REQUIRE(block[size - 1] == 0xAB);
		REQUIRE(block[size / 2] == 0xAB);

		const auto after = ProcessMemory::get();
		REQUIRE(after.has_value());

		// Allow some slack for other allocations (e.g. by runtime threads) and the OS's accounting.
		const std::size_t rise = after->residentBytes > before->residentBytes ? after->residentBytes - before->residentBytes : 0;
		INFO("Rise: ", ProcessMemory::formatBytes(rise));
		CHECK(rise > size - 20 * MiB);
		CHECK(rise < size + 20 * MiB);
		CHECK(after->peakResidentBytes >= after->residentBytes);
		CHECK(after->peakResidentBytes >= before->peakResidentBytes);

#ifndef _WIN32
		CHECK(diff(after->residentBytes, statmResidentBytes()) < 4 * MiB);
#endif
	}
}
