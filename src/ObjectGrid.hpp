#pragma once

#include "SceneObject.hpp"

#include <vector>

struct ObjectGrid {
    int size[3] = {10, 20, 10}; // Width, height, depth
    float spacing = 3.5f;

    std::vector<SceneObject> create(const Mesh& mesh, const Material& material) const {
        std::vector<SceneObject> objects;
        const auto [width, height, depth] = size;
        objects.reserve(width * height * depth);
        // Keep the front row at ground level and stack upwards and along -Z.
        for (int z = 0; z < depth; ++z) {
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    const float offsetX = (x - (width - 1) * 0.5f) * spacing;
                    auto& object = objects.emplace_back(mesh, material);
                    object.transform.setPosition({offsetX, y * spacing, -z * spacing});
                }
            }
        }
        return objects;
    }
};
