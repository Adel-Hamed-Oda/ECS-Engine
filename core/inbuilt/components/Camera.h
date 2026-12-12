#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Transform.h"
#include "core/rendering/texture/Texture.h"

struct Camera {
public:
    float fov = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
    Texture* skybox_texture = nullptr;

    // Orthographic mode (no perspective: far things are not smaller). Off by default.
    // orthoHeight = how many world units are visible from the bottom to the top of the screen.
    bool orthographic = false;
    float orthoHeight = 10.0f;

    Camera(
        float fov = 45.0f,
        float nearPlane = 0.1f,
        float farPlane = 1000.0f,
        Texture* skyboxTexture = nullptr
    )
        : fov(fov), nearPlane(nearPlane), farPlane(farPlane), skybox_texture(skyboxTexture) {}

    ~Camera() = default;

    glm::mat4 GetViewMatrix(const Transform* transform) const
    {
        if (!transform) return glm::mat4(1.0f);

        glm::vec3 pos = transform->GetWorldPosition();
        glm::mat4 invRotation = glm::transpose(transform->GetRotationMatrix());

        return glm::translate(invRotation, -pos);
    }

    glm::mat4 GetProjectionMatrix(float aspectRatio) const
    {
        if (orthographic)
        {
            float halfHeight = orthoHeight * 0.5f;
            float halfWidth = halfHeight * aspectRatio;
            return glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, nearPlane, farPlane);
        }
        return glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
    }

    glm::mat4 GetViewProjMatrix(const Transform* transform, float aspectRatio) const
    {
        if (!transform) return glm::mat4(1.0f);
        glm::mat4 view = GetViewMatrix(transform);
        glm::mat4 projection = GetProjectionMatrix(aspectRatio);

        return projection * view;
    }
};