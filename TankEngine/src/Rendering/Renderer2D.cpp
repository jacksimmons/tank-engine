#include <algorithm>
#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>
#include <Scene/Scene.h>
#include <Scene/SceneCamera.h>
#include <Components/Sprite.h>
#include <Components/Light.h>
#include <Transformations/MatrixTransformations.h>
#include <Texture.h>
#include <Shader.h>
#include <Mesh.h>
#include "Renderer2D.h"
#include "Renderer.h"


namespace Tank
{
	void Renderer2D::drawSprites(std::vector<SpriteDraw> &sprites, const SceneCamera &camera)
	{
		if (sprites.empty()) return;

		// Sort by view-space depth. The camera looks down -z, so the farthest sprite has the lowest z.
		// A stable sort keeps sprites at the same depth in the order given, so their order doesn't
		// change from frame to frame.
		std::vector<std::pair<float, SpriteDraw>> sorted;
		sorted.reserve(sprites.size());
		for (const SpriteDraw &draw : sprites)
		{
			// View pos = View matrix * ModelToWorld matrix * Origin (Model Space)
			const glm::vec4 viewPos = camera.m_view * Matrix::modelToWorld(*draw.transform) * glm::vec4(0, 0, 0, 1);
			sorted.emplace_back(viewPos.z, draw);
		}
		// Sort by z depth, furthest items come first (so lowest z).
		std::stable_sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.first < b.first; });

		// Depth test against what has been drawn (e.g. models), but don't write depth:
		// each sprite is drawn over the sprites behind it, so sprites at the same depth don't z-fight.
		GLboolean depthMask;
		glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask); // GL_DEPTH_WRITEMASK - whether writing is enabled for z buffer.
		glDepthMask(GL_FALSE); // Set depth mask to false, we will revert this to `depthMask` later.

		// Draw in sorted order
		for (const auto &[depth, draw] : sorted)
		{
			drawSprite(*draw.transform, *draw.sprite, camera);
		}

		glDepthMask(depthMask); // Revert to `depthMask`.
	}


	void Renderer2D::drawSprite(TransformComponent &transform, const SpriteComponent &sprite, const SceneCamera &camera)
	{
		Renderer::beginEditorOutline(sprite);

		const Shader &shader = sprite.shader;
		shader.use();

		shader.setVec3("tex_scale", glm::vec3{ 1, 1, 1 });
		shader.setFloat("material.Ns", 32.0f);

		auto cam = Scene::s_activeScene->activeCamera;
		auto P = camera.m_projection;
		auto V = camera.m_view;
		auto M = Matrix::modelToWorld(transform);
		auto VM = V * M;

		shader.setMat4("PVM", P * VM);
		shader.setMat4("VM", VM);
		shader.setMat4("V", V);
		shader.setMat4("VM_it", glm::inverseTranspose(VM));

		for (unsigned i = 0; i < sprite.getMeshes().size(); i++)
		{
			Renderer::drawMesh(shader, *sprite.getMeshes()[i]);
		}

		shader.unuse();

		Renderer::endEditorOutline(transform, sprite, camera);
	}
}
