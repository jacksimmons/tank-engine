#pragma once
#include <optional>
#include "UI/Window.h"


namespace Tank::Editor
{
	/// @brief The kinds of file the editor treats as assets.
	enum class AssetType
	{
		/// @brief A C# (.cs) or Lua (.lua) script, which can be attached to an entity.
		Script,
		/// @brief A PNG (.png) image, which can be used as a sprite's texture.
		Texture
	};


	/// @brief The ImGui drag-drop payload types for an asset dragged from the Assets window.
	/// The payload is the asset's encoded Res path (relative to `assets`), as a null-terminated string.
	inline constexpr const char *SCRIPT_ASSET_PAYLOAD_TYPE = "ASSET_SCRIPT";
	inline constexpr const char *TEXTURE_ASSET_PAYLOAD_TYPE = "ASSET_TEXTURE";


	/// @brief Draws a box (filling the available width) that accepts assets of type `type`
	/// via drag and drop from the Assets window.
	/// @return The path of the asset dropped onto the box this frame, if any.
	std::optional<Res> assetDropZone(AssetType type);


	/// @brief Lists the project's asset files and directories containing them.
	/// Assets are the files under the `assets` folder that the editor treats as assets,
	/// in a tree mirroring the folder structure.
	/// They can be dragged and dropped into the Inspector, onto a drop zone (see assetDropZone)
	/// for their AssetType.
	class Assets final : public Window
	{
		friend class EditorApp;
		friend class ProjectMenuBar_;
		friend class EditorScene;

	private:
		/// @brief An asset file under `assets`.
		struct AssetFile
		{
			std::string name;
			/// @brief The file's path relative to `assets` (with `/` separators), as a Resource expects.
			std::string resPath;
			AssetType type;
		};

		/// @brief A folder under `assets`, holding only the assets (and folders containing assets) within it.
		struct AssetDir
		{
			std::string name;
			std::vector<AssetDir> dirs;
			std::vector<AssetFile> files;
		};

		/// @brief How often (in seconds) the `assets` folder is rescanned, so changes made outside the editor appear.
		static constexpr float RESCAN_INTERVAL = 1.0f;

		AssetDir m_root;
		float m_rescanTimer = 0;

		/// @brief Rebuilds the asset tree from the `assets` folder.
		void rescan();
		/// @brief Draws the folders and files in `dir`, as tree nodes and leaves respectively.
		/// Files are drag-drop sources, with the payload type set based on their AssetType.
		/// (See *_ASSET_PAYLOAD_TYPE)
		void drawDir(const AssetDir &dir) const;

		Assets(entt::entity handle, Scene *scene);
	public:
		virtual void drawPanel() override;
	};
}
