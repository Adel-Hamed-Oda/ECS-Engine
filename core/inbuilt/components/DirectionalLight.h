#pragma once

#include <algorithm>
#include "LightSource.h"

struct DirectionalLight : public LightSource {
public:
    float shadowDistance = 30.0f;

    DirectionalLight(
        const glm::vec3& col = glm::vec3(1.0f),
        float inten = 1.0f,
        bool castShadows = true,
        float shadowDist = 30.0f
    )
        : LightSource(col, inten, castShadows),
          shadowDistance(std::max(1.0f, shadowDist)) {}
};
