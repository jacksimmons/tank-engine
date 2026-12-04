#version 430 core
#define MAX_TEXTURES 16
struct Material
{
    sampler2D[MAX_TEXTURES] diffuse;
    sampler2D[MAX_TEXTURES] specular;
    float Ns;
};

// Light structs, in std430 layout.
// Must match the light structs in TankEngine/src/rendering/Lighting.cpp.
// A vec3 is aligned to 16 bytes in std430, so each vec3 is followed by 4 bytes of padding.
struct DirLight
{
    vec3 Ia; float pad0;
    vec3 Id; float pad1;
    vec3 Is; float pad2;

    vec3 dir; float pad3; // World-space direction the light travels in
};

struct PointLight
{
    vec3 Ia; float pad0;
    vec3 Id; float pad1;
    vec3 Is; float pad2;

    vec3 pos; float pad3; // World-space position

    float constant;
    float linear;
    float quadratic;
    float pad4;
};

uniform Material material;

// All lights in the scene, uploaded once per frame by the engine.
// Storage buffers can be any size, so there is no fixed limit on the number of lights.
layout(std430, binding = 0) readonly buffer DirLightBuffer
{
    uint num_dir_lights;
    DirLight dirLights[];
};
layout(std430, binding = 1) readonly buffer PointLightBuffer
{
    uint num_point_lights;
    PointLight pointLights[];
};

uniform vec3 tex_scale;
uniform mat4 V;

in vec3 frag_normal;
in vec3 frag_pos;
in vec2 frag_tex_coords;

out vec4 frag_colour;

vec4 calcLightAmbient(vec3 Ia);
vec4 calcLightDiffuse(vec3 Id, vec3 normal, vec3 light_dir);
vec4 calcLightSpecular(vec3 Is, float Ns, vec3 normal, vec3 light_dir, vec3 camera_dir);
vec4 calcDirLight(DirLight light, vec3 normal);
vec4 calcPointLight(PointLight light, vec3 normal, vec3 frag_pos);


void main()
{
    // Properties
    vec3 norm_normal = normalize(frag_normal);
    
    vec4 result;
    // Directional lights
    for (uint i = 0u; i < num_dir_lights; i++)
    {
        result += calcDirLight(dirLights[i], norm_normal);
    }

    // Point lights
    for (uint i = 0u; i < num_point_lights; i++)
    {
        result += calcPointLight(pointLights[i], norm_normal, frag_pos);
    }

    if (result.a < 0.1) discard;

    frag_colour = result;
}



vec4 calcLightAmbient(vec3 Ia)
{
    vec4 ambient;
    for (int i = 0; i < MAX_TEXTURES; i++)
    {
        ambient += vec4(Ia, 1.0f) * texture(material.diffuse[i], frag_tex_coords * tex_scale.xy);
    }
    return ambient;
}


vec4 calcLightDiffuse(vec3 Id, vec3 normal, vec3 light_dir)
{
    // A . B = |A||B|cos(theta)
    // |normal| and |light_dir| are 1
    // => diff = cos(theta)
    // If the angle > 90 deg, then dot product becomes negative.
    // max function ensures negative lighting does not occur (which is undefined).
    float angle_normal_light = max(dot(normal, light_dir), 0.0f);

    vec4 diffuse;
    for (int i = 0; i < MAX_TEXTURES; i++)
    {
        diffuse += vec4(Id, 1.0f) * texture(material.diffuse[i], frag_tex_coords * tex_scale.xy) * angle_normal_light;
    }

    return diffuse;
}


vec4 calcLightSpecular(vec3 Is, float Ns, vec3 normal, vec3 light_dir, vec3 camera_dir)
{
    // Need to negate light_dir, as it points toward the light.
    // The `reflect` function expects a vector pointing out from
    // the light source. It is then reflected over the normal.
    float spec = 0.0f;
    int blinn = 0;
    if (blinn == 0)
    {
        // Phong
        vec3 reflect_dir = reflect(-light_dir, normal);
        spec = pow(max(dot(camera_dir, reflect_dir), 0.0f), material.Ns);
    }
    else
    {
        // Blinn-Phong
        vec3 halfway_dir = normalize(light_dir + camera_dir);
        spec = pow(max(dot(normal, halfway_dir), 0.0f), material.Ns);
    }

    // Overwrite specular component if exponent is 0
    if (material.Ns == 0) {
        return vec4(0.0f);
    }

    vec4 specular;
    for (int i = 0; i < MAX_TEXTURES; i++)
    {
        specular += vec4(Is, 1.0f) * texture(material.specular[i], frag_tex_coords * tex_scale.xy) * spec;
    }
    return specular;
}


vec4 calcDirLight(DirLight light, vec3 normal)
{
    vec3 light_dir = normalize(mat3(V) * -light.dir);
    vec3 camera_dir = -normalize(frag_pos);

    vec4 ambient = calcLightAmbient(light.Ia);
    vec4 diffuse = calcLightDiffuse(light.Id, normal, light_dir);
    vec4 specular = calcLightSpecular(light.Is, material.Ns, normal, light_dir, camera_dir);
    return (ambient + diffuse + specular);
}


vec4 calcPointLight(PointLight light, vec3 normal, vec3 frag_pos)
{
    // Light position in view space
	vec3 light_pos = (V * vec4(light.pos, 1.0f)).xyz;
    vec3 light_dir = normalize(light_pos - frag_pos);
    vec3 camera_dir = -normalize(frag_pos);

    vec4 ambient = calcLightAmbient(light.Ia);
    vec4 diffuse = calcLightDiffuse(light.Id, normal, light_dir);
    vec4 specular = calcLightSpecular(light.Is, material.Ns, normal, light_dir, camera_dir);

    // Attenuation
    float dist = length(light_pos - frag_pos);
    float attenuation = 1.0 /
    (light.constant
    + light.linear * dist
    + light.quadratic * (dist * dist));

    return (ambient + diffuse + specular) * attenuation;
}