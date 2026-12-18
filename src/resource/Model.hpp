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

enum class TextureId : int {};
struct Texture {
    TextureId id{nextId<TextureId>()};
    void* data{};
    uint32_t width{1}, height{1};
};
enum class MaterialId : int {};
struct Material {
    MaterialId id{nextId<MaterialId>()};

    Texture* baseColor{};
    Texture* normal{};
    Texture* metallicRoughness{};
    Texture* occlusion{};
    Texture* emissive{};
    float metallicFactor;
    float roughnessFactor;

    std::string pipelineType{"PBR"};
};

struct Bounds {
    glm::vec3 origin;
    glm::vec3 extents;
    float radius;
};

struct MeshPrimitive {
    uint32_t startIndex;
    uint32_t indexCount;
    Bounds bounds;
    Material* material{};
};

enum class MeshId : int {};
struct Mesh {
    MeshId id{nextId<MeshId>()};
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
    AtomicBufferedType<glm::mat4> transform_;
};

enum class ModelId : int {};
class Model {
public:
    ~Model();
    std::atomic<bool> uploaded{false};

    void loadFromGLTF(fastgltf::Parser& parser, const std::filesystem::path& path);

    template<typename Func>
    void forEachNode(Func&& fn) {
        for (auto& node : nodes) {
            fn(*node);
        }
    }
    template<typename Func>
    void forEachMesh(Func&& fn) {
        for (auto& mesh : meshes) {
            fn(*mesh);
        }
    }
    template<typename Func>
    void forEachMaterial(Func&& fn) {
        for (auto& material : materials) {
            fn(*material);
        }
    }
    template<typename Func>
    void forEachTexture(Func&& fn) {
        for (auto& texture : textures) {
            fn(*texture);
        }
    }
    const std::vector<Node*>& rootNodes() { return rootNodes_; }
    const ModelId id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
private:
    ModelId id_{nextId<ModelId>()};
    std::string name_;

    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<std::unique_ptr<Mesh>> meshes;
    std::vector<std::unique_ptr<Material>> materials;
    std::vector<std::unique_ptr<Texture>> textures;

    Logger logger{"Model(" + std::to_string(static_cast<int>(id_)) + ")"};
    std::vector<Node*> rootNodes_;

    void loadDefaults();
    void loadMeshes(fastgltf::Asset& asset);
    void loadNodes(fastgltf::Asset& asset);
    Material* loadMaterial(const fastgltf::Asset& asset, int materialIndex);
    Texture* loadTexture(const fastgltf::Asset& asset, int textureIndex);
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
    AtomicBufferedType<glm::mat4> transform_;
    void updateTransform() {
        glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
        glm::mat4 R = glm::mat4_cast(rotation);
        glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

        transform_.write(T * R * S);
    }
};