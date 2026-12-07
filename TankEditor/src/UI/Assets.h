#pragma once
#include "UI/Window.h"


namespace Tank::Editor
{
	/// @brief The ImGui drag-drop payload type for a script asset dragged from the Assets window.
	/// The payload is the script's encoded Res path (relative to `assets`), as a null-terminated string.
	inline constexpr const char *SCRIPT_ASSET_PAYLOAD_TYPE = "ASSET_SCRIPT";


	/// @brief Lists the project's asset files and directories containing them.
	/// Assets are the files under the `assets` folder that the editor treats as assets,
	/// in a tree mirroring the folder structure.
	/// They can be dragged and dropped into the Inspector to attach them to an entity.
	/// For now, only scripts (.cs and .lua) are assets.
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
		/// Files are drag-drop sources (see SCRIPT_ASSET_PAYLOAD_TYPE).
		void drawDir(const AssetDir &dir) const;

		Assets(entt::entity handle, Scene *scene);
	public:
		virtual void drawPanel() override;
	};
}
