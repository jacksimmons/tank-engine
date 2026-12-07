#include "Ray.h"


namespace Tank::Ray
{
	void intoScreen(const glm::mat4 &invPV, const glm::vec2 &screen, const glm::vec2 &screenMin, const glm::vec2 &screenSize, glm::vec3 &outOrigin, glm::vec3 &outDir)
	{
		// Position within the screen, from (0, 0) at the top-left to (1, 1) at the bottom-right.
		// NDC y points up, but screen y points down, so y is flipped.
		const glm::vec2 fraction = (screen - screenMin) / screenSize;

		// Normalised device coordinates, from (-1, -1) at the bottom-left to (1, 1) at the top-right.
		const glm::vec2 ndc = {
			(fraction.x * 2.0f) - 1.0f,
			1.0f - (fraction.y * 2.0f)
		};

		// Unproject the points on the near and far planes.
		const glm::vec4 nearPoint = invPV * glm::vec4(ndc, -1.0f, 1.0f);
		const glm::vec4 farPoint = invPV * glm::vec4(ndc, 1.0f, 1.0f);
		outOrigin = glm::vec3(nearPoint) / nearPoint.w;
		outDir = glm::normalize(glm::vec3(farPoint) / farPoint.w - outOrigin);
	}
}