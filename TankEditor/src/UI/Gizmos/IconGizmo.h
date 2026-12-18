#pragma once
#include <imgui.h>


namespace Tank
{
	class GameEntity;
	class SceneCamera;
	class Texture;
}
namespace Tank::Editor
{
	/// @brief Draws an icon over an entity that has no visible body of its own (a camera or a light), so it can be found
	/// in the scene. The icon is drawn in screen space, centred on the entity's origin, so it stays the same size on
	/// screen at any distance.
	class IconGizmo
	{
	private:
		/// @brief An icon texture, loaded the first time it's needed (loading needs the OpenGL context).
		struct Icon
		{
			const char *path;
			std::shared_ptr<Texture> texture;
			bool triedLoading = false;
		};

		// Icons which use shared textures. These must be member variables, so they are destroyed with SceneView,
		// and not after ImGui (as would be the case if they were static).
		Icon m_cameraIcon = { "textures/gizmo/camera.png" };
		Icon m_lightIcon = { "textures/gizmo/dir_light.png" };

		/// @brief Returns the icon for `entity`, or nullptr if it doesn't have one (or it couldn't be loaded).
		const Texture *getIconTexture(const GameEntity &entity);
	public:
		/// @brief Draws the icon for `entity`, if it has one. Call after drawing the scene image, in the same window.
		/// @param camera The camera the scene image was rendered with.
		/// @param imageMin Screen position of the image's top-left corner.
		/// @param imageSize Size of the image on screen.
		void draw(const GameEntity &entity, const SceneCamera &camera, ImVec2 imageMin, ImVec2 imageSize);
	};
}
