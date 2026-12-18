#pragma once
#include <vector>


namespace Tank
{
	struct TransformComponent;
	struct SpriteComponent;
	class Shader;
	class Mesh;
	class SceneCamera;


	class Renderer2D
	{
	public:
		/// @brief One sprite to draw in a sprite pass.
		struct SpriteDraw
		{
			TransformComponent *transform;
			const SpriteComponent *sprite;
		};

		/// @brief Draws every sprite in `sprites`, from the farthest from `camera` to the nearest.
		/// Sprites are blended in that order, and don't write to the depth buffer, so sprites at the same
		/// depth are drawn in the order given, rather than z-fighting. They are still depth tested, so
		/// sprites behind models are hidden.
		static void drawSprites(std::vector<SpriteDraw> &sprites, const SceneCamera &camera);
		static void drawSprite(TransformComponent &transform, const SpriteComponent &sprite, const SceneCamera &camera);
	};
}
