#include <doctest/doctest.h>
#include <glad/glad.h>
#include <ShaderSource.h>


namespace
{
	using namespace Tank;


	json serialisedSources(const std::string &geom)
	{
		json j;
		j["vert"] = "{engine}shaders/shader.vert";
		j["frag"] = "{engine}shaders/shader.frag";
		j["geom"] = geom;
		return j;
	}
}


TEST_SUITE("ShaderSources")
{
	TEST_CASE("Sets each ShaderSource stage based on parameter order, regardless of how it was constructed")
	{
		// ShaderSource(const Resource &) defaults to GL_VERTEX_SHADER for every source.
		ShaderSources sources = { { Res("a.vert", true) }, { Res("a.frag", true) }, {} };

		CHECK(sources.vertex.glType == GL_VERTEX_SHADER);
		CHECK(sources.fragment.glType == GL_FRAGMENT_SHADER);
		CHECK(sources.geometry.glType == GL_GEOMETRY_SHADER);
		CHECK(sources.vertex.enabled);
		CHECK(sources.fragment.enabled);
		CHECK_FALSE(sources.geometry.enabled);
	}

	TEST_CASE("Deserialising sets geometry shader's enabled property based on whether it has a path")
	{
		CHECK_FALSE(ShaderSources::deserialise(serialisedSources("")).geometry.enabled);
		CHECK(ShaderSources::deserialise(serialisedSources("{engine}shaders/a.geom")).geometry.enabled);
	}
}
