#pragma once

#include <memory>
#include <vector>

#include "core/rendering/shader/Shader.h"
#include "core/inbuilt/components/Transform.h"
#include "core/inbuilt/components/Camera.h"
#include "core/inbuilt/components/LightSource.h"
#include "Material.h"

struct Light {
    Transform* transform = nullptr;
    LightSource* lightSource = nullptr;
};

class WorldspaceMaterial : public Material {
public:
    explicit WorldspaceMaterial(std::shared_ptr<Shader> shader) : Material(shader) {}
    ~WorldspaceMaterial() override = default;

    virtual void ApplyMaterial(
        const Transform* transform,
        const Transform* cameraTransform,
        const glm::mat4& viewProj,
        const std::vector<Light*>& lights
    ) = 0;

    virtual bool IsTransparent() const { return false; }

    void SendLightsToShader(const std::vector<Light*>& lights) const;

    bool SetupCoreUniforms(
        const Transform* transform,
        const Transform* cameraTransform,
        const glm::mat4& viewProj
    ) const;

    bool SetupCoreUniforms(
        const Transform* transform,
        const Transform* cameraTransform,
        const Camera* camera,
        const float aspectRatio
    ) const;
};
