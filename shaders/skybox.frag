#version 460 core

in vec3 direction;
layout(binding = 6) uniform samplerCube specularEnvironment;
layout(location = 1) uniform float brightness;
out vec4 fragColor;

void main() {
    // Mip zero is the original environment before roughness filtering.
    vec3 x = textureLod(specularEnvironment, direction, 0.0).rgb * brightness;
    // Match the scene's ACES fit and hardware sRGB conversion.
    vec3 mapped = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    fragColor = vec4(clamp(mapped, 0.0, 1.0), 1.0);
}
