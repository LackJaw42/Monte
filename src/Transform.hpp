#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Transform {
public:
    glm::vec3 getPosition() const { return position; }
    glm::vec3 getRotation() const { return rotation; }
    glm::vec3 getScale() const { return scale; }

    void setPosition(glm::vec3 value) {
        position = value;
        isDirty = true;
    }

    void setRotation(glm::vec3 radians) {
        rotation = radians;
        isDirty = true;
    }

    void setScale(glm::vec3 value) {
        scale = value;
        isDirty = true;
    }

    void rotate(glm::vec3 radiansPerSecond, float deltaTime);
    const glm::mat4& modelMatrix() const;
    static glm::mat4 compose(glm::vec3 position, glm::vec3 rotation, glm::vec3 scale);

private:
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f}; // Euler angles in radians
    glm::vec3 scale{1.0f};

    mutable glm::mat4 cachedMatrix;
    mutable bool isDirty {true};
};

inline void Transform::rotate(glm::vec3 radiansPerSecond, float deltaTime) {
    rotation += radiansPerSecond * deltaTime;
    isDirty = true;
}

inline const glm::mat4& Transform::modelMatrix() const {
    if (isDirty) {
        cachedMatrix = compose(position, rotation, scale);
        isDirty = false;
    }
    return cachedMatrix;
}

inline glm::mat4 Transform::compose(glm::vec3 position, glm::vec3 rotation, glm::vec3 scale) {
    // Applied right to left: local scale, X/Y/Z rotation, then world translation.
    auto model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, rotation.z, glm::vec3(0, 0, 1));
    model = glm::rotate(model, rotation.y, glm::vec3(0, 1, 0));
    model = glm::rotate(model, rotation.x, glm::vec3(1, 0, 0));
    return glm::scale(model, scale);
}
