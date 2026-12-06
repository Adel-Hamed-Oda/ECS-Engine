#include "core/inbuilt/components/BoxCollider3D.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/inbuilt/components/SphereCollider3D.h"

namespace {
constexpr float kMinOverlap = 1e-5f;
}

glm::vec3 BoxCollider3D::GetWorldCenter(const Transform& selfTransform) const {
    return glm::vec3(selfTransform.GetModelMatrix() * glm::vec4(offset, 1.0f));
}

glm::vec3 BoxCollider3D::GetWorldHalfExtents(const Transform& selfTransform) const {
    return glm::max(glm::vec3(0.001f), glm::abs(size) * 0.5f * glm::abs(selfTransform.GetWorldScale()));
}

bool BoxCollider3D::collides(
    const Collider3D& other,
    const Transform& selfTransform,
    const Transform& otherTransform,
    glm::vec3* outMtv
) const {
    if (const auto* otherBox = dynamic_cast<const BoxCollider3D*>(&other)) {
        const glm::vec3 delta = GetWorldCenter(selfTransform) - otherBox->GetWorldCenter(otherTransform);
        const glm::vec3 sumHalf = GetWorldHalfExtents(selfTransform) + otherBox->GetWorldHalfExtents(otherTransform);

        const float ox = sumHalf.x - std::abs(delta.x);
        if (ox <= kMinOverlap) return false;
        const float oy = sumHalf.y - std::abs(delta.y);
        if (oy <= kMinOverlap) return false;
        const float oz = sumHalf.z - std::abs(delta.z);
        if (oz <= kMinOverlap) return false;

        if (outMtv) {
            if (ox <= oy && ox <= oz) {
                *outMtv = glm::vec3((delta.x >= 0.0f) ? ox : -ox, 0.0f, 0.0f);
            } else if (oy <= oz) {
                *outMtv = glm::vec3(0.0f, (delta.y >= 0.0f) ? oy : -oy, 0.0f);
            } else {
                *outMtv = glm::vec3(0.0f, 0.0f, (delta.z >= 0.0f) ? oz : -oz);
            }
        }
        return true;
    }

    if (const auto* otherSphere = dynamic_cast<const SphereCollider3D*>(&other)) {
        glm::vec3 sphereMtv(0.0f);
        if (!otherSphere->collides(*this, otherTransform, selfTransform, outMtv ? &sphereMtv : nullptr)) {
            return false;
        }
        if (outMtv) {
            *outMtv = -sphereMtv;
        }
        return true;
    }

    return false;
}

bool BoxCollider3D::raycast(
    const Transform& selfTransform,
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance,
    float& outDistance,
    glm::vec3& outNormal
) const {
    const float dirLen = glm::length(direction);
    if (dirLen < 1e-6f || maxDistance <= 0.0f) return false;
    const glm::vec3 dir = direction / dirLen;

    const glm::vec3 center = GetWorldCenter(selfTransform);
    const glm::vec3 half = GetWorldHalfExtents(selfTransform);
    const glm::vec3 bMin = center - half;
    const glm::vec3 bMax = center + half;

    float tMin = 0.0f;
    float tMax = maxDistance;
    glm::vec3 hitN(0.0f);

    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(dir[axis]) < 1e-6f) {
            if (origin[axis] < bMin[axis] || origin[axis] > bMax[axis]) {
                return false;
            }
        } else {
            float t1 = (bMin[axis] - origin[axis]) / dir[axis];
            float t2 = (bMax[axis] - origin[axis]) / dir[axis];
            glm::vec3 n1(0.0f);
            n1[axis] = -1.0f;
            glm::vec3 n2(0.0f);
            n2[axis] = 1.0f;
            if (t1 > t2) {
                std::swap(t1, t2);
                std::swap(n1, n2);
            }
            if (t1 > tMin) {
                tMin = t1;
                hitN = n1;
            }
            tMax = std::min(tMax, t2);
            if (tMin > tMax) {
                return false;
            }
        }
    }

    outDistance = tMin;
    outNormal = (glm::dot(hitN, hitN) > 0.5f) ? hitN : -dir;
    return true;
}
