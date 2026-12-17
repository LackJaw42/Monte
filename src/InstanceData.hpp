#pragma once

#include "SceneObject.hpp"
#include <span>
#include <vector>

// One mesh and material for the helmet grid. Repack only on edits or path changes.
class InstanceData {
    std::vector<glm::vec3> positions_, rotations_, scales_;
    std::vector<std::size_t> rotating_;

public:
    std::vector<glm::mat4> models;

    void rebuild(std::span<const SceneObject> objects) {
        positions_.resize(objects.size());
        rotations_.resize(objects.size());
        scales_.resize(objects.size());
        models.resize(objects.size());
        rotating_.clear();
        for (std::size_t i = 0; i < objects.size(); ++i) {
            const auto& transform = objects[i].transform;
            positions_[i] = transform.getPosition();
            rotations_[i] = transform.getRotation();
            scales_[i] = transform.getScale();
            models[i] = transform.modelMatrix();
            if (objects[i].autoRotate) rotating_.push_back(i);
        }
    }

    bool animate(std::span<SceneObject> objects, float dt) {
        for (auto i : rotating_) {
            rotations_[i].y += 0.5f * dt;
            models[i] = Transform::compose(positions_[i], rotations_[i], scales_[i]);
            // Preserve the pose when switching back to the editor or object paths.
            objects[i].transform.setRotation(rotations_[i]);
        }
        return !rotating_.empty();
    }
};
