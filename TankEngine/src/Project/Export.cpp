#include <regex>
#include <Log.h>
#include <FS/File.h>
#include <StringHelper.h>
#include <Project/Project.h>
#include <Serialisation/SceneSerialisation.h>
#include "Export.h"
#include <FS/Dir.h>


namespace Tank
{
	bool Export::project(const Project &project, const fs::path &path)
	{
		// TankPlayer (for the current configuration) must be built
		std::error_code ec;
		if (!fs::is_directory(TANK_PLAYERDIR, ec) || fs::is_empty(TANK_PLAYERDIR, ec))
		{
			TE_CORE_ERROR(std::format("Export > TankPlayer isn't built (expected it in {}).", TANK_PLAYERDIR));
			return false;
		}

		// The target directory must be empty (or not exist yet, in which case it's created)
		if (fs::exists(path, ec) && !fs::is_empty(path, ec))
		{
			TE_CORE_ERROR(std::format("Export > The target directory ({}) was not empty.", path.string()));
			return false;
		}

		// The player's build folder can hold copies of the engine's files too, so overwrite them.
		// (fs::copy only copies a directory's contents with `recursive`, or with no options at all.)
		constexpr auto binaryCopyOptions = fs::copy_options::recursive | fs::copy_options::overwrite_existing;
		TE_CORE_INFO("Export > Copying engine...");
		if (Dir::tryCopy(TANK_ENGINEDIR, path, binaryCopyOptions)) return false;

		TE_CORE_INFO("Export > Copying player...");
		if (Dir::tryCopy(TANK_PLAYERDIR, path, binaryCopyOptions)) return false;

		TE_CORE_INFO("Export > Copying assets...");
		fs::path proj = fs::current_path();
		if (Dir::tryCopy(proj / "assets", path / "assets", fs::copy_options::recursive)) return false;

		TE_CORE_INFO("Export > Copying core assets...");
		if (Dir::tryCopy(Res::getCoreAssetsPath(), path / "core-assets", fs::copy_options::recursive)) return false;

		TE_CORE_INFO("Export > Done.");
		return true;
	}
}
