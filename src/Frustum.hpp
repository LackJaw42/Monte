#pragma once

#include <glm/glm.hpp>
#include <array>
#include <cmath>

struct BoundingBox {
    glm::vec3 center{0.0f};
    glm::vec3 halfExtent{0.0f};
};

class Frustum {
public:
    explicit Frustum(const glm::mat4& viewProjection) {
        // OpenGL clip coordinates satisfy -w <= x, y, z <= w.
        const auto rows = glm::transpose(viewProjection);
        planes_ = {rows[3] + rows[0], rows[3] - rows[0],
                   rows[3] + rows[1], rows[3] - rows[1],
                   rows[3] + rows[2], rows[3] - rows[2]};
    }

    bool intersects(const BoundingBox& box, const glm::mat4& model) const {
        const glm::vec4 center = model * glm::vec4(box.center, 1.0f);
        const glm::vec3 x = glm::vec3(model[0]) * box.halfExtent.x;
        const glm::vec3 y = glm::vec3(model[1]) * box.halfExtent.y;
        const glm::vec3 z = glm::vec3(model[2]) * box.halfExtent.z;

        for (const auto& plane : planes_) {
            // Project the three transformed half-axes onto the plane normal.
            const glm::vec3 normal(plane);
            const float radius = std::abs(glm::dot(normal, x))
                               + std::abs(glm::dot(normal, y))
                               + std::abs(glm::dot(normal, z));
            // Reject only when the entire box is outside this plane.
            if (glm::dot(plane, center) + radius < -0.0001f)
                return false;
        }
        return true;
    }

private:
    std::array<glm::vec4, 6> planes_;
};
