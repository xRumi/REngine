#pragma once
#include "Scene.hpp"
#include "renderer/renderer.hpp"
#include "resource/Model.hpp"
#include <memory>
#include <unordered_map>

class World {
public:
    World(Renderer& renderer) : renderer(renderer) {}

    Scene& createScene(const std::string& title) {
        auto scene = std::make_unique<Scene>(title);
        Scene& ref = *scene;
        scenes_[scene->id()] = std::move(scene);
        if (!activeScene_) {
            activeScene_ = &ref;
        }
        return ref;
    }

    bool setActiveScene(const SceneId& id) {
        auto it = scenes_.find(id);
        if (it == scenes_.end()) return false;
        activeScene_ = it->second.get();
        renderer.setActiveScene(*activeScene_);
        return true;
    }

    bool transferEntity(EntityId entityId, const SceneId& fromId, const SceneId& toId) {
        auto fromIt = scenes_.find(fromId);
        auto toIt = scenes_.find(toId);
        if (fromIt == scenes_.end() || toIt == scenes_.end()) return false;

        std::unique_ptr<Entity> entity = fromIt->second->extractEntity(entityId);
        if (!entity) return false;

        toIt->second->addEntity(std::move(entity));
        return true;
    }

    void tick(float dt) {
        worldTime_ += dt;
        if (activeScene_) {
            activeScene_->update(dt, *this);
        }
    }

    Model& loadModelFromGLTF(const std::string& path) {
        std::unique_ptr<Model> model = std::make_unique<Model>();
        Model& ref = *model;

        model->loadFromGLTF(parser, std::filesystem::path(path));
        models_[model->id()] = std::move(model);
        return ref;
    }

    Scene* activeScene() const noexcept { return activeScene_; }
    double worldTime() const noexcept { return worldTime_; }

private:
    Renderer& renderer;

    std::unordered_map<SceneId, std::unique_ptr<Scene>> scenes_;
    std::unordered_map<ModelId, std::unique_ptr<Model>> models_;

    fastgltf::Parser parser;
    Scene* activeScene_ = nullptr;
    double worldTime_ = 0.0;
};