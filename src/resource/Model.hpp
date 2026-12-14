#pragma once

#include "core/logger.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/quaternion_float.hpp"
#include "glm/ext/vector_float3.hpp"
#include "fastgltf/parser.hpp"
#include "resource/types.hpp"
#include <string>
#include <vector>
#include <atomic>

struct Bounds {
    glm::vec3 origin;
    glm::vec3 extents;
    float radius;
};

struct MeshPrimitive {
    uint32_t startIndex;
    uint32_t indexCount;
    Bounds bounds;
};

struct Mesh {
    std::string name;
    std::vector<MeshPrimitive> primitives;
    std::vector<uint32_t> indices;
    std::vector<Vertex> vertices;
};

class Node {
public:
    std::string name;
    Node* parent;
    std::vector<Node*> children;
    Mesh* mesh{};

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 localTransform{1.0f};
    glm::mat4 worldTransform{1.0f};

    void updateLocalTransform();
    void refreshTransform(const glm::mat4& parentTransform);
private:
};

class Model {
public:
    std::string name;
    std::atomic<bool> uploadedToGPU{false};

    void loadFromGLTF(fastgltf::Parser& parser, const std::filesystem::path path);

private:
    Logger logger{"Model"};
    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<Mesh> meshes;
    std::vector<Node*> rootNodes;
    // materials
    // images

    void loadMeshes(fastgltf::Asset& asset);
};