#include "core/PhysicsRules.hpp"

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
    const Vec3 acceleration = PhysicsRules::AccelerationFromForce(Vec3{0.0F, -784.8F, 0.0F}, 80.0F);
    if (!NearlyEqual(acceleration.y, -9.81F)) return Fail("F=ma acceleration");

    const Vec3 gravity = PhysicsRules::GravityForce(80.0F, -9.81F);
    if (!NearlyEqual(gravity.y, -784.8F, 0.01F)) return Fail("gravity force");

    const Vec3 jumped = PhysicsRules::ApplyImpulse(Vec3{0.0F, 0.0F, 0.0F}, Vec3{0.0F, 600.0F, 0.0F}, 80.0F);
    if (!NearlyEqual(jumped.y, 7.5F)) return Fail("impulse changes velocity");

    const Vec3 velocity = PhysicsRules::IntegrateVelocity(Vec3{0.0F, 7.5F, 0.0F}, Vec3{0.0F, -9.81F, 0.0F}, 1.0F);
    if (!NearlyEqual(velocity.y, -2.31F, 0.001F)) return Fail("velocity integration");

    const Vec3 projectile = PhysicsRules::ProjectilePosition(Vec3{}, Vec3{0.0F, 10.0F, 0.0F}, Vec3{2.0F, -10.0F, 0.0F}, 2.0F);
    if (!NearlyEqual(projectile.x, 4.0F) || !NearlyEqual(projectile.y, 0.0F)) return Fail("projectile equation");

    PhysicsBody falling{};
    falling.massKg = 80.0F;
    falling.position = Vec3{0.0F, 1.0F, 0.0F};
    falling.velocity = Vec3{4.0F, -10.0F, 0.0F};
    falling.groundOffsetY = 0.5F;

    PhysicsStepSettings settings{};
    settings.constantAcceleration = Vec3{0.0F, -9.81F, 0.0F};
    settings.maxSubstepSeconds = 1.0F / 60.0F;
    settings.maxSubsteps = 16;

    const PhysicsStepResult grounded = PhysicsRules::StepBody(falling, PhysicsForces{}, PhysicsSurface{0.0F, 0.0F, 0.25F}, settings, 1.0F);
    if (!grounded.grounded) return Fail("step should report ground contact");
    if (!NearlyEqual(grounded.body.position.y, 0.5F)) return Fail("step should clamp to collider ground offset");
    if (!NearlyEqual(grounded.body.velocity.y, 0.0F)) return Fail("inelastic ground contact should stop falling velocity");
    if (!(grounded.body.velocity.x < falling.velocity.x)) return Fail("ground friction should damp lateral velocity");

    PhysicsStepSettings cappedSettings{};
    cappedSettings.maxSubstepSeconds = 0.1F;
    cappedSettings.maxSubsteps = 2;
    PhysicsBody cruising{};
    cruising.velocity = Vec3{10.0F, 0.0F, 0.0F};
    const PhysicsStepResult capped = PhysicsRules::StepBody(cruising, PhysicsForces{}, PhysicsSurface{}, cappedSettings, 1.0F);
    if (!NearlyEqual(capped.integratedSeconds, 0.2F)) return Fail("step should cap large frame spikes");
    if (!NearlyEqual(capped.body.position.x, 2.0F)) return Fail("capped integration should advance by integrated time");

    std::cout << "[PASS] PhysicsRules tests\n";
    return 0;
}
