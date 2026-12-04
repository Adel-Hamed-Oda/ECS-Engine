#pragma once

#include <glm/glm.hpp>

struct Fog {
public:
    glm::vec3 color = glm::vec3(0.75f, 0.80f, 0.86f);
    float density = 0.05f;
    bool enabled = true;

    Fog(
        const glm::vec3& col = glm::vec3(0.75f, 0.80f, 0.86f),
        float dens = 0.05f,
        bool isEnabled = true
    )
        : color(col), density(dens), enabled(isEnabled) {}
};
