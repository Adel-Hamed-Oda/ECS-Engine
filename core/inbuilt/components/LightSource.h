#pragma once

#include <glm/glm.hpp>

struct LightSource {
public:
    glm::vec3 color;
    float intensity;
    bool cast_shadows = true;

    LightSource(const glm::vec3& col, float inten, bool castShadows = true)
        : color(col), intensity(inten), cast_shadows(castShadows) {}
};