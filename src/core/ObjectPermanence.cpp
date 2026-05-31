#include "core/ObjectPermanence.hpp"

#include <algorithm>
#include <utility>

PersistentObjectId ObjectPermanenceStore::Create(Entity entity,
                                                 std::string archetype,
                                                 std::string label,
                                                 const Transform& transform) {
    if (const auto existing = IdFor(entity); existing.has_value()) {
        Deactivate(entity);
    }

    const PersistentObjectId id = nextId_++;
    records_[id] = PersistentObjectRecord{id, std::move(archetype), std::move(label), transform, true};
    idByEntity_[entity.id] = id;
    activeEntityById_[id] = entity.id;
    return id;
}

bool ObjectPermanenceStore::Bind(Entity entity, PersistentObjectId id) {
    auto recordIt = records_.find(id);
    if (recordIt == records_.end()) {
        return false;
    }

    if (const auto previousId = IdFor(entity); previousId.has_value()) {
        Deactivate(entity);
    }

    if (auto activeIt = activeEntityById_.find(id); activeIt != activeEntityById_.end()) {
        idByEntity_.erase(activeIt->second);
    }

    idByEntity_[entity.id] = id;
    activeEntityById_[id] = entity.id;
    recordIt->second.active = true;
    return true;
}

bool ObjectPermanenceStore::Deactivate(Entity entity) {
    auto idIt = idByEntity_.find(entity.id);
    if (idIt == idByEntity_.end()) {
        return false;
    }

    const PersistentObjectId id = idIt->second;
    idByEntity_.erase(idIt);
    activeEntityById_.erase(id);

    if (auto recordIt = records_.find(id); recordIt != records_.end()) {
        recordIt->second.active = false;
    }

    return true;
}

bool ObjectPermanenceStore::Forget(PersistentObjectId id) {
    auto recordIt = records_.find(id);
    if (recordIt == records_.end()) {
        return false;
    }

    if (auto activeIt = activeEntityById_.find(id); activeIt != activeEntityById_.end()) {
        idByEntity_.erase(activeIt->second);
        activeEntityById_.erase(activeIt);
    }

    records_.erase(recordIt);
    return true;
}

bool ObjectPermanenceStore::UpdateTransform(Entity entity, const Transform& transform) {
    const auto id = IdFor(entity);
    if (!id.has_value()) {
        return false;
    }

    auto recordIt = records_.find(*id);
    if (recordIt == records_.end()) {
        return false;
    }

    recordIt->second.transform = transform;
    return true;
}

std::optional<PersistentObjectId> ObjectPermanenceStore::IdFor(Entity entity) const {
    const auto it = idByEntity_.find(entity.id);
    if (it == idByEntity_.end()) {
        return std::nullopt;
    }

    return it->second;
}

std::optional<Entity> ObjectPermanenceStore::ActiveEntityFor(PersistentObjectId id) const {
    const auto it = activeEntityById_.find(id);
    if (it == activeEntityById_.end()) {
        return std::nullopt;
    }

    return Entity{it->second};
}

std::optional<PersistentObjectRecord> ObjectPermanenceStore::Get(PersistentObjectId id) const {
    const auto it = records_.find(id);
    if (it == records_.end()) {
        return std::nullopt;
    }

    return it->second;
}

std::vector<PersistentObjectRecord> ObjectPermanenceStore::Snapshot() const {
    std::vector<PersistentObjectRecord> snapshot;
    snapshot.reserve(records_.size());
    for (const auto& [id, record] : records_) {
        snapshot.push_back(record);
    }

    std::sort(snapshot.begin(), snapshot.end(), [](const PersistentObjectRecord& lhs, const PersistentObjectRecord& rhs) {
        return lhs.id < rhs.id;
    });
    return snapshot;
}

std::size_t ObjectPermanenceStore::Count() const {
    return records_.size();
}

std::size_t ObjectPermanenceStore::ActiveCount() const {
    return activeEntityById_.size();
}
