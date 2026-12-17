#pragma once

#include "Texture.hpp"

struct Material {
    Texture diffuse;
    Texture specular;
    float shininess = 32.0f;
    float specularStrength = 1.0f;
};
