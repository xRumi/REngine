#pragma once
#include "core/logger.hpp"
#include <string>

class Scene;
class World;

enum class EntityId : int {};
constexpr EntityId operator++(EntityId& id, int) noexcept {
    EntityId oldId = id;
    id = static_cast<EntityId>(static_cast<int>(id) + 1);
    return oldId;
}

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
    EntityId id_{nextId()};
    std::string title_;
    Logger logger{"Entity"};

    static EntityId nextId() {
        static EntityId id{1};
        return id++;
    }
};