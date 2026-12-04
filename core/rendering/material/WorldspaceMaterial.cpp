#include "core/rendering/material/WorldspaceMaterial.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>

#include "core/rendering/Renderer.h"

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

        shader->setVec3(prefix + "position", light->transform->GetWorldPosition());
        shader->setVec3(prefix + "color", light->lightSource->color);
        shader->setFloat(prefix + "intensity", light->lightSource->intensity);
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
