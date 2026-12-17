#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

class Camera {
public:
    Camera(glm::vec3 position, glm::vec3 target);

    void rotate(float deltaX, float deltaY);
    void move(glm::vec3 input, float deltaTime);

    glm::vec3 position() const { return position_; }
    glm::mat4 view() const;

private:
    static constexpr glm::vec3 worldUp{0, 1, 0};
    static constexpr float speed = 3.0f; // units per second
    static constexpr float sensitivity = glm::radians(0.12f); // radians per pixel
    static constexpr float pitchLimit = glm::radians(89.0f);

    glm::vec3 forward() const;

    glm::vec3 position_;
    float yaw_;
    float pitch_;
};

inline Camera::Camera(glm::vec3 position, glm::vec3 target) : position_(position) {
    const auto direction = target - position;
    yaw_ = std::atan2(direction.z, direction.x);
    pitch_ = std::atan2(direction.y, std::hypot(direction.x, direction.z));
    pitch_ = std::clamp(pitch_, -pitchLimit, pitchLimit);
}

inline glm::vec3 Camera::forward() const {
    return {std::cos(yaw_) * std::cos(pitch_),
            std::sin(pitch_),
            std::sin(yaw_) * std::cos(pitch_)};
}

inline void Camera::rotate(float deltaX, float deltaY) {
    yaw_ += deltaX * sensitivity;
    pitch_ = std::clamp(pitch_ - deltaY * sensitivity, -pitchLimit, pitchLimit);
}

inline void Camera::move(glm::vec3 input, float deltaTime) {
    const auto front = forward();
    const auto right = glm::normalize(glm::cross(front, worldUp));
    const auto direction = input.x * right + input.y * worldUp + input.z * front;
    if (glm::length(direction) > 0.0f)
        position_ += glm::normalize(direction) * speed * deltaTime;
}

inline glm::mat4 Camera::view() const {
    return glm::lookAt(position_, position_ + forward(), worldUp);
}
