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

enum class NodeId : int {};
class Node {
public:
    NodeId id{nextId<NodeId>()};
    std::string name;
    Node* parent;
    std::vector<Node*> children;

    Mesh* mesh{};

    bool visible{};
    bool animated{};

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    void updateLocalTransform();
    void updateWorldTransform(const glm::mat4& parentTransform);

    const glm::mat4 transform() noexcept {
        return worldTransform;
    }
private:
    glm::mat4 localTransform{1.0f};
    glm::mat4 worldTransform{1.0f};

};

struct AnimationChannel {
    enum class Path { Translation, Rotation, Scale };
    enum class Interpolation { Linear, Step, CubicSpline };

    Node* targetNode{};
    Path path;
    Interpolation interpolation;
    std::vector<float> timestamps;
    std::vector<glm::vec4> values;
};

struct AnimationClip {
    std::string name;
    float duration{};
    std::vector<AnimationChannel> channels;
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
    template<typename Func>
    void forEachAnimation(Func&& fn) {
        for (auto& animation : animations) {
            fn(*animation);
        }
    }
    template<typename Func>
    void forEachRootNode(Func&& fn) {
        for (auto& rootNode : rootNodes) {
            fn(*rootNode);
        }
    }
    const ModelId id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
private:
    ModelId id_{nextId<ModelId>()};
    std::string name_;

    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<std::unique_ptr<Mesh>> meshes;
    std::vector<std::unique_ptr<Material>> materials;
    std::vector<std::unique_ptr<Texture>> textures;
    std::vector<std::unique_ptr<AnimationClip>> animations;

    Logger logger{"Model(" + std::to_string(static_cast<int>(id_)) + ")"};
    std::vector<Node*> rootNodes;

    void loadDefaults();
    void loadMeshes(fastgltf::Asset& asset);
    void loadNodes(fastgltf::Asset& asset);
    void loadAnimations(fastgltf::Asset& asset);
    Material* loadMaterial(const fastgltf::Asset& asset, int materialIndex);
    Texture* loadTexture(const fastgltf::Asset& asset, int textureIndex);
};

struct AnimatedNode {
    const Node* nodePtr{};

    std::vector<AnimatedNode*> children;

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 localTransform{1.0f};
    glm::mat4 worldTransform{1.0f};

    void updateLocalTransform();
    void updateWorldTransform(const glm::mat4& parentTransform);

    const glm::mat4 transform() noexcept {
        return transform_.read();
    }
private:
    AtomicBufferedType<glm::mat4> transform_;
};

class AnimationPlayer {
public:
    AnimationPlayer(Model& model);

    void update(float dt);
    const glm::mat4 getNodeTransform(NodeId id) { return nodeMap.at(id)->transform(); };
private:
    Model& model;
    std::unordered_map<NodeId, std::unique_ptr<AnimatedNode>> nodeMap;
    std::vector<AnimatedNode*> rootNodes;

    float playTime{};
    float duration{};

    void applyAnimations();
    void applyAnimation(const AnimationChannel& channel);
};

class ModelEntity : public Entity {
public:
    ModelEntity(const std::string& title, Model& model) : Entity(title), model(model), animationPlayer(model) {};

    Model& model;
    AnimationPlayer animationPlayer;
    std::atomic<bool> visible{true};

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    const glm::mat4 transform() noexcept {
        return transform_.read();
    }
    void update(float dt, Scene& scene, World& world) override {
        updateTransform();
        animationPlayer.update(dt);
    }
    const glm::mat4 getAnimatedNodeTransform(NodeId id) noexcept { return animationPlayer.getNodeTransform(id); }
private:
    AtomicBufferedType<glm::mat4> transform_;
    void updateTransform() {
        glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
        glm::mat4 R = glm::mat4_cast(rotation);
        glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

        transform_.write(T * R * S);
    }
};