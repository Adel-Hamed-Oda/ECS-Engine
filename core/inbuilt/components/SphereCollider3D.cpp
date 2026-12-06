#include "core/inbuilt/components/SphereCollider3D.h"

#include <algorithm>
#include <cmath>

#include "core/inbuilt/components/BoxCollider3D.h"

namespace {
constexpr float kMinOverlap = 1e-5f;
}

glm::vec3 SphereCollider3D::GetWorldCenter(const Transform& selfTransform) const {
    return glm::vec3(selfTransform.GetModelMatrix() * glm::vec4(offset, 1.0f));
}

float SphereCollider3D::GetWorldRadius(const Transform& selfTransform) const {
    const glm::vec3 s = glm::abs(selfTransform.GetWorldScale());
    const float maxScale = std::max(s.x, std::max(s.y, s.z));
    return std::max(0.001f, radius * maxScale);
}

bool SphereCollider3D::collides(
    const Collider3D& other,
    const Transform& selfTransform,
    const Transform& otherTransform,
    glm::vec3* outMtv
) const {
    const glm::vec3 centerA = GetWorldCenter(selfTransform);
    const float radA = GetWorldRadius(selfTransform);

    if (const auto* otherSphere = dynamic_cast<const SphereCollider3D*>(&other)) {
        const glm::vec3 delta = centerA - otherSphere->GetWorldCenter(otherTransform);
        const float distSq = glm::dot(delta, delta);
        const float rSum = radA + otherSphere->GetWorldRadius(otherTransform);
        if (distSq >= rSum * rSum) return false;

        const float dist = std::sqrt(distSq);
        const float depth = rSum - dist;
        if (depth <= kMinOverlap) return false;

        if (outMtv) {
            const glm::vec3 normal = (dist > kMinOverlap) ? (delta / dist) : glm::vec3(0.0f, 1.0f, 0.0f);
            *outMtv = normal * depth;
        }
        return true;
    }

    if (const auto* otherBox = dynamic_cast<const BoxCollider3D*>(&other)) {
        const glm::vec3 boxCenter = otherBox->GetWorldCenter(otherTransform);
        const glm::vec3 boxHalf = otherBox->GetWorldHalfExtents(otherTransform);
        const glm::vec3 closest = glm::clamp(centerA, boxCenter - boxHalf, boxCenter + boxHalf);
        const glm::vec3 diff = centerA - closest;
        const float distSq = glm::dot(diff, diff);

        if (distSq > 1e-10f) {
            if (distSq >= radA * radA) return false;
            const float dist = std::sqrt(distSq);
            const float depth = radA - dist;
            if (depth <= kMinOverlap) return false;

            if (outMtv) {
                *outMtv = (diff / dist) * depth;
            }
            return true;
        }

        // Sphere center lies inside the box: push out along nearest face
        const glm::vec3 d = centerA - boxCenter;
        const float px = boxHalf.x - std::abs(d.x);
        const float py = boxHalf.y - std::abs(d.y);
        const float pz = boxHalf.z - std::abs(d.z);

        if (outMtv) {
            if (px <= py && px <= pz) {
                *outMtv = glm::vec3((d.x >= 0.0f) ? 1.0f : -1.0f, 0.0f, 0.0f) * (radA + px);
            } else if (py <= pz) {
                *outMtv = glm::vec3(0.0f, (d.y >= 0.0f) ? 1.0f : -1.0f, 0.0f) * (radA + py);
            } else {
                *outMtv = glm::vec3(0.0f, 0.0f, (d.z >= 0.0f) ? 1.0f : -1.0f) * (radA + pz);
            }
        }
        return true;
    }

    return false;
}

bool SphereCollider3D::raycast(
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
    const float r = GetWorldRadius(selfTransform);
    const glm::vec3 oc = origin - center;

    const float b = glm::dot(oc, dir);
    const float c = glm::dot(oc, oc) - r * r;
    const float disc = b * b - c;
    if (disc < 0.0f) return false;

    const float sq = std::sqrt(disc);
    const float t = (-b - sq >= 0.0f) ? (-b - sq) : (-b + sq);
    if (t < 0.0f || t > maxDistance) return false;

    outDistance = t;
    const glm::vec3 n = (origin + dir * t) - center;
    outNormal = (glm::dot(n, n) > 1e-6f) ? glm::normalize(n) : -dir;
    return true;
}
