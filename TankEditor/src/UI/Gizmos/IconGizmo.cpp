#include <algorithm>
#include <imgui.h>
#include <Components/Components.h>
#include <Components/Transform.h>
#include <Scene/GameEntity.h>
#include <Scene/SceneCamera.h>
#include <Texture.h>
#include <Vectors/Vec2.h>
#include <Transformations/Matrix.h>
#include <Transformations/Transformation.h>
#include "IconGizmo.h"


namespace
{
	/// @brief Width and height of the icon, in screen pixels.
	/// The icons are 32x32 pixel art, so a whole multiple of that keeps them sharp.
	constexpr float ICON_SIZE = 64.0f;
}


namespace Tank::Editor
{
	using namespace Vec2;


	const Texture *IconGizmo::getIconTexture(const GameEntity &entity)
	{
		Icon *icon = nullptr;
		if (entity.hasComponent<CameraComponent>()) icon = &m_cameraIcon;
		else if (entity.hasComponent<PointLightComponent>() || entity.hasComponent<DirectionalLightComponent>()) icon = &m_lightIcon;
		if (!icon) return nullptr;

		// Only try once, so a missing file doesn't log an error every frame.
		if (!icon->triedLoading)
		{
			icon->triedLoading = true;
			if (auto texture = Texture::fromFile(Res(icon->path, true).resolvePath(), "diffuse"))
				icon->texture = *texture;
		}

		return icon->texture.get();
	}


	void IconGizmo::draw(const GameEntity &entity, const SceneCamera &camera, ImVec2 imImageMin, ImVec2 imImageSize)
	{
		if (imImageSize.x <= 0.0f || imImageSize.y <= 0.0f) return;

		const Texture *texture = getIconTexture(entity);
		if (!texture) return;

		const glm::mat4 PV = camera.getProjection() * camera.getView();
		const glm::vec3 origin = glm::vec3(Matrix::modelToWorld(entity.transform())[3]);
		const glm::vec4 originClip = PV * glm::vec4(origin, 1.0f);

		// Don't draw the icon if the entity is behind the camera or out of the visible depth range.
		const float minClipW = std::max(camera.cullNear, 1e-3f);
		const float maxClipW = std::min(camera.cullFar, 1e4f);
		if (originClip.w < minClipW || originClip.w > maxClipW) return;

		const glm::vec2 centre = Matrix::clipToScreen(originClip, toGlm(imImageMin), toGlm(imImageSize));
		const glm::vec2 halfSize = glm::vec2(ICON_SIZE * 0.5f);

		ImDrawList *drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRect(imImageMin, ImVec2(imImageMin.x + imImageSize.x, imImageMin.y + imImageSize.y), true);
		// Textures are loaded flipped vertically (for OpenGL), so flip the UVs back.
		drawList->AddImage(
			(ImTextureID)(intptr_t)texture->getTexID(),
			toImGui(centre - halfSize), toImGui(centre + halfSize),
			ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f)
		);
		drawList->PopClipRect();
	}
}
