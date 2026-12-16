#pragma once

#include "glm/glm.hpp"
#include <mutex>

struct Vertex {
    glm::vec3 position{};
    glm::vec4 color{0.0f, 0.0f, 0.0f, 1.0f};
    glm::vec2 texCoord{};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};
    glm::vec4 weights{};
    glm::vec4 joints{};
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
    glm::mat4 model{1.0f};
    glm::mat4 node{1.0f};
};

struct SSBO_0 {
};

enum class MeshId : int {};
constexpr MeshId operator++(MeshId& id, int) noexcept {
    MeshId oldId = id;
    id = static_cast<MeshId>(static_cast<int>(id) + 1);
    return oldId;
}