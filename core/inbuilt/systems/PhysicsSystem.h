#pragma once

#include <glm/glm.hpp>

#include "core/ecs/Entity.h"
#include "core/ecs/System.h"

class Registry;
class Scene;

struct RaycastHit {
    Entity entity = NULL_ENTITY;
    float distance = 0.0f;
    glm::vec3 point = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    bool hit = false;
};

class PhysicsSystem : public ISystem {
public:
    void apply(Registry& registry) override;

    static bool RayCast(
        Registry& registry,
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance,
        RaycastHit& outHit,
        Entity ignoreEntity = NULL_ENTITY,
        bool ignoreTriggers = true
    );

    static bool RayCast(
        Scene* scene,
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance,
        RaycastHit& outHit,
        Entity ignoreEntity = NULL_ENTITY,
        bool ignoreTriggers = true
    );
};
