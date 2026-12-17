#version 460 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 7) in vec4 tangent;

layout(location = 3) in mat4 instanceModel;

layout(location = 0) uniform mat4 objectModel;
// Light array ends at 102. Environment controls start at 104.
layout(location = 103) uniform bool instanced;
layout(location = 1) uniform mat4 view;
layout(location = 2) uniform mat4 projection;

out vec3 worldPosition;
out vec3 worldNormal;
out vec4 worldTangent;
out vec2 texCoord;

void main() {
    mat4 model = instanced ? instanceModel : objectModel;
    vec4 world = model * vec4(position, 1.0);
    worldPosition = world.xyz;
    worldNormal = transpose(inverse(mat3(model))) * normal;
    worldTangent = vec4(mat3(model) * tangent.xyz, tangent.w * sign(determinant(mat3(model))));
    texCoord = uv;
    gl_Position = projection * view * world;
}
