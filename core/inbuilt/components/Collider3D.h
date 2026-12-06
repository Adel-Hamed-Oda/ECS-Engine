#pragma once

#include <glm/glm.hpp>

#include "core/ecs/Entity.h"
#include "core/events/Action.h"
#include "core/inbuilt/components/Transform.h"

enum class Collider3DType {
    Physical = 0,
    Trigger = 1
};

struct Collider3D {
public:
    Collider3DType type = Collider3DType::Physical;
    bool enabled = true;
    bool isStatic = false;
    glm::vec3 offset = glm::vec3(0.0f);

    Action<Entity> onCollisionEnter;
    Action<Entity> onCollisionStay;
    Action<Entity> onCollisionExit;

    Collider3D(const Collider3D&) = default;
    Collider3D& operator=(const Collider3D&) = default;
    Collider3D(Collider3D&&) noexcept = default;
    Collider3D& operator=(Collider3D&&) noexcept = default;
    virtual ~Collider3D() = default;

    // Returns true if this collider overlaps `other` in world space;
    // when non-null, `outMtv` receives the Minimum Translation Vector pushing `this` out of `other`.
    virtual bool collides(
        const Collider3D& other,
        const Transform& selfTransform,
        const Transform& otherTransform,
        glm::vec3* outMtv = nullptr
    ) const = 0;

    virtual bool raycast(
        const Transform& selfTransform,
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance,
        float& outDistance,
        glm::vec3& outNormal
    ) const = 0;

    bool IsTrigger() const { return type == Collider3DType::Trigger; }
    bool IsPhysical() const { return type == Collider3DType::Physical; }

protected:
    Collider3D(
        Collider3DType type = Collider3DType::Physical,
        bool isStatic = false,
        const glm::vec3& offset = glm::vec3(0.0f)
    )
        : type(type), isStatic(isStatic), offset(offset) {}
};
