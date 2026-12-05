#pragma once

#include <algorithm>
#include "LightSource.h"

struct PointLight : public LightSource {
public:
    float range = 10.0f;

    PointLight(
        const glm::vec3& col = glm::vec3(1.0f),
        float inten = 1.0f,
        float rng = 10.0f,
        bool castShadows = true
    )
        : LightSource(col, inten, castShadows),
          range(std::max(0.01f, rng)) {}
};
