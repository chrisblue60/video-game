#include "core/PhysicsRules.hpp"

#include <algorithm>
#include <cmath>

namespace {
float SafeMass(float massKg) { return std::max(0.001F, massKg); }

float SafeSubstep(float dt) { return std::max(0.001F, dt); }

Vec3 Add(const Vec3& lhs, const Vec3& rhs) {
    return Vec3{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
}

Vec3 ApplyDamping(const Vec3& velocity, float damping, float dt) {
    const float safeDamping = std::max(0.0F, damping);
    const float retain = 1.0F / (1.0F + safeDamping * dt);
    return Vec3{velocity.x * retain, velocity.y * retain, velocity.z * retain};
}
}  // namespace

Vec3 PhysicsRules::AccelerationFromForce(const Vec3& force, float massKg) {
    const float invMass = 1.0F / SafeMass(massKg);
    return Vec3{force.x * invMass, force.y * invMass, force.z * invMass};
}

Vec3 PhysicsRules::GravityForce(float massKg, float gravityY) { return Vec3{0.0F, SafeMass(massKg) * gravityY, 0.0F}; }

Vec3 PhysicsRules::ApplyImpulse(const Vec3& velocity, const Vec3& impulse, float massKg) {
    const float invMass = 1.0F / SafeMass(massKg);
    return Vec3{velocity.x + impulse.x * invMass, velocity.y + impulse.y * invMass, velocity.z + impulse.z * invMass};
}

Vec3 PhysicsRules::IntegrateVelocity(const Vec3& velocity, const Vec3& acceleration, float dt) {
    return Vec3{velocity.x + acceleration.x * dt, velocity.y + acceleration.y * dt, velocity.z + acceleration.z * dt};
}

Vec3 PhysicsRules::IntegratePosition(const Vec3& position, const Vec3& velocity, float dt) {
    return Vec3{position.x + velocity.x * dt, position.y + velocity.y * dt, position.z + velocity.z * dt};
}

Vec3 PhysicsRules::ProjectilePosition(const Vec3& origin, const Vec3& initialVelocity, const Vec3& acceleration, float timeSeconds) {
    const float halfDtSq = 0.5F * timeSeconds * timeSeconds;
    return Vec3{origin.x + initialVelocity.x * timeSeconds + acceleration.x * halfDtSq,
                origin.y + initialVelocity.y * timeSeconds + acceleration.y * halfDtSq,
                origin.z + initialVelocity.z * timeSeconds + acceleration.z * halfDtSq};
}

PhysicsStepResult PhysicsRules::StepBody(const PhysicsBody& body,
                                         const PhysicsForces& forces,
                                         const PhysicsSurface& surface,
                                         const PhysicsStepSettings& settings,
                                         float dt) {
    PhysicsStepResult result{};
    result.body = body;

    if (dt <= 0.0F) {
        return result;
    }

    const float maxSubstepSeconds = SafeSubstep(settings.maxSubstepSeconds);
    const int maxSubsteps = std::clamp(settings.maxSubsteps, 1, 64);
    const float restitution = std::clamp(surface.restitution, 0.0F, 1.0F);
    const float groundFriction = std::clamp(surface.groundFriction, 0.0F, 1.0F);
    const float groundContactY = surface.groundY + std::max(0.0F, body.groundOffsetY);

    const Vec3 acceleration = Add(AccelerationFromForce(forces.accumulated, body.massKg), settings.constantAcceleration);
    result.acceleration = acceleration;

    float remaining = dt;
    for (int stepIndex = 0; stepIndex < maxSubsteps && remaining > 0.0F; ++stepIndex) {
        const float step = std::min(remaining, maxSubstepSeconds);
        remaining -= step;
        result.integratedSeconds += step;

        result.body.velocity = IntegrateVelocity(result.body.velocity, acceleration, step);
        result.body.velocity = ApplyDamping(result.body.velocity, settings.linearDamping, step);
        result.body.position = IntegratePosition(result.body.position, result.body.velocity, step);

        if (result.body.position.y < groundContactY) {
            result.grounded = true;
            result.body.position.y = groundContactY;

            if (result.body.velocity.y < 0.0F) {
                result.body.velocity.y = -result.body.velocity.y * restitution;
                if (std::fabs(result.body.velocity.y) < 0.05F) {
                    result.body.velocity.y = 0.0F;
                }
            }

            const float lateralRetain = 1.0F - groundFriction;
            result.body.velocity.x *= lateralRetain;
            result.body.velocity.z *= lateralRetain;
        }
    }

    return result;
}
