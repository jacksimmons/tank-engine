#pragma once


namespace Tank
{
	class Project;
}

namespace Tank::Export
{
	/// @brief Exports a project to be playable as a standalone application.
	/// Requires TankPlayer to be built. Copies the project's assets from the working directory (the project root).
	/// @param path The directory to export to: it must be empty, or not exist yet.
	/// @return Whether the export succeeded. Errors are logged.
	TANK_API bool project(const Project &, const fs::path &);
}