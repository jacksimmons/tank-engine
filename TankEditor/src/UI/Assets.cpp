#include <algorithm>
#include <imgui.h>
#include <imgui_internal.h>
#include <Colours.h>
#include <Static/Time.h>
#include "Assets.h"


namespace Tank::Editor
{
	const WindowOpts ASSETS_WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		true,
		false
	};


	/// @brief Returns the type of asset the file at `path` is, or nothing if it isn't an asset.
	static std::optional<AssetType> getAssetType(const fs::path &path)
	{
		const fs::path ext = path.extension();
		if (ext == ".cs" || ext == ".lua") return AssetType::Script;
		if (ext == ".png") return AssetType::Texture;
		return std::nullopt;
	}


	/// @brief Returns the drag-drop payload type that assets of type `type` are dragged with.
	static const char *getPayloadType(AssetType type)
	{
		switch (type)
		{
		case AssetType::Script: return SCRIPT_ASSET_PAYLOAD_TYPE;
		case AssetType::Texture: return TEXTURE_ASSET_PAYLOAD_TYPE;
		}
		return "";
	}


	/// @brief Returns the hint shown in a drop zone for assets of type `type`.
	static const char *getDropHint(AssetType type)
	{
		switch (type)
		{
		case AssetType::Script: return "Drop a script here from Assets";
		case AssetType::Texture: return "Drop a texture here from Assets";
		}
		return "";
	}


	std::optional<Res> assetDropZone(AssetType type)
	{
		const char *payloadType = getPayloadType(type);

		// Each drop zone's ID comes from its payload type, so different types of zone don't clash.
		const ImVec2 size(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() * 1.5f);
		ImGui::PushID(payloadType);
		ImGui::InvisibleButton("##Asset_Drop_Zone", size);
		ImGui::PopID();
		const ImVec2 min = ImGui::GetItemRectMin();
		const ImVec2 max = ImGui::GetItemRectMax();

		// Outline the box, with its hint text centred within it.
		ImDrawList *drawList = ImGui::GetWindowDrawList();
		drawList->AddRect(min, max, Colour::DISABLED, ImGui::GetStyle().FrameRounding);

		// The hint is kept inside the box's padding.
		// if it's too wide to fit, it is truncated with an ellipsis.
		const char *hint = getDropHint(type);
		const ImVec2 hintSize = ImGui::CalcTextSize(hint);
		const float padding = ImGui::GetStyle().FramePadding.x;
		const float innerMinX = min.x + padding;
		const float innerMaxX = std::max(innerMinX, max.x - padding);
		const float hintX = std::max(innerMinX, min.x + (size.x - hintSize.x) / 2);
		const float hintY = min.y + (size.y - hintSize.y) / 2;

		ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)Colour::DISABLED);
		ImGui::RenderTextEllipsis(
			drawList,
			ImVec2(hintX, hintY), ImVec2(innerMaxX, hintY + hintSize.y),
			innerMaxX, innerMaxX,
			hint, nullptr, &hintSize
		);
		ImGui::PopStyleColor();

		std::optional<Res> dropped = std::nullopt;
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload *p = ImGui::AcceptDragDropPayload(payloadType))
			{
				dropped = Res::decode((const char *)p->Data);
			}
			ImGui::EndDragDropTarget();
		}

		return dropped;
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
			else if (entry.is_regular_file(typeEc) && getAssetType(entry.path()).has_value()) entries.emplace_back(entry.path(), false);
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
					dir.files.push_back({
						name,
						entryPath.lexically_relative("assets").generic_string(),
						// `scanDir` only returns asset files, so it's safe to use .value() here.
						getAssetType(entryPath).value()
					});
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

			// Every asset type can be dragged onto the Inspector, but only drop zones matching its type accept it.
			if (ImGui::BeginDragDropSource())
			{
				ImGui::SetDragDropPayload(getPayloadType(file.type), file.resPath.c_str(), file.resPath.size() + 1);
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
