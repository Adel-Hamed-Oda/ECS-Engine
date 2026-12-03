#include "core/rendering/Renderer.h"

#include <glad/gl.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <cstddef>
#include <string>
#include <glm/gtc/matrix_transform.hpp>

#include "core/inbuilt/components/LightSource.h"
#include "core/inbuilt/components/Transform.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/inbuilt/components/Camera.h"
#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/TextRenderer.h"
#include "core/inbuilt/components/ImageRenderer.h"
#include "core/rendering/font/Font.h"
#include "core/rendering/shader/Shader.h"

void Renderer::SetupRendering()
{
    if (!glad_glEnable) return;

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    // Configure alpha blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    FT_Library ftLib = static_cast<FT_Library>(ft);
    if (!ftLib && FT_Init_FreeType(&ftLib) == 0)
    {
        ft = ftLib;
        Font::ft = ftLib;
    }
}

void Renderer::RenderScene(
    Scene* scene,
    int viewportWidth,
    int viewportHeight,
    Entity cameraEntity
)
{
    if (!scene)
        return;

    float aspectRatio = (viewportHeight > 0)
        ? static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight)
        : 1.0f;

    Registry& registry = scene->GetRegistry();

    const Camera cam = (cameraEntity != NULL_ENTITY && registry.HasComponent<Camera>(cameraEntity))
        ? registry.GetComponent<Camera>(cameraEntity)
        : Camera();
    const Transform camTransform = (cameraEntity != NULL_ENTITY && registry.HasComponent<Transform>(cameraEntity))
        ? registry.GetComponent<Transform>(cameraEntity)
        : Transform();
    const glm::mat4 viewProj = cam.GetViewProjMatrix(&camTransform, aspectRatio);

    registry.ForEach<Transform, LightSource>([&](Entity, Transform& transform, LightSource& lightSource) {
        Light* light = new Light();
        light->lightSource = &lightSource;
        light->transform = &transform;
        lights.push_back(light);
    });

    registry.ForEach<Transform, MeshRenderer>([&](Entity, Transform& transform, MeshRenderer& meshRenderer) {
        meshRenderer.Draw(&transform, &camTransform, viewProj, lights);
    });

    // default orthographic projection for 2D rendering
    const glm::mat4 orthoProjection = glm::ortho(0.0f, static_cast<float>(viewportWidth), 0.0f, static_cast<float>(viewportHeight));

    // render screen-space images
    Enable2DState();
    registry.ForEach<Transform2D, ImageRenderer>([&](Entity, Transform2D& transform2D, ImageRenderer& imageRenderer) {
        imageRenderer.Draw(&transform2D, orthoProjection);
    });

    // render screen-space text
    Enable2DState();
    registry.ForEach<Transform2D, TextRenderer>([&](Entity, Transform2D& transform2D, TextRenderer& textRenderer) {
        textRenderer.Draw(&transform2D, orthoProjection);
    });

    Disable2DState();

    // Clean up lights
    for (Light* light : lights)
    {
        delete light;
    }
    lights.clear();
}

void Renderer::SendLights(const Shader* shader)
{
    if (!shader || !shader->IsValid()) return;

    const int maxLights = 256; // Maximum number of lights MUST BE A CONSTANT
    const int lightCount = static_cast<int>(std::min(lights.size(), static_cast<std::size_t>(maxLights)));

    shader->setInt("numLights", lightCount);

    for (int i = 0; i < lightCount; ++i)
    {
        Light* light = lights[i];

        const std::string prefix = "lights[" + std::to_string(i) + "].";

        shader->setVec3(prefix + "position", light->transform->position);
        shader->setVec3(prefix + "color", light->lightSource->color);
    }
}

void Renderer::Enable2DState()
{
    if (!screenspace2DStateSet)
    {
        GLboolean depthTestEnabled = glIsEnabled(GL_DEPTH_TEST);
        GLboolean depthWriteMask = GL_TRUE;
        glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWriteMask);
        depthEnabled = static_cast<unsigned char>(depthTestEnabled);
        depthMask = static_cast<unsigned char>(depthWriteMask);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        screenspace2DStateSet = true;
    }
}

void Renderer::Disable2DState()
{
    if (screenspace2DStateSet)
    {
        glDepthMask(static_cast<GLboolean>(depthMask));
        if (depthEnabled) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);
        screenspace2DStateSet = false;
    }
}
