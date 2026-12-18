#pragma once
#include "core/logger.hpp"
#include "resource/types.hpp"
#include <string>

class Scene;
class World;

enum class EntityId : int {};
class Entity {
public:
    Entity(const std::string& title) : title_(title) {}
    virtual ~Entity() = default;

    // Non-copyable, movable
    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;
    Entity(Entity&&) noexcept = default;
    Entity& operator=(Entity&&) noexcept = default;

    virtual void update(float dt, Scene& scene, World& world) {
        // Default per-tick behavior
    }

    EntityId id() const noexcept { return id_; }
    const std::string& name() const noexcept { return title_; }

private:
    EntityId id_{nextId<EntityId>()};
    std::string title_;
    Logger logger{"Entity(" + std::to_string(static_cast<int>(id_)) + ")"};
};