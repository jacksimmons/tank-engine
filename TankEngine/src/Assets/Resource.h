#pragma once


namespace Tank
{
	class TANK_API Resource final
	{
	private:
		static std::string s_engineToken;

		/// <summary>
		/// Path of the resource (relative to engine/project root).
		/// </summary>
		fs::path m_path;

		/// <summary>
		/// If `true`, then we use engine_path / m_path (and need to copy it over if it's Engine during export).
		/// If `false`, then we use project_path / m_path.
		/// </summary>
		bool m_inEngine;
	public:
		/// <summary>
		/// The engine's core-assets folder, which is bundled into the executable dir.
		/// </summary>
		static const fs::path &getCoreAssetsPath();

		static std::string encode(const Resource &decoded);
		static Resource decode(const std::string &encoded);

		Resource(const fs::path &path = "", bool inEngine = false);
		bool operator==(const Resource &other) const
		{
			return Resource::encode(*this) == Resource::encode(other);
		}
		std::string encode() const { return Resource::encode(*this); }

		fs::path resolvePath() const;
		std::string resolvePathStr() const;
	};

	typedef Resource Res;
}