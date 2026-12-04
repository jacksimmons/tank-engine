#pragma once
#include <components/interfaces/MeshContainer.h>
#include <serialisation/Serialisation.h>
#include <Shader.h>


struct aiNode; struct aiScene; struct aiMesh;
struct aiMaterial;
namespace Tank
{
	class Mesh;
	class Texture;


	/// <summary>
	/// A class which can load 3D models using Assimp.
	/// </summary>
	struct TANK_API ModelComponent : public IMeshContainer
	{
	private:
		struct MeshData;

		Resource m_modelPath;
		unsigned m_cullFace;
		/// @brief Centre of the imported model's bounding box, in the asset's own space.
		/// Vertices are shifted by -m_centre on load, so the model's origin is its centre.
		glm::vec3 m_centre = glm::vec3(0.0f);

		void processNode(aiNode *node, const aiScene *scene, const glm::mat4 &parentTransform, std::vector<MeshData> &outMeshes);
		MeshData processMesh(aiMesh *mesh, const aiScene *scene, const glm::mat4 &transform);
	public:
		Shader shader;
		unsigned cullFace;

		ModelComponent(const Resource &modelPath = Res("models/backpack/backpack.obj", true));
		ModelComponent(const ModelComponent &model);
		~ModelComponent() = default;

		void setModelPath(const Resource &resource);
		const Resource &getModelPath() const { return m_modelPath; }

		const glm::vec3 &getCentre() const { return m_centre; }

		void process();
		
		std::vector<std::shared_ptr<Texture>> loadMaterialTextures(aiMaterial *mat, int assimpTextureType, std::string typeName);
	};
}
