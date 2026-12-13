#pragma once

#include "glm/glm.hpp"
#include <mutex>

struct Vertex {
    glm::vec3 position;
    glm::vec4 color;
    glm::vec2 texCoord;
    glm::vec3 normal;
    glm::vec4 tangent;
    glm::vec4 weights;
    glm::vec4 joints;
};

struct __attribute__((aligned(16))) FrameUBO {
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec4 cameraPos;
};

struct __attribute__((aligned(16))) LightUBO {
    uint32_t pointLightCount, directionalLightCount;
    float f_reserve[2];
};

struct PushConstant0 {
    glm::mat4 model;
    glm::mat4 node;
};

struct SSBO_0 {
};

struct Camera {
    glm::vec3 position;
    glm::vec3 front{0.f, 0.f, -1.f};
    glm::vec3 rotation;
};

class SharedCamera {
public:
    void set(const Camera newCamera) {
        std::lock_guard<std::mutex> lock(mtx);
        camera = newCamera;
    }
    Camera get() {
        std::lock_guard<std::mutex> lock(mtx);
        return camera;
    }
private:
    std::mutex mtx;
    Camera camera;
};