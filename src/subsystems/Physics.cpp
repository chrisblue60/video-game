#include "subsystems/Physics.hpp"
#include "core/PhysicsRules.hpp"

#include <iostream>

const char* Physics::Name() const { return "Physics"; }

bool Physics::Init(const SubsystemContext& context) {
    verboseLogging_ = context.config.verboseLogging;
    std::cout << "[Physics] Init (solver + permanence ready)\n";

    const Transform spawn{{0.0F, 10.0F, 0.0F}, {}, {1.0F, 1.0F, 1.0F}};
    player_ = world_.CreatePersistentEntity("player", "Prototype Player", spawn);
    world_.SetVelocity(player_, Velocity{{1.5F, 0.0F, 0.0F}});
    world_.SetGravity(player_, Gravity{-9.81F});
    world_.SetCollider(player_, Collider{0.9F, 0.35F});
    return true;
}

void Physics::Tick(const FrameContext& frame) {
    const float dt = static_cast<float>(frame.fixedDeltaSeconds);
    for (Entity entity : world_.Entities()) {
        const auto tr = world_.GetTransform(entity);
        const auto vel = world_.GetVelocity(entity);
        if (!tr.has_value() || !vel.has_value()) {
            continue;
        }

        PhysicsBody body{};
        body.massKg = 80.0F;
        body.position = tr->position;
        body.velocity = vel->linear;
        if (const auto collider = world_.GetCollider(entity); collider.has_value()) {
            body.groundOffsetY = collider->halfHeight;
        }

        PhysicsStepSettings settings{};
        if (const auto gravity = world_.GetGravity(entity); gravity.has_value()) {
            settings.constantAcceleration = Vec3{0.0F, gravity->accelerationY, 0.0F};
        }
        settings.linearDamping = 0.02F;

        const PhysicsSurface surface{0.0F, 0.0F, 0.08F};
        const PhysicsStepResult step = PhysicsRules::StepBody(body, PhysicsForces{}, surface, settings, dt);

        Velocity nextVel = *vel;
        nextVel.linear = step.body.velocity;
        world_.SetVelocity(entity, nextVel);

        Transform next = *tr;
        next.position = step.body.position;
        world_.SetTransform(entity, next);
    }

    if (!verboseLogging_ && (frame.frameIndex % 120 != 0)) {
        return;
    }

    const auto playerTransform = world_.GetTransform(player_);
    std::cout << "[Physics] Frame=" << frame.frameIndex << " dt=" << frame.fixedDeltaSeconds;
    if (playerTransform.has_value()) {
        std::cout << " playerX=" << playerTransform->position.x << " playerY=" << playerTransform->position.y;
    }
    std::cout << "\n";
}

void Physics::Shutdown() { std::cout << "[Physics] Shutdown\n"; }
