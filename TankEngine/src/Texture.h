#pragma once


namespace Tank
{
	class TANK_API Texture
	{
	private:
		// Non-owning reference to all loaded textures. Once all owners of a texture are
		// destroyed, the corresponding entry in this vector becomes invalid.
		static std::vector<std::weak_ptr<Texture>> s_loadedTextures;

		static unsigned s_numTextures;
		unsigned m_texID; // OpenGL's internal value for this texture
		unsigned m_texTarget; // GL_TEXTURE_2D or GL_TEXTURE_CUBE_MAP
		std::string m_texType; // material.{diffuse | specular}
		fs::path m_path;
		int m_width = 0;
		int m_height = 0;
		int m_numChannels = 0; // Channels per texel stored on the GPU
		int m_depth = 0; // Number of layers (1 for 2D textures, 6 for cube maps)

		// No reason to expose this constructor. Textures must be built using the factories below
		Texture(unsigned texID, unsigned texTarget, const std::string &uniformName, const fs::path &path);
	public:
		/// <summary>
		/// Checks all entries in loadedTextures for nullptr references, and removes any.
		/// Only needed when retrieving data (getLoadedTextures).
		/// </summary>
		static void touchLoadedTextures();
		static std::vector<std::shared_ptr<Texture>> getLoadedTextures();
		static void addLoadedTexture(std::weak_ptr<Texture> texture);

		~Texture();

		int width() const noexcept { return m_width; }
		int height() const noexcept { return m_height; }
		int numChannels() const noexcept { return m_numChannels; }
		int depth() const noexcept { return m_depth; }

		/// @brief Estimated bytes of GPU memory used by this texture's texels (all layers and mip levels,
		/// assuming 8 bits per channel). Drivers may pad or compress textures, so the true size can differ.
		std::size_t estimateGpuBytes() const noexcept;

		unsigned getTexID() const noexcept { return m_texID; };
		unsigned getTexTarget() const noexcept { return m_texTarget; }
		const std::string &getTexType() const { return m_texType; }
		const fs::path &getPath() const { return m_path; }
		static unsigned getTexCount() { return s_numTextures; };

		static void initSTBI();
		static std::optional<std::shared_ptr<Texture>> fromFile(const fs::path &path, const std::string &texType);
		static std::optional<std::shared_ptr<Texture>> cubeMapFromFile(const std::array<Resource, 6> &paths, const std::string &texType);
	};
}