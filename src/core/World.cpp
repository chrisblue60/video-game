#include "core/World.hpp"

#include <utility>

Entity World::CreateEntity() { return entities_.Create(); }

Entity World::CreatePersistentEntity(std::string archetype, std::string label, const Transform& transform) {
    Entity entity = CreateEntity();
    transforms_.Set(entity, transform);
    permanence_.Create(entity, std::move(archetype), std::move(label), transform);
    return entity;
}

std::optional<Entity> World::RestorePersistentEntity(PersistentObjectId id) {
    const auto record = permanence_.Get(id);
    if (!record.has_value()) {
        return std::nullopt;
    }

    if (const auto active = permanence_.ActiveEntityFor(id); active.has_value() && entities_.IsAlive(*active)) {
        return active;
    }

    Entity entity = CreateEntity();
    transforms_.Set(entity, record->transform);
    permanence_.Bind(entity, id);
    return entity;
}

bool World::DestroyEntity(Entity entity) {
    permanence_.Deactivate(entity);
    transforms_.Remove(entity);
    velocities_.Remove(entity);
    gravities_.Remove(entity);
    colliders_.Remove(entity);
    return entities_.Destroy(entity);
}

void World::SetTransform(Entity entity, const Transform& transform) {
    if (!entities_.IsAlive(entity)) return;
    transforms_.Set(entity, transform);
    permanence_.UpdateTransform(entity, transform);
}

bool World::RemoveTransform(Entity entity) { return transforms_.Remove(entity); }
std::optional<Transform> World::GetTransform(Entity entity) const { return transforms_.Get(entity); }

void World::SetVelocity(Entity entity, const Velocity& velocity) {
    if (!entities_.IsAlive(entity)) return;
    velocities_.Set(entity, velocity);
}

bool World::RemoveVelocity(Entity entity) { return velocities_.Remove(entity); }
std::optional<Velocity> World::GetVelocity(Entity entity) const { return velocities_.Get(entity); }

void World::SetGravity(Entity entity, const Gravity& gravity) {
    if (!entities_.IsAlive(entity)) return;
    gravities_.Set(entity, gravity);
}

bool World::RemoveGravity(Entity entity) { return gravities_.Remove(entity); }
std::optional<Gravity> World::GetGravity(Entity entity) const { return gravities_.Get(entity); }

void World::SetCollider(Entity entity, const Collider& collider) {
    if (!entities_.IsAlive(entity)) return;
    colliders_.Set(entity, collider);
}

bool World::RemoveCollider(Entity entity) { return colliders_.Remove(entity); }
std::optional<Collider> World::GetCollider(Entity entity) const { return colliders_.Get(entity); }

std::optional<PersistentObjectId> World::GetPersistentObjectId(Entity entity) const { return permanence_.IdFor(entity); }
std::optional<PersistentObjectRecord> World::GetPersistentObject(PersistentObjectId id) const { return permanence_.Get(id); }
std::vector<PersistentObjectRecord> World::PersistentObjects() const { return permanence_.Snapshot(); }
bool World::ForgetPersistentObject(PersistentObjectId id) { return permanence_.Forget(id); }

std::vector<Entity> World::Entities() const { return entities_.AliveEntities(); }

std::size_t World::EntityCount() const { return entities_.AliveCount(); }
std::size_t World::PersistentObjectCount() const { return permanence_.Count(); }
std::size_t World::ActivePersistentObjectCount() const { return permanence_.ActiveCount(); }
std::size_t World::TransformCount() const { return transforms_.Count(); }
std::size_t World::VelocityCount() const { return velocities_.Count(); }
std::size_t World::GravityCount() const { return gravities_.Count(); }
std::size_t World::ColliderCount() const { return colliders_.Count(); }
