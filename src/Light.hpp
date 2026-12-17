#pragma once

#include <glm/glm.hpp>
#include <cstddef>

inline constexpr std::size_t maxLights = 16; // Matches MAX_LIGHTS in basic.frag.

// Values match the light types in basic.frag.
enum class LightType { Directional = 0, Point = 1, Spot = 2 };

struct Light {
    LightType type;
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0, -1, 0}; // World-space direction the light shines.
    float innerAngle = 12.0f; // Spotlight half-angles in degrees.
    float outerAngle = 18.0f;
};
