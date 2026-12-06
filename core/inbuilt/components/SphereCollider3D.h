#pragma once

#include <algorithm>
#include "Collider3D.h"

struct SphereCollider3D : public Collider3D {
public:
    float radius = 0.5f;

    SphereCollider3D(
        float radius = 0.5f,
        Collider3DType type = Collider3DType::Physical,
        bool isStatic = false,
        const glm::vec3& offset = glm::vec3(0.0f)
    )
        : Collider3D(type, isStatic, offset),
          radius(std::max(0.001f, radius)) {}

    SphereCollider3D(Collider3DType type, bool isStatic = false)
        : Collider3D(type, isStatic, glm::vec3(0.0f)) {}

    bool collides(
        const Collider3D& other,
        const Transform& selfTransform,
        const Transform& otherTransform,
        glm::vec3* outMtv = nullptr
    ) const override;

    bool raycast(
        const Transform& selfTransform,
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance,
        float& outDistance,
        glm::vec3& outNormal
    ) const override;

    glm::vec3 GetWorldCenter(const Transform& selfTransform) const;
    float GetWorldRadius(const Transform& selfTransform) const;
};
