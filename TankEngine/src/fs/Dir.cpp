#include <Log.h>
#include "Dir.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif


namespace Tank
{
	std::optional<std::error_code> Dir::tryCopy(const fs::path &src, const fs::path &dest, fs::copy_options opts) noexcept
	{
		std::error_code ec;

		// Invalid src -> error (checked first, so nothing is created at dest)
		if (!fs::is_directory(src, ec) || ec)
		{
			if (!ec) ec = std::make_error_code(std::errc::not_a_directory);
			TE_CORE_ERROR(std::format("\"{}\" (Copying from path {} to {})", ec.message(), src.string(), dest.string()));
			return ec;
		}

		// No dest -> try making dest. Each step checks its own error code, since
		// std::filesystem functions reset `ec` on success, which would hide an earlier failure.
		if (!fs::exists(dest, ec) || ec)
		{
			fs::create_directories(dest, ec);
			if (ec)
			{
				TE_CORE_ERROR(std::format("\"{}\" (Creating directory {})", ec.message(), dest.string()));
				return ec;
			}
		}

		fs::copy(src, dest, opts, ec);

		// Output and return any error codes
		if (ec)
		{
			TE_CORE_ERROR(std::format("\"{}\" (Copying from path {} to {})", ec.message(), src.string(), dest.string()));
			return ec;
		}

		return {};
	}

	fs::path Dir::getExecutableDir() noexcept
	{
#ifdef _WIN32
		std::wstring buf(MAX_PATH, L'\0');
		while (true)
		{
			DWORD len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
			if (len == 0) return {};
			// If `buf` is at least `len` (length of the executable path excluding \0),
			// Plus 1 for the null terminator, then the file name fitted, and so break.
			if (len <= buf.size() - 1) { buf.resize(len); break; }
			// Double `buf` size and repeat until the above condition is true.
			buf.resize(buf.size() * 2);
		}
		return fs::path(buf).parent_path();
#else
		std::error_code ec;
		fs::path exe = fs::read_symlink("/proc/self/exe", ec);
		if (ec) return {};
		return exe.parent_path();
#endif
	}
}
