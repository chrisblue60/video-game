#include "core/World.hpp"

#include <cmath>
#include <iostream>

namespace {
bool NearlyEqual(float a, float b, float eps = 1e-4F) { return std::fabs(a - b) < eps; }

int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}
}  // namespace

int main() {
    World world;
    const Transform start{{2.0F, 0.0F, -4.0F}, {}, {1.0F, 1.0F, 1.0F}};
    Entity outpost = world.CreatePersistentEntity("player_outpost", "Parcel A Outpost", start);

    const auto persistentId = world.GetPersistentObjectId(outpost);
    if (!persistentId.has_value()) return Fail("persistent entity should receive stable object ID");
    if (world.PersistentObjectCount() != 1) return Fail("persistent object should be recorded");
    if (world.ActivePersistentObjectCount() != 1) return Fail("persistent object should start active");

    const Transform moved{{5.0F, 0.0F, -1.0F}, {}, {1.0F, 1.0F, 1.0F}};
    world.SetTransform(outpost, moved);

    const auto movedRecord = world.GetPersistentObject(*persistentId);
    if (!movedRecord.has_value()) return Fail("persistent record should be queryable");
    if (!NearlyEqual(movedRecord->transform.position.x, 5.0F)) return Fail("persistent record should track latest transform");

    if (!world.DestroyEntity(outpost)) return Fail("destroy should deactivate entity");
    if (world.EntityCount() != 0) return Fail("destroy should remove live entity");
    if (world.PersistentObjectCount() != 1) return Fail("destroy should not forget persistent object");
    if (world.ActivePersistentObjectCount() != 0) return Fail("destroyed persistent object should be inactive");

    const auto inactiveRecord = world.GetPersistentObject(*persistentId);
    if (!inactiveRecord.has_value() || inactiveRecord->active) return Fail("record should survive inactive");

    const auto restored = world.RestorePersistentEntity(*persistentId);
    if (!restored.has_value()) return Fail("restore should recreate a live entity from record");
    if (restored->id == outpost.id) return Fail("restore should use a fresh runtime entity ID");
    if (world.GetPersistentObjectId(*restored) != persistentId) return Fail("restored entity should keep stable object ID");

    const auto restoredTransform = world.GetTransform(*restored);
    if (!restoredTransform.has_value()) return Fail("restored entity should regain transform");
    if (!NearlyEqual(restoredTransform->position.x, 5.0F)) return Fail("restored transform should match saved transform");
    if (world.ActivePersistentObjectCount() != 1) return Fail("restored persistent object should be active");

    const Entity transient = world.CreateEntity();
    world.SetTransform(transient, Transform{});
    if (world.GetPersistentObjectId(transient).has_value()) return Fail("transient entity should not receive persistent ID");

    std::cout << "[PASS] ObjectPermanence tests\n";
    return 0;
}
