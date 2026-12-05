#pragma once

#include <algorithm>
#include "LightSource.h"

struct SpotLight : public LightSource {
public:
    float range = 10.0f;
    float spotAngle = 45.0f;
    float innerSpotAngle = 30.0f;

    SpotLight(
        const glm::vec3& col = glm::vec3(1.0f),
        float inten = 1.0f,
        float rng = 10.0f,
        float outerAngleDeg = 45.0f,
        float innerAngleDeg = 30.0f,
        bool castShadows = true
    )
        : LightSource(col, inten, castShadows),
          range(std::max(0.01f, rng)),
          spotAngle(std::clamp(outerAngleDeg, 1.0f, 179.0f)),
          innerSpotAngle(std::clamp(innerAngleDeg, 0.0f, spotAngle)) {}
};
