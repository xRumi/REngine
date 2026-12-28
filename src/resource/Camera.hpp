#pragma once

#include "glm/common.hpp"
#include "glm/geometric.hpp"
#include "glm/trigonometric.hpp"
#include "platform/platform.hpp"
#include "glm/ext/vector_float3.hpp"
#include <mutex>

struct Camera {
    glm::vec3 position{};
    glm::vec3 front{0.f, 0.f, -1.f};
    glm::vec3 rotation{};
};

class CameraHandler {
public:
    void set(const Camera newCamera) {
        std::lock_guard<std::mutex> lock(mtx);
        camera = newCamera;
    }
    Camera get() {
        std::lock_guard<std::mutex> lock(mtx);
        return camera;
    }

    void updateFromPlatformInput(Platform& platform, float dt) {
        Camera _camera = get();

        if (platform.isWindowFocused() && platform.isPointerLocked()) {
            glm::vec3 rotation = _camera.rotation;
            glm::vec2 pointerRelative = platform.getPointerRelativePos();

            // Relative position of pointer gets very large when the pointer
            // is locked to window in Windows OS.
            static bool resistOnce{false};
            if (!resistOnce && pointerRelative != glm::vec2{}) {
                resistOnce = true;
                return;
            }

            float mouseSensitivity = 1.f;

            rotation.x += -pointerRelative.x / platform.width * mouseSensitivity;
            rotation.y += -pointerRelative.y / platform.height * mouseSensitivity;
            rotation.x = fmodf(rotation.x, glm::radians(360.f));
            rotation.y = glm::clamp(rotation.y, -1.5f, 1.5f);

            _camera.front.x = -glm::sin(rotation.x) * glm::cos(rotation.y);
            _camera.front.y = glm::sin(rotation.y);
            _camera.front.z = -glm::cos(rotation.x) * glm::cos(rotation.y);

            _camera.front = glm::normalize(_camera.front);
            _camera.rotation = rotation;
        }

        glm::vec3 position = _camera.position;
        glm::vec3 worldUp(0.f, 1.f, 0.f);
        glm::vec3 front = _camera.front;
        glm::vec3 right = glm::normalize(glm::cross(front, worldUp));
        glm::vec3 up = glm::normalize(glm::cross(right, front));

        float moveSpeed = 10 * dt;

        if (platform.isKeyDown('W')) position += front * moveSpeed;
        if (platform.isKeyDown('S')) position -= front * moveSpeed;
        if (platform.isKeyDown('A')) position -= right * moveSpeed;
        if (platform.isKeyDown('D')) position += right * moveSpeed;
        if (platform.isKeyDown('Q')) position += up * moveSpeed;
        if (platform.isKeyDown('E')) position -= up * moveSpeed;

        _camera.position = position;

        set(_camera);
    }
private:
    std::mutex mtx;
    Camera camera;
};
