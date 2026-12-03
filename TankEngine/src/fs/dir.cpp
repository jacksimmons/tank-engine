#include <Log.h>
#include "Dir.h"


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
}