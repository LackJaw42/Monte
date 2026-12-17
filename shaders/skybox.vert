#version 460 core

layout(location = 0) uniform mat4 inverseSkyViewProjection;
out vec3 direction;

void main() {
    // One counterclockwise triangle covers the viewport at the far depth.
    const vec2 corners[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
    gl_Position = vec4(corners[gl_VertexID], 1.0, 1.0);
    direction = (inverseSkyViewProjection * gl_Position).xyz;
}
