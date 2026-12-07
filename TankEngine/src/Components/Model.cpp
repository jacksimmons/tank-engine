#include <format>
#include <limits>
#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/material.h>
#include <Scene/Scene.h>
#include <Mesh.h>
#include <Log.h>
#include <Texture.h>
#include <Shader.h>
#include "Model.h"
#include "Camera.h"
#include "Light.h"


namespace Tank
{
	ModelComponent::ModelComponent(const Resource &modelPath)
		: IMeshContainer(), shader(ShaderSources{})
	{
		setModelPath(modelPath);
		cullFace = GL_BACK;
	}


	ModelComponent::ModelComponent(const ModelComponent &other)
		: IMeshContainer(), shader(other.shader.getShaderSources())
	{
		setModelPath(other.m_modelPath);
		cullFace = other.cullFace;
	}


	void ModelComponent::setModelPath(const Resource &res)
	{
		m_meshes.clear();
		m_modelPath = res;
	}


	namespace
	{
		/// @brief Converts an assimp matrix (row-major) to a glm matrix (column-major).
		glm::mat4 toGlm(const aiMatrix4x4 &m)
		{
			return glm::transpose(glm::make_mat4(&m.a1));
		}
	}


	/// @brief Vertex data for a mesh.
	struct ModelComponent::MeshData
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned> indices;
		std::vector<std::shared_ptr<Texture>> textures;
	};


	void ModelComponent::process()
	{
		m_meshes.clear();
		m_centre = glm::vec3(0.0f);

		std::string modelPath = m_modelPath.resolvePathStr();

		// Replace all backslashes with forward slashes (for assimp)
		std::replace(modelPath.begin(), modelPath.end(), '\\', '/');

		Assimp::Importer importer;
		const aiScene *scene = importer.ReadFile(modelPath, aiProcess_Triangulate | aiProcess_FlipUVs);

		if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
		{
			TE_CORE_ERROR(std::format("ASSIMP: {}", importer.GetErrorString()));
			return;
		}

		std::vector<MeshData> meshData;
		processNode(scene->mRootNode, scene, glm::identity<glm::mat4>(), meshData);

		// Recentre the model about the centre of its bounding box.
		// This is so scaling and rotation happens about the model's visual centre,
		// not the model's origin.
		glm::vec3 min(std::numeric_limits<float>::max());
		glm::vec3 max(std::numeric_limits<float>::lowest());
		bool hasVertices = false;
		for (const MeshData &data : meshData)
		{
			for (const Vertex &vert : data.vertices)
			{
				min = glm::min(min, vert.position);
				max = glm::max(max, vert.position);
				hasVertices = true;
			}
		}
		if (hasVertices) m_centre = (min + max) * 0.5f;
		for (MeshData &data : meshData)
		{
			for (Vertex &vert : data.vertices)
			{
				vert.position -= m_centre;
			}
			m_meshes.push_back(std::make_unique<Mesh>(data.vertices, data.indices, data.textures));
		}
	}


	void ModelComponent::processNode(aiNode *node, const aiScene *scene, const glm::mat4 &parentTransform, std::vector<MeshData> &outMeshes)
	{
		// Node transforms are relative to the parent node.
		const glm::mat4 transform = parentTransform * toGlm(node->mTransformation);

		// Process all of node's meshes
		for (unsigned i = 0; i < node->mNumMeshes; i++)
		{
			aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
			outMeshes.push_back(processMesh(mesh, scene, transform));
		}

		// Recurse on child meshes
		for (unsigned i = 0; i < node->mNumChildren; i++)
		{
			processNode(node->mChildren[i], scene, transform, outMeshes);
		}
	}


	ModelComponent::MeshData ModelComponent::processMesh(aiMesh *mesh, const aiScene *scene, const glm::mat4 &transform)
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned> indices;
		std::vector<std::shared_ptr<Texture>> textures;

		const glm::mat3 normalMatrix = glm::inverseTranspose(glm::mat3(transform));

		// Vertices
		for (unsigned i = 0; i < mesh->mNumVertices; i++)
		{
			Vertex vert;
			const glm::vec3 position = { mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };
			const glm::vec3 normal = { mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };
			// Apply transform to the position and normal
			vert.position = glm::vec3(transform * glm::vec4(position, 1.0f));
			vert.normal = glm::normalize(normalMatrix * normal);

			// If mesh has tex coords
			if (mesh->mTextureCoords[0])
			{
				vert.texCoords = { mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y };
			}
			else
			{
				vert.texCoords = glm::vec2(0.0f, 0.0f);
			}

			vertices.push_back(vert);
		}

		// Indices
		for (unsigned i = 0; i < mesh->mNumFaces; i++)
		{
			aiFace face = mesh->mFaces[i];

			for (unsigned j = 0; j < face.mNumIndices; j++)
			{
				indices.push_back(face.mIndices[j]);
			}
		}

		// Materials
		if (mesh->mMaterialIndex >= 0)
		{
			shader.use();
			aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

			auto diffuse = loadMaterialTextures(material, aiTextureType_DIFFUSE, "diffuse");
			textures.insert(textures.end(), diffuse.begin(), diffuse.end());

			auto specular = loadMaterialTextures(material, aiTextureType_SPECULAR, "specular");
			textures.insert(textures.end(), specular.begin(), specular.end());
			shader.unuse();
		}

		return { std::move(vertices), std::move(indices), std::move(textures) };
	}


	std::vector<std::shared_ptr<Texture>> ModelComponent::loadMaterialTextures(aiMaterial *mat, int assimpTexType, std::string typeName)
	{
		aiTextureType type = (aiTextureType)assimpTexType;

		std::vector<std::shared_ptr<Texture>> textures;

		for (unsigned i = 0; i < mat->GetTextureCount(type); i++)
		{
			aiString str;
			mat->GetTexture(type, i, &str);
			bool skipLoading = false;

			// See if texture with same path has already been loaded. If it has, copy existing version.
			std::vector<std::shared_ptr<Texture>> loadedTextures = Texture::getLoadedTextures();
			for (unsigned j = 0; j < loadedTextures.size(); j++)
			{
				std::shared_ptr<Texture> loadedTex = loadedTextures[j];
				if (loadedTex->getPath().filename() == str.C_Str())
				{
					textures.push_back(loadedTex);
					skipLoading = true;
					break;
				}
			}

			if (!skipLoading)
			{
				TE_CORE_INFO(m_modelPath.resolvePathStr());
				fs::path texturePath = m_modelPath.resolvePath().parent_path() / str.C_Str();
				auto tex = Texture::fromFile(texturePath, typeName);

				if (tex.has_value())
				{
					std::shared_ptr<Texture> val = tex.value();
					textures.push_back(val);
					Texture::addLoadedTexture(val);
				}
				else
				{
					TE_CORE_ERROR(std::format("Unable to load texture {}", texturePath.string()));
				}
			}
		}

		return textures;
	}
}
