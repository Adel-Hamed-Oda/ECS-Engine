#pragma once

#include <algorithm>
#include <glm/glm.hpp>

struct RigidBody {
public:
    float mass = 1.0f;
    bool useGravity = true;
    float gravity = -9.81f;
    glm::vec3 velocity = glm::vec3(0.0f);

    RigidBody(float mass = 1.0f, bool useGravity = true, float gravity = -9.81f)
        : mass(std::max(0.001f, mass)),
          useGravity(useGravity),
          gravity(gravity) {}
};
