#pragma once
#include "Entity.hpp"
#include "core/logger.hpp"
#include "resource/Camera.hpp"
#include "resource/types.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <mutex>

class World;

enum class SceneId : int {};
constexpr SceneId operator++(SceneId& id, int) noexcept {
    SceneId oldId = id;
    id = static_cast<SceneId>(static_cast<int>(id) + 1);
    return oldId;
}

struct SceneSettings {
    bool wireframe{false};
};

class Scene {
public:
    Scene(const std::string& title) : title_(title) {}

    // Creates and adds entity to the scene.
    template<typename T, typename... Args>
    T& createEntity(Args&... args) {
        std::unique_ptr<T> ptr = std::make_unique<T>(args...);
        T& ret = *ptr;
        addEntity(std::move(ptr));
        return ret;
    }

    Entity& addEntity(std::unique_ptr<Entity> entity) {
        if (!entity) {
            logger.error("addEntity entity does not exist");
        }
        std::unique_lock<std::shared_mutex> lock(entities_mtx);

        const EntityId id = entity->id();
        entities_[id] = std::move(entity);

        return *entities_.at(id);
    }

    std::unique_ptr<Entity> extractEntity(EntityId id) {
        std::unique_lock<std::shared_mutex> lock(entities_mtx);
        auto it = entities_.find(id);
        if (it == entities_.end()) return nullptr;
        std::unique_ptr<Entity> extracted = std::move(it->second);
        entities_.erase(it);
        return extracted;
    }

    template<typename T>
    T* findEntity(EntityId id) const {
        std::shared_lock<std::shared_mutex> lock(entities_mtx);
        auto it = entities_.find(id);
        return (it != entities_.end()) ? dynamic_cast<T*>(it->second.get()) : nullptr;
    }
    template<typename T>
    T* findEntityByName(const std::string& name) {
        std::shared_lock<std::shared_mutex> lock(entities_mtx);
        for (auto& [id, entity] : entities_) {
            if (entity->name() == name) {
                return dynamic_cast<T*>(entity.get());
            }
        }
        return nullptr;
    }

    void update(float dt, World& world) {
        std::shared_lock<std::shared_mutex> lock(entities_mtx);
        for (auto& [id, entity] : entities_) {
            entity->update(dt, *this, world);
        }
    }

    template<typename Func>
    void forEachEntity(Func&& fn) {
        for (auto& [id, entity] : entities_) {
            fn(*entity);
        }
    }

    const std::string& title() const noexcept { return title_; }
    const SceneId id() const noexcept { return id_; }
    Camera camera() noexcept { return cameraHandler.get(); }
    void setCamera(Camera camera) noexcept { cameraHandler.set(camera); }
    SceneSettings settings() noexcept { return settings_.read(); }
    void setSettings(SceneSettings settings) noexcept { settings_.write(settings); }

    CameraHandler cameraHandler;
private:
    SceneId id_{nextId()};
    std::string title_;
    Logger logger{"Scene"};

    std::unordered_map<EntityId, std::unique_ptr<Entity>> entities_;
    mutable std::shared_mutex entities_mtx;

    AtomicBufferedType<SceneSettings> settings_;

    static SceneId nextId() {
        static SceneId id{1};
        return id++;
    }
};