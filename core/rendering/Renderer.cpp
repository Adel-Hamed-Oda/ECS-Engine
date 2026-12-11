#include "core/rendering/Renderer.h"
#include "Config.h"

#include <glad/gl.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <glm/gtc/matrix_transform.hpp>

#include "core/inbuilt/systems/ShadowMapSystem.h"
#include "core/inbuilt/systems/SkyboxRenderSystem.h"
#include "core/rendering/font/Font.h"

void Renderer::SetupRendering()
{
    if (!glad_glEnable) return;

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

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

void Renderer::ShutdownRendering()
{
    EndRenderPass();
    SkyboxRenderSystem::ShutdownResources();
    ShadowMapSystem::ShutdownResources();
}

void Renderer::CleanupWindowResources(void* glfwWindow)
{
    SkyboxRenderSystem::DestroyWindowResources(glfwWindow);
    ShadowMapSystem::DestroyWindowResources(glfwWindow);
}

void Renderer::BeginRenderPass(
    Scene* scene,
    int viewportWidth,
    int viewportHeight,
    Entity cameraEntity
)
{
    EndRenderPass();

    if (glad_glEnable && glad_glDisable)
    {
        if (Config::MSAA) glEnable(GL_MULTISAMPLE);
        else glDisable(GL_MULTISAMPLE);
    }

    passContext.viewportWidth = viewportWidth;
    passContext.viewportHeight = viewportHeight;
    passContext.cameraEntity = cameraEntity;

    const float aspectRatio = (viewportHeight > 0)
        ? static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight)
        : 1.0f;

    passContext.orthoProjection = glm::ortho(
        0.0f,
        static_cast<float>(viewportWidth),
        0.0f,
        static_cast<float>(viewportHeight)
    );

    if (scene)
    {
        Registry& registry = scene->GetRegistry();
        passContext.camera = (cameraEntity != NULL_ENTITY && registry.HasComponent<Camera>(cameraEntity))
            ? registry.GetComponent<Camera>(cameraEntity)
            : Camera();
        passContext.cameraTransform = (cameraEntity != NULL_ENTITY && registry.HasComponent<Transform>(cameraEntity))
            ? registry.GetComponent<Transform>(cameraEntity)
            : Transform();
        passContext.cameraFog = (cameraEntity != NULL_ENTITY && registry.HasComponent<Fog>(cameraEntity))
            ? registry.GetComponent<Fog>(cameraEntity)
            : Fog(glm::vec3(0.0f), 0.0f, false);
    }
    else
    {
        passContext.camera = Camera();
        passContext.cameraTransform = Transform();
        passContext.cameraFog = Fog(glm::vec3(0.0f), 0.0f, false);
    }

    passContext.viewProj = passContext.camera.GetViewProjMatrix(&passContext.cameraTransform, aspectRatio);
    passContext.activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
}

void Renderer::EndRenderPass()
{
    for (Light* light : passContext.lights)
    {
        delete light;
    }
    passContext.lights.clear();
    passContext.activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
    passContext.activeBoneMatrices = nullptr;
    ShadowMapSystem::ClearFrameState();
}

void Renderer::RenderScene(
    Scene* scene,
    int viewportWidth,
    int viewportHeight,
    Entity cameraEntity
)
{
    if (!scene) return;

    BeginRenderPass(scene, viewportWidth, viewportHeight, cameraEntity);
    scene->Render();
    EndRenderPass();
}

RenderPassContext& Renderer::GetRenderContext()
{
    return passContext;
}

int Renderer::GetShadowMapIndex(const LightSource* lightSource)
{
    return ShadowMapSystem::GetShadowMapIndex(lightSource);
}

float Renderer::GetShadowFarPlane(const LightSource* lightSource)
{
    return ShadowMapSystem::GetShadowFarPlane(lightSource);
}

glm::mat4 Renderer::GetLightSpaceMatrix(const LightSource* lightSource)
{
    return ShadowMapSystem::GetLightSpaceMatrix(lightSource);
}

const Fog& Renderer::GetActiveFog()
{
    return passContext.activeFog;
}

void Renderer::SetActiveBoneMatrices(const std::vector<glm::mat4>* matrices)
{
    passContext.activeBoneMatrices = matrices;
}

const std::vector<glm::mat4>* Renderer::GetActiveBoneMatrices()
{
    return passContext.activeBoneMatrices;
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
