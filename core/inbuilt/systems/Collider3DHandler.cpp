#include "core/inbuilt/systems/Collider3DHandler.h"

#include <utility>
#include <vector>

#include "core/inbuilt/components/BoxCollider3D.h"
#include "core/inbuilt/components/RigidBody.h"
#include "core/inbuilt/components/SphereCollider3D.h"
#include "core/inbuilt/components/Transform.h"
#include "core/scenes/Scene.h"

namespace {

struct ColliderEntry {
    Entity entity = NULL_ENTITY;
    Transform* transform = nullptr;
    Collider3D* collider = nullptr;
};

std::vector<ColliderEntry> CollectColliders(Registry& registry) {
    std::vector<ColliderEntry> entries;

    registry.ForEach<Transform, BoxCollider3D>([&](Entity e, Transform& t, BoxCollider3D& box) {
        if (box.enabled) {
            entries.push_back({ e, &t, &box });
        }
    });

    registry.ForEach<Transform, SphereCollider3D>([&](Entity e, Transform& t, SphereCollider3D& sphere) {
        if (sphere.enabled) {
            entries.push_back({ e, &t, &sphere });
        }
    });

    return entries;
}

Collider3D* FindColliderComponent(Registry& registry, Entity e) {
    if (!registry.IsAlive(e)) return nullptr;
    if (registry.HasComponent<BoxCollider3D>(e)) return &registry.GetComponent<BoxCollider3D>(e);
    if (registry.HasComponent<SphereCollider3D>(e)) return &registry.GetComponent<SphereCollider3D>(e);
    return nullptr;
}

} // namespace

Collider3DHandler::Collider3DHandler(Scene* scene) : m_scene(scene) {}

Scene* Collider3DHandler::FindSceneForRegistry(const Registry& registry) {
    for (Scene* scene : Scene::GetAllScenes()) {
        if (scene && &scene->GetRegistry() == &registry) {
            return scene;
        }
    }
    return nullptr;
}

std::uint64_t Collider3DHandler::MakePairKey(Entity a, Entity b) {
    const Entity lo = (a < b) ? a : b;
    const Entity hi = (a < b) ? b : a;
    return (static_cast<std::uint64_t>(lo) << 32) | static_cast<std::uint64_t>(hi);
}

void Collider3DHandler::UnpackPairKey(std::uint64_t key, Entity& outA, Entity& outB) {
    outA = static_cast<Entity>(key >> 32);
    outB = static_cast<Entity>(key & 0xFFFFFFFFu);
}

void Collider3DHandler::apply(Registry& registry) {
    Scene* scene = m_scene ? m_scene : FindSceneForRegistry(registry);
    auto isSceneValid = [&]() -> bool {
        return !scene || scene->GetState() != SceneState::Unloaded;
    };

    std::vector<ColliderEntry> entries = CollectColliders(registry);
    const size_t count = entries.size();

    std::unordered_set<std::uint64_t> currentCollisions;

    for (size_t i = 0; i < count; ++i) {
        for (size_t j = i + 1; j < count; ++j) {
            ColliderEntry& a = entries[i];
            ColliderEntry& b = entries[j];
            if (a.entity == b.entity) continue;

            const bool isTriggerPair = a.collider->IsTrigger() || b.collider->IsTrigger();
            if (!isTriggerPair && a.collider->isStatic && b.collider->isStatic) continue;

            glm::vec3 mtv(0.0f);
            if (!a.collider->collides(*b.collider, *a.transform, *b.transform, isTriggerPair ? nullptr : &mtv)) {
                continue;
            }

            currentCollisions.insert(MakePairKey(a.entity, b.entity));

            if (!isTriggerPair) {
                auto cancelVerticalVelocity = [&](Entity ent, float pushY) {
                    if (!registry.HasComponent<RigidBody>(ent)) return;
                    RigidBody& rb = registry.GetComponent<RigidBody>(ent);
                    if (pushY > 0.0f && rb.velocity.y < 0.0f) rb.velocity.y = 0.0f;
                    else if (pushY < 0.0f && rb.velocity.y > 0.0f) rb.velocity.y = 0.0f;
                };

                if (!a.collider->isStatic && b.collider->isStatic) {
                    a.transform->position += mtv;
                    cancelVerticalVelocity(a.entity, mtv.y);
                } else if (a.collider->isStatic && !b.collider->isStatic) {
                    b.transform->position -= mtv;
                    cancelVerticalVelocity(b.entity, -mtv.y);
                } else {
                    const glm::vec3 halfMtv = mtv * 0.5f;
                    a.transform->position += halfMtv;
                    b.transform->position -= halfMtv;
                    cancelVerticalVelocity(a.entity, halfMtv.y);
                    cancelVerticalVelocity(b.entity, -halfMtv.y);
                }
            }
        }
    }

    auto invokeCollisionEvent = [&](Entity a, Entity b, int phase) {
        auto fireOn = [&](Entity self, Entity other) {
            if (!isSceneValid()) return;
            Collider3D* col = FindColliderComponent(registry, self);
            if (!col) return;
            if (phase == 0) col->onCollisionEnter.Invoke(other);
            else if (phase == 1) col->onCollisionStay.Invoke(other);
            else col->onCollisionExit.Invoke(other);
        };
        fireOn(a, b);
        fireOn(b, a);
    };

    for (std::uint64_t key : currentCollisions) {
        if (!isSceneValid()) return;
        Entity a, b;
        UnpackPairKey(key, a, b);
        const int phase = m_activeCollisions.contains(key) ? 1 : 0; // 0 = Enter, 1 = Stay
        invokeCollisionEvent(a, b, phase);
    }

    for (std::uint64_t key : m_activeCollisions) {
        if (!isSceneValid()) return;
        if (!currentCollisions.contains(key)) {
            Entity a, b;
            UnpackPairKey(key, a, b);
            invokeCollisionEvent(a, b, 2); // 2 = Exit
        }
    }

    m_activeCollisions = std::move(currentCollisions);
}

bool Collider3DHandler::Raycast(
    Registry& registry,
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance,
    Collider3DRayHit& outHit,
    bool ignoreTriggers
) {
    const float dirLen = glm::length(direction);
    if (dirLen < 1e-6f || maxDistance <= 0.0f) return false;
    const glm::vec3 dir = direction / dirLen;

    bool hitAny = false;
    float closest = maxDistance;

    for (const ColliderEntry& e : CollectColliders(registry)) {
        if (ignoreTriggers && e.collider->IsTrigger()) continue;

        float t = 0.0f;
        glm::vec3 normal(0.0f);
        if (e.collider->raycast(*e.transform, origin, dir, closest, t, normal) && t < closest) {
            closest = t;
            outHit.entity = e.entity;
            outHit.distance = t;
            outHit.point = origin + dir * t;
            outHit.normal = normal;
            hitAny = true;
        }
    }

    return hitAny;
}
