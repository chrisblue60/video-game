#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/Entity.hpp"
#include "core/Transform.hpp"

using PersistentObjectId = std::uint64_t;

struct PersistentObjectRecord {
    PersistentObjectId id = 0;
    std::string archetype;
    std::string label;
    Transform transform{};
    bool active = false;
};

class ObjectPermanenceStore {
public:
    PersistentObjectId Create(Entity entity, std::string archetype, std::string label, const Transform& transform);
    bool Bind(Entity entity, PersistentObjectId id);
    bool Deactivate(Entity entity);
    bool Forget(PersistentObjectId id);
    bool UpdateTransform(Entity entity, const Transform& transform);

    std::optional<PersistentObjectId> IdFor(Entity entity) const;
    std::optional<Entity> ActiveEntityFor(PersistentObjectId id) const;
    std::optional<PersistentObjectRecord> Get(PersistentObjectId id) const;
    std::vector<PersistentObjectRecord> Snapshot() const;

    std::size_t Count() const;
    std::size_t ActiveCount() const;

private:
    PersistentObjectId nextId_ = 1;
    std::unordered_map<PersistentObjectId, PersistentObjectRecord> records_;
    std::unordered_map<std::uint32_t, PersistentObjectId> idByEntity_;
    std::unordered_map<PersistentObjectId, std::uint32_t> activeEntityById_;
};
