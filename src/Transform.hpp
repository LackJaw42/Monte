#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Transform {
public:
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f}; // Euler angles in radians
    glm::vec3 scale{1.0f};

    void rotate(glm::vec3 radiansPerSecond, float deltaTime);
    glm::mat4 modelMatrix() const;
};

inline void Transform::rotate(glm::vec3 radiansPerSecond, float deltaTime) {
    rotation += radiansPerSecond * deltaTime;
}

inline glm::mat4 Transform::modelMatrix() const {
    // Applied right to left: local scale, X/Y/Z rotation, then world translation.
    auto model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, rotation.z, glm::vec3(0, 0, 1));
    model = glm::rotate(model, rotation.y, glm::vec3(0, 1, 0));
    model = glm::rotate(model, rotation.x, glm::vec3(1, 0, 0));
    return glm::scale(model, scale);
}
