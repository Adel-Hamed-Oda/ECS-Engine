#include "core/inbuilt/systems/PhysicsSystem.h"

#include <algorithm>

#include "core/global/EngineTime.h"
#include "core/inbuilt/components/BoxCollider3D.h"
#include "core/inbuilt/components/RigidBody.h"
#include "core/inbuilt/components/SphereCollider3D.h"
#include "core/inbuilt/components/Transform.h"
#include "core/scenes/Scene.h"

bool PhysicsSystem::RayCast(
    Registry& registry,
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance,
    RaycastHit& outHit,
    Entity ignoreEntity,
    bool ignoreTriggers
) {
    outHit = RaycastHit{};

    const float dirLen = glm::length(direction);
    if (dirLen < 1e-6f || maxDistance <= 0.0f) return false;
    const glm::vec3 dir = direction / dirLen;

    float closest = maxDistance;
    auto testCollider = [&](Entity e, const Transform& t, const Collider3D& col) {
        if (e == ignoreEntity || !col.enabled) return;
        if (ignoreTriggers && col.IsTrigger()) return;

        float dist = 0.0f;
        glm::vec3 normal(0.0f);
        if (col.raycast(t, origin, dir, closest, dist, normal) && dist < closest) {
            closest = dist;
            outHit.entity = e;
            outHit.distance = dist;
            outHit.point = origin + dir * dist;
            outHit.normal = normal;
            outHit.hit = true;
        }
    };

    registry.ForEach<Transform, BoxCollider3D>([&](Entity e, Transform& t, BoxCollider3D& box) {
        testCollider(e, t, box);
    });

    registry.ForEach<Transform, SphereCollider3D>([&](Entity e, Transform& t, SphereCollider3D& sphere) {
        testCollider(e, t, sphere);
    });

    return outHit.hit;
}

bool PhysicsSystem::RayCast(
    Scene* scene,
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance,
    RaycastHit& outHit,
    Entity ignoreEntity,
    bool ignoreTriggers
) {
    if (!scene) {
        outHit = RaycastHit{};
        return false;
    }
    return RayCast(scene->GetRegistry(), origin, direction, maxDistance, outHit, ignoreEntity, ignoreTriggers);
}

void PhysicsSystem::apply(Registry& registry) {
    const float dt = std::min(Time::deltaTime, 0.05f);
    if (dt <= 0.0f) return;

    registry.ForEach<Transform, RigidBody>([dt](Entity, Transform& t, RigidBody& rb) {
        if (rb.useGravity) {
            rb.velocity.y += rb.gravity * dt;
        }
        t.position += rb.velocity * dt;
    });
}
