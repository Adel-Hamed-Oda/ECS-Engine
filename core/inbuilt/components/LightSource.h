#pragma once

#include <glm/glm.hpp>

struct LightSource {
public:
    glm::vec3 color = glm::vec3(1.0f);
    float intensity = 1.0f;
    bool cast_shadows = true;

    LightSource(const LightSource&) = default;
    LightSource& operator=(const LightSource&) = default;
    LightSource(LightSource&&) noexcept = default;
    LightSource& operator=(LightSource&&) noexcept = default;
    virtual ~LightSource() = default;

protected:
    LightSource(
        const glm::vec3& col = glm::vec3(1.0f),
        float inten = 1.0f,
        bool castShadows = true
    )
        : color(col), intensity(inten), cast_shadows(castShadows) {}
};
