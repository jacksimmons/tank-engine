#pragma once
#include <span>


namespace Tank
{
	class Project;
}

namespace Tank::Export
{
	/// @brief A platform that a project can be exported to.
	enum class Platform
	{
		WindowsX64,
		LinuxX64,
	};

	/// @brief Every platform that a project can be exported to.
	inline constexpr Platform PLATFORMS[] = { Platform::WindowsX64, Platform::LinuxX64 };

	/// @brief The platform the engine was built for (and is running on).
	constexpr Platform hostPlatform()
	{
#ifdef _WIN32
		return Platform::WindowsX64;
#else
		return Platform::LinuxX64;
#endif
	}

	/// @brief A platform's display name, e.g. "Windows x64".
	TANK_API std::string_view platformName(Platform);

	/// @brief A platform's identifier (its .NET runtime identifier), e.g. "win-x64".
	/// It names the platform's player runtime folder.
	TANK_API std::string_view platformId(Platform);

	/// @brief The file name of a platform's player executable, e.g. "TankPlayer.exe".
	TANK_API std::string_view playerFile(Platform);

	/// @brief The files that an exported player needs beside it on a platform (the player itself, the engine's
	/// shared library, and the libraries the engine bundles). Libraries that are installed system-wide (e.g. on Linux,
	/// GLFW and Assimp, from `apt-packages.txt`) aren't included.
	TANK_API std::span<const std::string_view> runtimeFiles(Platform);

	/// @brief The default player runtime folder of a platform: `runtimes/<platform id>`, beside the running
	/// executable (e.g. the editor).
	/// A player runtime holds the player and the engine, built on that platform: an export, without the assets.
	/// `package_runtime.py`, run on that platform after building TankPlayer, creates one.
	TANK_API fs::path runtimeDir(Platform);

	/// @brief The files of `runtimeFiles(platform)` which none of `dirs` contain.
	TANK_API std::vector<std::string> missingRuntimeFiles(Platform, std::span<const fs::path> dirs);

	/// @brief Exports a project to be playable as a standalone application on a platform.
	/// Copies the project's assets from the working directory (the project root).
	/// If the export fails, nothing is left in the target directory. Errors are logged.
	/// @param path The directory to export to: it must be empty, or not exist yet.
	/// @param platform The platform to export to.
	/// @param runtime The player runtime folder to export the player and engine from. If empty, the host platform
	/// exports the engine's own build (which requires TankPlayer to be built), and other platforms export from
	/// `runtimeDir(platform)`.
	/// @return Whether the export succeeded.
	TANK_API bool project(const Project &, const fs::path &path, Platform platform = hostPlatform(), const fs::path &runtime = {});
}
