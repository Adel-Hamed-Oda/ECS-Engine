#include "core/rendering/material/WorldspaceMaterial.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <string>

#include "core/rendering/Renderer.h"
#include "core/inbuilt/components/PointLight.h"
#include "core/inbuilt/components/DirectionalLight.h"
#include "core/inbuilt/components/SpotLight.h"

void WorldspaceMaterial::SendLightsToShader(const std::vector<Light*>& lights) const
{
    if (!shader || !shader->IsValid()) return;

    const int maxLights = 256; // Maximum number of lights MUST BE A CONSTANT
    const int lightCount = static_cast<int>(std::min(lights.size(), static_cast<std::size_t>(maxLights)));

    shader->setInt("numLights", lightCount);

    for (int i = 0; i < lightCount; ++i)
    {
        Light* light = lights[i];
        if (!light || !light->transform || !light->lightSource) continue;

        const std::string prefix = "lights[" + std::to_string(i) + "].";
        const LightSource* src = light->lightSource;

        shader->setVec3(prefix + "position", light->transform->GetWorldPosition());
        shader->setVec3(prefix + "direction", light->transform->Forward());
        shader->setVec3(prefix + "color", src->color);
        shader->setFloat(prefix + "intensity", src->intensity);

        if (const auto* pointLight = dynamic_cast<const PointLight*>(src))
        {
            shader->setInt(prefix + "type", 0);
            shader->setFloat(prefix + "range", pointLight->range);
            shader->setFloat(prefix + "innerCutoff", -1.0f);
            shader->setFloat(prefix + "outerCutoff", -1.0f);
        }
        else if (const auto* spotLight = dynamic_cast<const SpotLight*>(src))
        {
            const float outerDeg = std::clamp(spotLight->spotAngle, 1.0f, 179.0f);
            const float innerDeg = std::clamp(spotLight->innerSpotAngle, 0.0f, outerDeg);
            shader->setInt(prefix + "type", 2);
            shader->setFloat(prefix + "range", spotLight->range);
            shader->setFloat(prefix + "innerCutoff", std::cos(glm::radians(innerDeg * 0.5f)));
            shader->setFloat(prefix + "outerCutoff", std::cos(glm::radians(outerDeg * 0.5f)));
        }
        else
        {
            shader->setInt(prefix + "type", 1);
            shader->setFloat(prefix + "range", 0.0f);
            shader->setFloat(prefix + "innerCutoff", -1.0f);
            shader->setFloat(prefix + "outerCutoff", -1.0f);
        }
    }
}

bool WorldspaceMaterial::SetupCoreUniforms(
    const Transform* transform,
    const Transform* cameraTransform,
    const glm::mat4& viewProj
) const
{
    if (!transform || !shader || !shader->IsValid()) return false;

    if (!cameraTransform)
    {
        std::cerr << "ERROR::MATERIAL::NO_MAIN_CAMERA" << std::endl;
        return false;
    }

    shader->use();

    shader->setMat4("model", transform->GetModelMatrix());
    shader->setMat4("viewproj", viewProj);
    shader->setVec3("viewingPosition", cameraTransform->GetWorldPosition());

    const Fog& fog = Renderer::GetActiveFog();
    shader->setBool("fog.enabled", fog.enabled);
    shader->setVec3("fog.color", fog.color);
    shader->setFloat("fog.density", fog.density);

    return true;
}

bool WorldspaceMaterial::SetupCoreUniforms(
    const Transform* transform,
    const Transform* cameraTransform,
    const Camera* camera,
    const float aspectRatio
) const
{
    if (!camera || !cameraTransform)
    {
        std::cerr << "ERROR::MATERIAL::NO_MAIN_CAMERA" << std::endl;
        return false;
    }

    return SetupCoreUniforms(transform, cameraTransform, camera->GetViewProjMatrix(cameraTransform, aspectRatio));
}
