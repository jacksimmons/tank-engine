#include <algorithm>
#include <imgui.h>
#include <Static/Time.h>
#include "Assets.h"


namespace Tank::Editor
{
	const WindowOpts ASSETS_WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		true,
		false
	};


	/// @brief Whether the file at `path` is an asset. For now, only scripts are assets.
	static bool isAsset(const fs::path &path)
	{
		const fs::path ext = path.extension();
		return ext == ".cs" || ext == ".lua";
	}


	/// @brief Returns the folders and asset files directly inside the folder at `path`,
	/// sorted by path, in (path, isDir) pairs.
	/// Returns nothing if the folder can't be read.
	static std::vector<std::pair<fs::path, bool>> scanDir(const fs::path &path)
	{
		std::vector<std::pair<fs::path, bool>> entries;

		std::error_code ec;
		for (const auto &entry : fs::directory_iterator(path, ec))
		{
			std::error_code typeEc;
			// Add directories and assets to `entries`.
			if (entry.is_directory(typeEc)) entries.emplace_back(entry.path(), true);
			else if (entry.is_regular_file(typeEc) && isAsset(entry.path())) entries.emplace_back(entry.path(), false);
		}

		std::sort(entries.begin(), entries.end());
		return entries;
	}


	Assets::Assets(entt::entity handle, Scene *scene)
		: Window(handle, scene, ASSETS_WINDOW_OPTS)
	{
		rescan();
	}


	void Assets::rescan()
	{
		// Fills `dir` from the folder at `path`. Returns false if there were no assets in it.
		auto fill = [](auto &self, AssetDir &dir, const fs::path &path) -> bool
		{
			for (const auto &[entryPath, isDir] : scanDir(path))
			{
				const std::string name = entryPath.filename().string();
				if (isDir)
				{
					AssetDir subdir { name };
					// If `subdir` yields any asset-containing directories, or asset files
					// (calculated by recursing with `subdir` passed in), add it as a valid
					// dir to `dirs`.
					if (self(self, subdir, entryPath))
					{
						dir.dirs.push_back(std::move(subdir));
					}
				}
				else
				{
					// Add any found valid assets to `files`, as paths relative to the assets folder.
					dir.files.push_back({ name, entryPath.lexically_relative("assets").generic_string() });
				}
			}

			return !dir.dirs.empty() || !dir.files.empty();
		};

		// The project's root folder is the cwd.
		m_root = AssetDir { "assets" };
		fill(fill, m_root, "assets");
		m_rescanTimer = 0;
	}


	void Assets::drawDir(const AssetDir &dir) const
	{
		for (const AssetDir &sub : dir.dirs)
		{
			if (ImGui::TreeNodeEx(sub.name.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth))
			{
				drawDir(sub);
				ImGui::TreePop();
			}
		}

		for (const AssetFile &file : dir.files)
		{
			ImGui::TreeNodeEx(
				file.name.c_str(),
				ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth
			);
			ImGui::SetItemTooltip("%s", file.resPath.c_str());

			// All assets are scripts for now, so every file can be dragged onto the Inspector.
			if (ImGui::BeginDragDropSource())
			{
				ImGui::SetDragDropPayload(SCRIPT_ASSET_PAYLOAD_TYPE, file.resPath.c_str(), file.resPath.size() + 1);
				ImGui::TextUnformatted(file.name.c_str());
				ImGui::EndDragDropSource();
			}
		}
	}


	void Assets::drawPanel()
	{
		m_rescanTimer += Time::getFrameDelta();
		if (m_rescanTimer >= RESCAN_INTERVAL) rescan();

		if (m_root.dirs.empty() && m_root.files.empty())
		{
			ImGui::TextDisabled("No assets found under assets/.");
			return;
		}

		drawDir(m_root);
	}
}
