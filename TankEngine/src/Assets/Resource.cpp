#include <Log.h>
#include <FS/Dir.h>
#include "Resource.h"


namespace Tank
{
	std::string Resource::s_engineToken = "{engine}";


	const fs::path &Resource::getCoreAssetsPath()
	{
		// Find the core-assets path, relative to the executable.
		// static so it only resolves on the first call.
		static const fs::path coreAssetsPath = []
		{
			fs::path p = Dir::getModuleDir(Dir::Module::Client) / "core-assets";

			std::error_code ec;
			if (!fs::is_directory(p, ec))
			{
				TE_CORE_ERROR(std::format("core-assets not found at {}", p.string()));
			}

			return p;
		}();
		return coreAssetsPath;
	}

	
	std::string Resource::encode(const Resource &res)
	{
		// Use `/` separators on every OS, so scenes saved on Windows load on Linux.
		return (res.m_inEngine ? s_engineToken : "") + res.m_path.generic_string();
	}


	Resource Resource::decode(const std::string &encoded)
	{
		bool inEngine = false;
		std::string path = encoded;
		if (encoded.contains(s_engineToken))
		{
			path.erase(encoded.find(s_engineToken), s_engineToken.size());
			inEngine = true;
		}

		return Resource(path, inEngine);
	}


	Resource::Resource(const fs::path &path, bool inEngine)
		: m_path(path), m_inEngine(inEngine) {}


	fs::path Resource::resolvePath() const
	{
		if (m_inEngine)
		{
			// Takes the resource from the engine itself
			return getCoreAssetsPath() / m_path;
		}
		else
		{
			// Expects cwd to be project root
			return "assets" / m_path;
		}
	}


	std::string Resource::resolvePathStr() const
	{
		return resolvePath().string();
	}
}