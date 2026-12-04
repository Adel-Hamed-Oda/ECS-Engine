#include "core/rendering/Renderer.h"
#include "Config.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <glm/gtc/matrix_transform.hpp>

#include "core/inbuilt/components/LightSource.h"
#include "core/inbuilt/components/Transform.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/inbuilt/components/Camera.h"
#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/TextRenderer.h"
#include "core/inbuilt/components/ImageRenderer.h"
#include "core/rendering/font/Font.h"
#include "core/rendering/mesh/Primitives.h"
#include "core/rendering/shader/Shader.h"
#include "core/rendering/texture/Texture.h"
#include "core/rendering/material/UnlitMaterial.h"

namespace {

constexpr int SHADOW_MAP_SIZE = 1024;
constexpr float SHADOW_NEAR_PLANE = 0.1f;
constexpr float SHADOW_FAR_PLANE = 100.0f;

std::array<unsigned int, Renderer::MAX_SHADOW_LIGHTS> g_shadowCubemaps = {};
std::unordered_map<GLFWwindow*, unsigned int> g_shadowFBOs;
std::unordered_map<const LightSource*, int> g_lightShadowIndices;
std::unique_ptr<Shader> g_shadowDepthShader;

std::shared_ptr<UnlitMaterial> g_skyboxMaterial;
std::unordered_map<GLFWwindow*, std::unique_ptr<MeshRenderer>> g_skyboxRenderers;
Fog g_activeFog(glm::vec3(0.0f), 0.0f, false);

const std::string g_shadowDepthVertShader = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;

    uniform mat4 model;
    uniform mat4 lightSpaceMatrix;

    out vec3 FragPos;

    void main() {
        vec4 worldPos = model * vec4(aPos, 1.0);
        FragPos = worldPos.xyz;
        gl_Position = lightSpaceMatrix * worldPos;
    }
)";

const std::string g_shadowDepthFragShader = R"(
    #version 330 core
    in vec3 FragPos;

    uniform vec3 lightPos;
    uniform float farPlane;

    void main() {
        float lightDistance = length(FragPos - lightPos);
        gl_FragDepth = lightDistance / farPlane;
    }
)";

} // namespace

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
    g_skyboxRenderers.clear();
    g_skyboxMaterial.reset();
    g_shadowDepthShader.reset();
    g_lightShadowIndices.clear();

    if (glad_glDeleteTextures)
    {
        for (unsigned int& cubemapID : g_shadowCubemaps)
        {
            if (cubemapID != 0)
            {
                glDeleteTextures(1, &cubemapID);
                cubemapID = 0;
            }
        }
    }

    g_shadowFBOs.clear();
    g_activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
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

    if (glad_glEnable && glad_glDisable)
    {
        if (Config::MSAA) glEnable(GL_MULTISAMPLE);
        else glDisable(GL_MULTISAMPLE);
    }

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
    const Fog cameraFog = (cameraEntity != NULL_ENTITY && registry.HasComponent<Fog>(cameraEntity))
        ? registry.GetComponent<Fog>(cameraEntity)
        : Fog(glm::vec3(0.0f), 0.0f, false);
    const glm::mat4 viewProj = cam.GetViewProjMatrix(&camTransform, aspectRatio);

    registry.ForEach<Transform, LightSource>([&](Entity, Transform& transform, LightSource& lightSource) {
        Light* light = new Light();
        light->lightSource = &lightSource;
        light->transform = &transform;
        lights.push_back(light);
    });

    RenderShadowMaps(registry);

    g_activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
    RenderSkybox(cam, camTransform, viewProj);

    g_activeFog = cameraFog;
    BindShadowCubemaps();

    registry.ForEach<Transform, MeshRenderer>([&](Entity, Transform& transform, MeshRenderer& meshRenderer) {
        meshRenderer.Draw(&transform, &camTransform, viewProj, lights);
    });

    UnbindShadowCubemaps();
    g_activeFog = Fog(glm::vec3(0.0f), 0.0f, false);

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
        if (!light || !light->transform || !light->lightSource) continue;

        const std::string prefix = "lights[" + std::to_string(i) + "].";

        shader->setVec3(prefix + "position", light->transform->GetWorldPosition());
        shader->setVec3(prefix + "color", light->lightSource->color);
        shader->setFloat(prefix + "intensity", light->lightSource->intensity);
    }
}

int Renderer::GetShadowMapIndex(const LightSource* lightSource)
{
    if (!lightSource || !lightSource->cast_shadows) return -1;

    auto it = g_lightShadowIndices.find(lightSource);
    if (it == g_lightShadowIndices.end()) return -1;
    return it->second;
}

float Renderer::GetShadowFarPlane()
{
    return SHADOW_FAR_PLANE;
}

const Fog& Renderer::GetActiveFog()
{
    return g_activeFog;
}

void Renderer::RenderSkybox(
    const Camera& cam,
    const Transform& camTransform,
    const glm::mat4& viewProj
)
{
    if (!cam.skybox_texture || !cam.skybox_texture->IsValid()) return;

    GLFWwindow* currentContext = glfwGetCurrentContext();
    if (!currentContext) return;

    if (!g_skyboxMaterial)
    {
        g_skyboxMaterial = std::make_shared<UnlitMaterial>();
    }

    auto& skyRenderer = g_skyboxRenderers[currentContext];
    if (!skyRenderer)
    {
        std::unique_ptr<Mesh> sphereMesh = Primitives::CreateSphere(
            1.0f,
            48,
            64,
            glm::vec4(1.0f),
            true
        );
        for (glm::vec2& uv : sphereMesh->uvs)
        {
            uv.y = std::clamp(uv.y, 0.002f, 0.998f);
        }
        skyRenderer = std::make_unique<MeshRenderer>(std::move(sphereMesh), g_skyboxMaterial);
    }

    g_skyboxMaterial->texture = cam.skybox_texture;

    Transform skyTransform;
    skyTransform.position = camTransform.GetWorldPosition();
    const float skyRadius = std::max(1.0f, (cam.nearPlane + cam.farPlane) * 0.5f);
    skyTransform.scale = glm::vec3(skyRadius);

    const GLboolean prevDepthTest = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    const std::vector<Light*> noLights;
    skyRenderer->Draw(&skyTransform, &camTransform, viewProj, noLights);

    glDepthMask(prevDepthMask);
    if (prevDepthTest) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
}

void Renderer::EnsureShadowResources()
{
    if (!glad_glGenTextures) return;

    for (unsigned int& cubemapID : g_shadowCubemaps)
    {
        if (cubemapID != 0) continue;

        glGenTextures(1, &cubemapID);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapID);
        for (unsigned int face = 0; face < 6; ++face)
        {
            glTexImage2D(
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
                0,
                GL_DEPTH_COMPONENT24,
                SHADOW_MAP_SIZE,
                SHADOW_MAP_SIZE,
                0,
                GL_DEPTH_COMPONENT,
                GL_FLOAT,
                nullptr
            );
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    }

    if (!g_shadowDepthShader || !g_shadowDepthShader->IsValid())
    {
        g_shadowDepthShader = std::make_unique<Shader>(g_shadowDepthVertShader, g_shadowDepthFragShader);
    }
}

unsigned int Renderer::GetShadowFBOForCurrentContext()
{
    if (!glad_glGenFramebuffers) return 0;

    GLFWwindow* currentContext = glfwGetCurrentContext();
    if (!currentContext) return 0;

    auto it = g_shadowFBOs.find(currentContext);
    if (it != g_shadowFBOs.end() && it->second != 0)
    {
        return it->second;
    }

    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    g_shadowFBOs[currentContext] = fbo;
    return fbo;
}

void Renderer::RenderShadowMaps(Registry& registry)
{
    g_lightShadowIndices.clear();
    if (!glad_glBindFramebuffer) return;

    EnsureShadowResources();

    std::array<const Light*, MAX_SHADOW_LIGHTS> shadowLights = {};
    int shadowCount = 0;
    for (const Light* light : lights)
    {
        if (!light || !light->transform || !light->lightSource) continue;

        if (light->lightSource->cast_shadows && shadowCount < MAX_SHADOW_LIGHTS)
        {
            g_lightShadowIndices[light->lightSource] = shadowCount;
            shadowLights[static_cast<std::size_t>(shadowCount)] = light;
            ++shadowCount;
        }
    }

    if (shadowCount == 0 || !g_shadowDepthShader || !g_shadowDepthShader->IsValid())
    {
        return;
    }

    const unsigned int shadowFBO = GetShadowFBOForCurrentContext();
    if (shadowFBO == 0) return;

    GLint prevViewport[4] = { 0, 0, 0, 0 };
    glGetIntegerv(GL_VIEWPORT, prevViewport);
    const GLboolean prevDepthTest = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    g_shadowDepthShader->use();
    const glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, SHADOW_NEAR_PLANE, SHADOW_FAR_PLANE);

    for (int s = 0; s < shadowCount; ++s)
    {
        const Light* light = shadowLights[static_cast<std::size_t>(s)];
        const unsigned int cubemapID = g_shadowCubemaps[static_cast<std::size_t>(s)];
        if (!light || cubemapID == 0) continue;

        const glm::vec3 lightPos = light->transform->GetWorldPosition();
        const std::array<glm::mat4, 6> shadowTransforms = {
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3( 1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3( 0.0f,  1.0f,  0.0f), glm::vec3(0.0f,  0.0f,  1.0f)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3( 0.0f, -1.0f,  0.0f), glm::vec3(0.0f,  0.0f, -1.0f)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3( 0.0f,  0.0f,  1.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3( 0.0f,  0.0f, -1.0f), glm::vec3(0.0f, -1.0f,  0.0f))
        };

        g_shadowDepthShader->setVec3("lightPos", lightPos);
        g_shadowDepthShader->setFloat("farPlane", SHADOW_FAR_PLANE);

        for (unsigned int face = 0; face < 6; ++face)
        {
            glFramebufferTexture2D(
                GL_FRAMEBUFFER,
                GL_DEPTH_ATTACHMENT,
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
                cubemapID,
                0
            );
            glClear(GL_DEPTH_BUFFER_BIT);

            g_shadowDepthShader->setMat4("lightSpaceMatrix", shadowTransforms[face]);

            registry.ForEach<Transform, MeshRenderer>([&](Entity, Transform& transform, MeshRenderer& meshRenderer) {
                if (dynamic_cast<const UnlitMaterial*>(meshRenderer.material.get()) != nullptr)
                {
                    return;
                }
                g_shadowDepthShader->setMat4("model", transform.GetModelMatrix());
                meshRenderer.DrawGeometry();
            });
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glDepthMask(prevDepthMask);
    if (prevDepthTest) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
}

void Renderer::BindShadowCubemaps()
{
    for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
    {
        const unsigned int cubemapID = g_shadowCubemaps[static_cast<std::size_t>(i)];
        if (cubemapID != 0)
        {
            Texture::BindCubemap(
                cubemapID,
                SHADOW_TEXTURE_UNIT_START + static_cast<unsigned int>(i)
            );
        }
    }
}

void Renderer::UnbindShadowCubemaps()
{
    for (int i = 0; i < MAX_SHADOW_LIGHTS; ++i)
    {
        Texture::UnbindCubemap(
            SHADOW_TEXTURE_UNIT_START + static_cast<unsigned int>(i)
        );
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
