// camera.h - free-look (FPS style) camera for navigating the scene.
//   Position + yaw/pitch define the view; WASD/QE move, mouse rotates.
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "scene.h"

class FpsCamera {
public:
    enum class Move { Forward, Backward, Left, Right, Up, Down };

    float speed       = 3.0f;    // world units / second
    float sensitivity = 0.10f;   // degrees / pixel
    float fovDeg      = 60.0f;

    FpsCamera() { reset(); }

    // Return to the shared starting pose (identical to the ray tracer's camera)
    void reset() {
        const auto& c = scene::CAMERA;
        position_ = {c.position.x, c.position.y, c.position.z};
        const glm::vec3 target{c.target.x, c.target.y, c.target.z};
        worldUp_  = {c.up.x, c.up.y, c.up.z};
        fovDeg    = c.vfovDeg;

        const glm::vec3 f = glm::normalize(target - position_);
        yaw_   = glm::degrees(std::atan2(f.z, f.x));
        pitch_ = glm::degrees(std::asin(f.y));
        updateVectors();
    }

    glm::mat4 view() const { return glm::lookAt(position_, position_ + front_, up_); }
    glm::mat4 projection(float aspect) const {
        return glm::perspective(glm::radians(fovDeg), aspect, 0.1f, 100.0f);
    }

    void move(Move dir, float dt) {
        const float d = speed * dt;
        switch (dir) {
            case Move::Forward:  position_ += front_ * d;   break;
            case Move::Backward: position_ -= front_ * d;   break;
            case Move::Left:     position_ -= right_ * d;   break;
            case Move::Right:    position_ += right_ * d;   break;
            case Move::Up:       position_ += worldUp_ * d; break;
            case Move::Down:     position_ -= worldUp_ * d; break;
        }
    }

    void rotate(float dx, float dy) {
        yaw_   += dx * sensitivity;
        pitch_ += dy * sensitivity;
        pitch_ = glm::clamp(pitch_, -89.0f, 89.0f);   // avoid flipping at the poles
        updateVectors();
    }

    const glm::vec3& position() const { return position_; }

private:
    glm::vec3 position_{0}, front_{0, 0, -1}, up_{0, 1, 0}, right_{1, 0, 0}, worldUp_{0, 1, 0};
    float yaw_ = -90.0f, pitch_ = 0.0f;

    void updateVectors() {
        const float y = glm::radians(yaw_), p = glm::radians(pitch_);
        front_ = glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
        right_ = glm::normalize(glm::cross(front_, worldUp_));
        up_    = glm::normalize(glm::cross(right_, front_));
    }
};
