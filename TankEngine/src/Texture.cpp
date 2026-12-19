#include <glad/glad.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <Log.h>
#include <Texture.h>
#include <Components/Model.h>


namespace Tank
{
	unsigned Texture::s_numTextures = 0;
	std::vector<std::weak_ptr<Texture>> Texture::s_loadedTextures;


	Texture::Texture(GLuint texID, GLenum texTarget, const std::string &texType, const fs::path &path) :
		m_texID(texID), m_texTarget(texTarget), m_texType(texType), m_path(path)
	{
		s_numTextures++;
	}


	Texture::~Texture()
	{
		GLuint id = getTexID();
		glDeleteTextures(1, &id);

		s_numTextures--;
	}


	void Texture::initSTBI()
	{
		stbi_set_flip_vertically_on_load(1);
	}


	std::optional<std::shared_ptr<Texture>> Texture::fromFile(const fs::path &path, const std::string &texType)
	{
		//GLint maxTextureUnits;
		//glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxTextureUnits);
		//if (s_numTextures >= (GLuint)maxTextureUnits)
		//{
		//	TE_CORE_ERROR("Max texture units surpassed.");
		//	return {};
		//}

		initSTBI();

		int w, h, numChannels;
		unsigned char *data = stbi_load(path.string().c_str(), &w, &h, &numChannels, 0); // +stbi1

		if (!data)
		{
			TE_CORE_ERROR("Failed to load texture from image. File:");
			TE_CORE_ERROR(path.string());
			stbi_image_free(data); // -stbi1
			return {};
		}

		GLuint texID;
		glGenTextures(1, &texID);
		glBindTexture(GL_TEXTURE_2D, texID);

		GLenum mode = GL_RGBA;
		if (numChannels == 1) mode = GL_RED;
		else if (numChannels == 3) mode = GL_RGB;
		else if (numChannels == 4) mode = GL_RGBA;
		glTexImage2D(GL_TEXTURE_2D, 0, mode, w, h, 0, mode, GL_UNSIGNED_BYTE, data);

		stbi_image_free(data); // -stbi1
		glGenerateMipmap(GL_TEXTURE_2D);

		// Textures
		float borderColour[] = { 0.0f, 1.0f, 0.0f, 1.0f };
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColour);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		TE_CORE_INFO(std::format("Added GL_TEXTURE_2D texture {} with ID {}.", path.filename().string(), texID));

		auto tex = std::shared_ptr<Texture>(new Texture(texID, GL_TEXTURE_2D, texType, path));
		tex->m_width = w;
		tex->m_height = h;
		tex->m_numChannels = numChannels;
		tex->m_depth = 1;
		return tex;
	}


	std::optional<std::shared_ptr<Texture>> Texture::cubeMapFromFile(const std::array<Resource, 6> &paths, const std::string &texType)
	{
		//GLint maxTextureUnits;
		//glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxTextureUnits);
		//if (s_numTextures >= (GLuint)maxTextureUnits) return {};

		initSTBI();

		GLuint texID;
		glGenTextures(1, &texID);
		glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
		int w = 0, h = 0;
		for (int i = 0; i < 6; i++)
		{
			int numChannels;
			unsigned char *data = stbi_load(paths[i].resolvePathStr().c_str(), &w, &h, &numChannels, 0); // +stbi1

			if (!data)
			{
				TE_CORE_ERROR(std::format("CubeMap > Failed to load texture from image: {}", paths[i].resolvePathStr()));
				stbi_image_free(data); // -stbi1
				return {};
			}


			GLenum mode = GL_RGBA;
			if (numChannels == 1) mode = GL_RED;
			else if (numChannels == 3) mode = GL_RGB;
			else if (numChannels == 4) mode = GL_RGBA;
			glTexImage2D(
				GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
				0, GL_RGB, w, h, 0, mode, GL_UNSIGNED_BYTE, data
			);
			stbi_image_free(data); // -stbi1
		}

		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

		TE_CORE_INFO(std::format("Added GL_TEXTURE_CUBE_MAP texture (first: {}) with ID {}", paths[0].resolvePathStr(), texID));

		auto tex = std::shared_ptr<Texture>(new Texture(texID, GL_TEXTURE_CUBE_MAP, texType, paths[0].resolvePath()));
		// All faces must be the same size. Each is stored as GL_RGB, whatever the image's channels.
		tex->m_width = w;
		tex->m_height = h;
		tex->m_numChannels = 3;
		tex->m_depth = 6;
		return tex;
	}


	std::size_t Texture::estimateGpuBytes() const noexcept
	{
		std::size_t w = std::max(m_width, 0), h = std::max(m_height, 0);
		const std::size_t texelBytes = (std::size_t)std::max(m_numChannels, 0) * std::max(m_depth, 0);

		// Cube maps are created without mipmaps; 2D textures have a full mip chain (glGenerateMipmap).
		if (m_texTarget != GL_TEXTURE_2D) return w * h * texelBytes;

		std::size_t total = 0;
		// Add the original, and all mipmaps, to the total bytes.
		while (w > 0 && h > 0)
		{
			total += w * h * texelBytes;
			if (w == 1 && h == 1) break;
			w = std::max<std::size_t>(w / 2, 1);
			h = std::max<std::size_t>(h / 2, 1);
		}
		return total;
	}


	void Texture::touchLoadedTextures()
	{
		std::vector<size_t> toRemoveIndices;

		// Vector resizing occurs in this loop; continuously check we are in vector bounds.
		size_t index = 0;
		while (index < s_loadedTextures.size())
		{
			if (s_loadedTextures[index].expired()) s_loadedTextures.erase(s_loadedTextures.begin() + index);
			else index++;
		}
	}


	std::vector<std::shared_ptr<Texture>> Texture::getLoadedTextures()
	{
		touchLoadedTextures();

		std::vector<std::shared_ptr<Texture>> textures;
		textures.resize(s_loadedTextures.size());
		std::transform(
			s_loadedTextures.begin(),
			s_loadedTextures.end(),
			textures.begin(),
			[](std::weak_ptr<Texture> tex) { return tex.lock(); }
		);
		return textures;
	}


	void Texture::addLoadedTexture(std::weak_ptr<Texture> texture)
	{
		s_loadedTextures.push_back(texture);
	}
}
