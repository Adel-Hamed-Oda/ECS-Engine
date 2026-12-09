#include "core/inbuilt/systems/SkyboxRenderSystem.h"

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/Transform.h"
#include "core/rendering/Renderer.h"
#include "core/rendering/material/UnlitMaterial.h"
#include "core/rendering/mesh/Primitives.h"

namespace {

std::shared_ptr<UnlitMaterial> g_skyboxMaterial;
std::unordered_map<GLFWwindow*, std::unique_ptr<MeshRenderer>> g_skyboxRenderers;

} // namespace

void SkyboxRenderSystem::ShutdownResources() {
    g_skyboxRenderers.clear();
    g_skyboxMaterial.reset();
}

void SkyboxRenderSystem::DestroyWindowResources(void* glfwWindow) {
    if (!glfwWindow) return;
    g_skyboxRenderers.erase(static_cast<GLFWwindow*>(glfwWindow));
}

void SkyboxRenderSystem::apply(Registry&) {
    RenderPassContext& ctx = Renderer::GetRenderContext();
    ctx.activeFog = Fog(glm::vec3(0.0f), 0.0f, false);

    if (!ctx.camera.skybox_texture || !ctx.camera.skybox_texture->IsValid()) {
        return;
    }

    GLFWwindow* currentContext = glfwGetCurrentContext();
    if (!currentContext) return;

    if (!g_skyboxMaterial) {
        g_skyboxMaterial = std::make_shared<UnlitMaterial>();
    }

    auto& skyRenderer = g_skyboxRenderers[currentContext];
    if (!skyRenderer) {
        std::unique_ptr<Mesh> sphereMesh = Primitives::CreateSphere(
            1.0f,
            48,
            64,
            glm::vec4(1.0f),
            true
        );
        for (glm::vec2& uv : sphereMesh->uvs) {
            uv.y = std::clamp(uv.y, 0.002f, 0.998f);
        }
        skyRenderer = std::make_unique<MeshRenderer>(std::move(sphereMesh), g_skyboxMaterial);
    }

    g_skyboxMaterial->texture = ctx.camera.skybox_texture;

    Transform skyTransform;
    skyTransform.position = ctx.cameraTransform.GetWorldPosition();
    const float skyRadius = std::max(1.0f, (ctx.camera.nearPlane + ctx.camera.farPlane) * 0.5f);
    skyTransform.scale = glm::vec3(skyRadius);

    const GLboolean prevDepthTest = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    const std::vector<Light*> noLights;
    skyRenderer->Draw(&skyTransform, &ctx.cameraTransform, ctx.viewProj, noLights);

    glDepthMask(prevDepthMask);
    if (prevDepthTest) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
}
