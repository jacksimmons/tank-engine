namespace Tank::Editor
{
	class Inspector
	{
	private:
		static std::string drawShaderSource(const std::string &sourceName, const ShaderSource &source, bool readFile, std::unordered_map<std::string, std::string> &sourceContents);
	public:
		static void drawShader(const Shader &shader, std::function<void(Shader)> onModified);
	};
}