#pragma once

#include "core/Transform.hpp"

struct PhysicsBody {
    float massKg = 1.0F;
    Vec3 position{};
    Vec3 velocity{};
    float groundOffsetY = 0.0F;
};

struct PhysicsForces {
    Vec3 accumulated{};
};

struct PhysicsSurface {
    float groundY = 0.0F;
    float restitution = 0.0F;
    float groundFriction = 0.0F;
};

struct PhysicsStepSettings {
    Vec3 constantAcceleration{};
    float linearDamping = 0.0F;
    float maxSubstepSeconds = 1.0F / 60.0F;
    int maxSubsteps = 16;
};

struct PhysicsStepResult {
    PhysicsBody body{};
    Vec3 acceleration{};
    bool grounded = false;
    float integratedSeconds = 0.0F;
};

class PhysicsRules {
public:
    static Vec3 AccelerationFromForce(const Vec3& force, float massKg);
    static Vec3 GravityForce(float massKg, float gravityY);
    static Vec3 ApplyImpulse(const Vec3& velocity, const Vec3& impulse, float massKg);
    static Vec3 IntegrateVelocity(const Vec3& velocity, const Vec3& acceleration, float dt);
    static Vec3 IntegratePosition(const Vec3& position, const Vec3& velocity, float dt);
    static Vec3 ProjectilePosition(const Vec3& origin, const Vec3& initialVelocity, const Vec3& acceleration, float timeSeconds);
    static PhysicsStepResult StepBody(const PhysicsBody& body,
                                      const PhysicsForces& forces,
                                      const PhysicsSurface& surface,
                                      const PhysicsStepSettings& settings,
                                      float dt);
};
