#pragma once
#include <optional>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>
#include "Log.h"
#include "FS/File.h"
#include "ShaderSource.h"
namespace fs = std::filesystem;


namespace Tank
{
	/// <summary>
	/// A Shader represents a shader program in OpenGL.
	/// Consists of all parts of the rendering pipeline.
	/// </summary>
	class TANK_API Shader
	{
	public:
		static json serialise(const Shader &shader);
	private:
		unsigned m_id;
		ShaderSources m_sources;

		int getLoc(const std::string &name) const;

	public:
		/// <summary>
		/// Creates a new GL program from the given sources.
		/// The Shader owns the program, and deletes it when destroyed.
		/// 
		/// Explicit stops a shader from being implicitly constructed,
		/// e.g. sprite.shader = sprite.shader.getShaderSources();
		/// </summary
		explicit Shader(const ShaderSources &sources);

		// Move-only: A copy would result in a shared GL program, which would be weird.
		// Any move-constructed shader has program ID 0 (No program).
		Shader(const Shader &) = delete;
		Shader &operator=(const Shader &) = delete;
		Shader(Shader &&other) noexcept;
		Shader &operator=(Shader &&other) noexcept;
		~Shader();


		static bool attachShader(unsigned programID, ShaderSource &source);
		static bool readShaderFile(const fs::path &shaderPath, std::string &shaderContents, const std::string &shaderType);
		static std::optional<unsigned> compileShader(const std::string &shaderContents, unsigned shaderType, const std::string &shaderTypeStr);


		void use() const;
		void unuse() const;
		unsigned getID() const noexcept { return m_id; };

		const ShaderSources &getShaderSources() const noexcept { return m_sources; }

		void setInt(const std::string &name, int value) const;
		void setFloat(const std::string &name, float value) const;
		void setVec3(const std::string &name, const glm::vec3 &value) const;
		void setVec4(const std::string &name, const glm::vec4 &value) const;
		void setMat3(const std::string &name, const glm::mat3 &value) const;
		void setMat4(const std::string &name, const glm::mat4 &value) const;
	};
}