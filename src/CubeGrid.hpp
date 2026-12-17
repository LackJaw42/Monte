#pragma once

#include "SceneObject.hpp"

#include <vector>

struct CubeGrid {
    int size[2] = {20, 10}; // Columns, rows
    float spacing = 3.5f;

    std::vector<SceneObject> create(const Mesh& cube, const Material& material) const {
        std::vector<SceneObject> objects;
        const auto [columns, rows] = size;
        // Center the first row at the origin and extend the grid along -Z.
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < columns; ++col) {
                const float x = (col - (columns - 1) * 0.5f) * spacing;
                objects.emplace_back(cube, material).transform.setPosition({x, 0, -row * spacing});
            }
        }
        return objects;
    }
};
