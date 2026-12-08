#pragma once

#include <glm/glm.hpp>
#include "core/ecs/Entity.h"

struct RaycastHit {
    Entity entity = NULL_ENTITY;
    float distance = 0.0f;
    glm::vec3 point = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    bool hit = false;
};

struct Raycaster {
    float maxDistance = 3.0f;
    bool ignoreTriggers = true;
    bool continuousUpdate = true;
    glm::vec3 localOriginOffset = glm::vec3(0.0f);
    RaycastHit lastHit;

    Raycaster(
        float maxDistance = 3.0f,
        bool ignoreTriggers = true,
        bool continuousUpdate = true,
        const glm::vec3& localOriginOffset = glm::vec3(0.0f)
    )
        : maxDistance(maxDistance),
          ignoreTriggers(ignoreTriggers),
          continuousUpdate(continuousUpdate),
          localOriginOffset(localOriginOffset) {}
};
