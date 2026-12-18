#include <Log.h>
#include <FS/Dir.h>
#include <StringHelper.h>
#include <Project/Project.h>
#include "Export.h"


namespace Tank
{
	namespace
	{
		/// @brief The files beside the Windows player. (GLFW and Lua are linked statically.)
		constexpr std::string_view WINDOWS_RUNTIME_FILES[] =
		{
			"TankPlayer.exe",
			"TankEngine.dll",
			"assimp-vc143-mt.dll",
			"nethost.dll",
			"TankCSharpBindings.dll",
			"TankCSharpBindings.runtimeconfig.json",
		};

		/// @brief The files beside the Linux player. (GLFW and Assimp are system packages, and nethost is linked
		/// statically.)
		constexpr std::string_view LINUX_RUNTIME_FILES[] =
		{
			"TankPlayer",
			"libTankEngine.so",
			"TankCSharpBindings.dll",
			"TankCSharpBindings.runtimeconfig.json",
		};


		/// @brief Removes everything an export wrote, so a failed export leaves nothing behind.
		/// @param created Whether the export created `path` (otherwise, `path` was empty before the export).
		void removeExport(const fs::path &path, bool created)
		{
			std::error_code ec;
			if (created)
			{
				fs::remove_all(path, ec);
			}
			else
			{
				for (const fs::directory_entry &entry : fs::directory_iterator(path, ec))
				{
					std::error_code removeEc;
					fs::remove_all(entry.path(), removeEc);
				}
			}

			if (ec) TE_CORE_ERROR(std::format("Export > Couldn't remove the failed export from {}: {}", path.string(), ec.message()));
		}


		/// @brief Copies everything into an export. Returns false if anything couldn't be copied.
		bool copyExport(Export::Platform platform, std::span<const fs::path> runtimeDirs, const fs::path &path)
		{
			// A player runtime can contain other copies of the same file (e.g. the player's build folder can
			// contain the engine's files on Windows), so overwrite them.
			// (fs::copy only copies a directory's contents with `recursive`, or with no options at all.)
			constexpr auto binaryCopyOptions = fs::copy_options::recursive | fs::copy_options::overwrite_existing;
			for (const fs::path &dir : runtimeDirs)
			{
				TE_CORE_INFO(std::format("Export > Copying player and engine from {}...", dir.string()));
				if (Dir::tryCopy(dir, path, binaryCopyOptions)) return false;
			}

			// The Linux player must be executable. A runtime copied from Windows (or out of an archive) can lose
			// its permissions, so set them. (Windows only has a read-only permission, so this does nothing there.)
			if (platform == Export::Platform::LinuxX64)
			{
				const fs::path player = path / Export::playerFile(platform);
				std::error_code ec;
				fs::permissions(player, fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec, fs::perm_options::add, ec);
				if (ec)
				{
					TE_CORE_ERROR(std::format("Export > Couldn't make {} executable: {}", player.string(), ec.message()));
					return false;
				}
			}

			TE_CORE_INFO("Export > Copying assets...");
			fs::path proj = fs::current_path();
			if (Dir::tryCopy(proj / "assets", path / "assets", fs::copy_options::recursive)) return false;

			TE_CORE_INFO("Export > Copying core assets...");
			if (Dir::tryCopy(Res::getCoreAssetsPath(), path / "core-assets", fs::copy_options::recursive)) return false;

			return true;
		}
	}


	std::string_view Export::platformName(Platform platform)
	{
		switch (platform)
		{
		case Platform::WindowsX64: return "Windows x64";
		case Platform::LinuxX64: return "Linux x64";
		}
		return "Unknown";
	}


	std::string_view Export::platformId(Platform platform)
	{
		switch (platform)
		{
		case Platform::WindowsX64: return "win-x64";
		case Platform::LinuxX64: return "linux-x64";
		}
		return "unknown";
	}


	std::string_view Export::playerFile(Platform platform)
	{
		// The player is always the first runtime file
		return runtimeFiles(platform).front();
	}


	std::span<const std::string_view> Export::runtimeFiles(Platform platform)
	{
		switch (platform)
		{
		case Platform::WindowsX64: return WINDOWS_RUNTIME_FILES;
		case Platform::LinuxX64: return LINUX_RUNTIME_FILES;
		}
		return {};
	}


	fs::path Export::runtimeDir(Platform platform)
	{
		return Dir::getModuleDir(Dir::Module::Client) / "runtimes" / platformId(platform);
	}


	std::vector<std::string> Export::missingRuntimeFiles(Platform platform, std::span<const fs::path> dirs)
	{
		std::vector<std::string> missing;
		for (std::string_view file : runtimeFiles(platform))
		{
			const bool found = std::ranges::any_of(dirs, [file](const fs::path &dir)
			{
				std::error_code ec;
				return fs::is_regular_file(dir / file, ec);
			});
			if (!found) missing.emplace_back(file);
		}
		return missing;
	}


	bool Export::project(const Project &project, const fs::path &path, Platform platform, const fs::path &runtime)
	{
		const std::string_view name = platformName(platform);
		TE_CORE_INFO(std::format("Export > Exporting for {} to {}", name, path.string()));

		// Where the player and engine are copied from, in order (later folders overwrite earlier ones).
		// The host platform exports the engine's own build: the engine, then the player (for the current configuration).
		std::vector<fs::path> runtimeDirs;
		if (!runtime.empty()) runtimeDirs = { runtime };
		else if (platform == hostPlatform()) runtimeDirs = { TANK_ENGINEDIR, TANK_PLAYERDIR };
		else runtimeDirs = { runtimeDir(platform) };

		// Check everything before writing anything, so a failed export doesn't leave a partial one.
		std::error_code ec;
		for (const fs::path &dir : runtimeDirs)
		{
			if (!fs::is_directory(dir, ec))
			{
				if (runtime.empty() && platform == hostPlatform())
					TE_CORE_ERROR(std::format("Export > TankPlayer isn't built (expected it, and the engine, in {}).", dir.string()));
				else
					TE_CORE_ERROR(std::format("Export > The {} player runtime ({}) doesn't exist. Run package_runtime.py on {} to create one (see the README).", name, dir.string(), name));
				return false;
			}
		}

		const std::vector<std::string> missing = missingRuntimeFiles(platform, runtimeDirs);
		if (!missing.empty())
		{
			std::string dirs;
			for (const fs::path &dir : runtimeDirs) dirs += std::format("\n  {}", dir.string());
			std::string files;
			for (const std::string &file : missing) files += std::format("\n  {}", file);
			TE_CORE_ERROR(std::format("Export > The {} player runtime is incomplete. These folders:{}\nare missing:{}", name, dirs, files));
			return false;
		}

		if (!fs::is_directory(fs::current_path() / "assets", ec))
		{
			TE_CORE_ERROR(std::format("Export > The project has no assets folder (expected {}).", (fs::current_path() / "assets").string()));
			return false;
		}

		// The target directory must be empty (or not exist yet, in which case it's created)
		const bool created = !fs::exists(path, ec);
		if (!created && (!fs::is_directory(path, ec) || !fs::is_empty(path, ec)))
		{
			TE_CORE_ERROR(std::format("Export > The target directory ({}) was not empty.", path.string()));
			return false;
		}

		if (!copyExport(platform, runtimeDirs, path))
		{
			removeExport(path, created);
			TE_CORE_ERROR("Export > Failed.");
			return false;
		}

		TE_CORE_INFO("Export > Done.");
		return true;
	}
}
