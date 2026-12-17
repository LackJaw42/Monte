#pragma once

#include "Shader.hpp"
#include "Texture.hpp"

struct Material {
    Texture baseColor;
    Texture metalRoughness;
    Texture normal;
    Texture occlusion;
    Texture emissive;
    float metallic = 1.0f;
    float roughness = 1.0f;

    void bind(const Shader& shader) const {
        shader.setUniform(3, metallic);
        shader.setUniform(4, roughness);
        baseColor.bind(0);
        metalRoughness.bind(1);
        normal.bind(2);
        occlusion.bind(3);
        emissive.bind(4);
    }
};
