#pragma once

#include <cstdint>
#include <unordered_set>
#include <glm/glm.hpp>

#include "core/ecs/Entity.h"
#include "core/ecs/System.h"

class Registry;
class Scene;

struct Collider3DRayHit {
    Entity entity = NULL_ENTITY;
    float distance = 0.0f;
    glm::vec3 point = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
};

class Collider3DHandler : public ISystem {
public:
    explicit Collider3DHandler(Scene* scene = nullptr);

    void apply(Registry& registry) override;

    static bool Raycast(
        Registry& registry,
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance,
        Collider3DRayHit& outHit,
        bool ignoreTriggers = true
    );

private:
    Scene* m_scene = nullptr;
    std::unordered_set<std::uint64_t> m_activeCollisions;

    static Scene* FindSceneForRegistry(const Registry& registry);
    static std::uint64_t MakePairKey(Entity a, Entity b);
    static void UnpackPairKey(std::uint64_t key, Entity& outA, Entity& outB);
};
