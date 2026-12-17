#pragma once

#include "core/logger.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/quaternion_float.hpp"
#include "glm/ext/vector_float3.hpp"
#include "fastgltf/parser.hpp"
#include "glm/gtc/quaternion.hpp"
#include "resource/Entity.hpp"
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
    MeshId id{nextId()};
    std::string name;
    std::vector<MeshPrimitive> primitives;
    std::vector<uint32_t> indices;
    std::vector<Vertex> vertices;
private:
    static MeshId nextId() {
        static MeshId id{1};
        return id++;
    }
};

class AtomicTransform {
public:
    void write(const glm::mat4& transform) {
        transform_lock.lock();
        this->transform[writeIndex] = transform;
        transform_lock.unlock();
    }
    glm::mat4 read() {
        if (transform_lock.try_lock()) {
            transform[readIndex] = transform[writeIndex];
            transform_lock.unlock();
        }
        return transform[1];
    }
private:
    glm::mat4 transform[2]{{1.0f}, {1.0f}};
    const int writeIndex = 0, readIndex = 1;
    SpinLock transform_lock;
};

class Node {
public:
    std::string name;
    Node* parent;
    std::vector<Node*> children;
    Mesh* mesh{};

    bool visible;

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 localTransform{1.0f};
    glm::mat4 worldTransform{1.0f};

    void updateLocalTransform();
    void updateTransform(const glm::mat4& parentTransform);

    const glm::mat4 transform() noexcept {
        return transform_.read();
    }
private:
    AtomicTransform transform_;
};

enum class ModelId : int {};
constexpr ModelId operator++(ModelId& id, int) noexcept {
    ModelId oldId = id;
    id = static_cast<ModelId>(static_cast<int>(id) + 1);
    return oldId;
}

class Model {
public:
    std::atomic<bool> uploaded{false};

    void loadFromGLTF(fastgltf::Parser& parser, const std::filesystem::path path);

    template<typename Func>
    void forEachMesh(Func&& fn) {
        for (auto& mesh : meshes) {
            fn(*mesh);
        }
    }
    template<typename Func>
    void forEachNode(Func&& fn) {
        for (auto& node : nodes) {
            fn(*node);
        }
    }
    const std::vector<Node*>& rootNodes() { return rootNodes_; }
    const ModelId id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
private:
    ModelId id_{nextId()};
    std::string name_;
    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<std::unique_ptr<Mesh>> meshes;
    std::vector<Node*> rootNodes_;
    // materials
    // images
    Logger logger{"Model"};

    void loadMeshes(fastgltf::Asset& asset);

    static ModelId nextId() {
        static ModelId id{1};
        return id++;
    }
};

class ModelEntity : public Entity {
public:
    ModelEntity(const std::string& title, Model& model) : Entity(title), model(model) {};

    std::atomic<bool> visible{true};
    Model& model;

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    const glm::mat4 transform() noexcept {
        return transform_.read();
    }

    void update(float dt, Scene& scene, World& world) override {
        updateTransform();
    }
private:
    AtomicTransform transform_;
    void updateTransform() {
        glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
        glm::mat4 R = glm::mat4_cast(rotation);
        glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

        transform_.write(T * R * S);
    }
};