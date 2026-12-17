#pragma once

#include "Shader.hpp"
#include "Texture.hpp"

struct Material {
    Texture diffuse;
    Texture specular;
    float shininess = 32.0f;
    float specularStrength = 1.0f;

    void bind(const Shader& shader) const {
        shader.setUniform(3, shininess);
        shader.setUniform(4, specularStrength);
        diffuse.bind(0);
        specular.bind(1);
    }
};
