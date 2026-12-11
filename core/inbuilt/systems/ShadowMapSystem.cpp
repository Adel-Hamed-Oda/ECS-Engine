#include "core/inbuilt/systems/ShadowMapSystem.h"

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <glm/gtc/matrix_transform.hpp>

#include "core/inbuilt/components/DirectionalLight.h"
#include "core/inbuilt/components/LightSource.h"
#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/PointLight.h"
#include "core/inbuilt/components/SpotLight.h"
#include "core/inbuilt/components/Transform.h"
#include "core/rendering/Renderer.h"
#include "core/rendering/material/UnlitMaterial.h"
#include "core/rendering/shader/Shader.h"
#include "core/rendering/texture/Texture.h"

namespace {

constexpr int SHADOW_MAP_SIZE = 1024;
constexpr float SHADOW_NEAR_PLANE = 0.1f;
constexpr float SHADOW_FAR_PLANE = 100.0f;

std::array<unsigned int, Renderer::MAX_SHADOW_LIGHTS> g_shadowCubemaps = {};
std::array<unsigned int, Renderer::MAX_2D_SHADOW_LIGHTS> g_dirSpotShadowMaps = {};
std::unordered_map<GLFWwindow*, unsigned int> g_shadowFBOs;
std::unordered_map<const LightSource*, int> g_pointShadowIndices;
std::unordered_map<const LightSource*, int> g_dirSpotShadowIndices;
std::unordered_map<const LightSource*, float> g_pointShadowFarPlanes;
std::unordered_map<const LightSource*, glm::mat4> g_lightSpaceMatrices;
std::unique_ptr<Shader> g_shadowDepthShader;
std::unique_ptr<Shader> g_dirSpotShadowDepthShader;

glm::mat4 SafeLookAt(const glm::vec3& eye, const glm::vec3& target) {
    glm::vec3 dir = target - eye;
    const float len = glm::length(dir);
    if (len < 0.0001f) {
        return glm::lookAt(eye, eye + glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    dir /= len;
    const glm::vec3 up = (std::abs(dir.y) > 0.99f) ? glm::vec3(0.0f, 0.0f, -1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    return glm::lookAt(eye, target, up);
}

const std::string g_dirSpotShadowDepthVertShader = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 5) in ivec4 aBoneIDs;
    layout (location = 6) in vec4 aBoneWeights;

    uniform mat4 model;
    uniform mat4 lightSpaceMatrix;
    uniform bool useSkinning;
    uniform mat4 boneMatrices[128];

    void main() {
        vec4 localPos = vec4(aPos, 1.0);
        if (useSkinning) {
            mat4 skinMat = mat4(0.0);
            float totalW = 0.0;
            for (int i = 0; i < 4; ++i) {
                int id = aBoneIDs[i];
                float w = aBoneWeights[i];
                if (id >= 0 && id < 128 && w > 0.0) {
                    skinMat += boneMatrices[id] * w;
                    totalW += w;
                }
            }
            if (totalW > 0.0001) {
                localPos = skinMat * localPos;
            }
        }
        gl_Position = lightSpaceMatrix * model * localPos;
    }
)";

const std::string g_dirSpotShadowDepthFragShader = R"(
    #version 330 core
    void main() {}
)";

const std::string g_shadowDepthVertShader = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 5) in ivec4 aBoneIDs;
    layout (location = 6) in vec4 aBoneWeights;

    uniform mat4 model;
    uniform mat4 lightSpaceMatrix;
    uniform bool useSkinning;
    uniform mat4 boneMatrices[128];

    out vec3 FragPos;

    void main() {
        vec4 localPos = vec4(aPos, 1.0);
        if (useSkinning) {
            mat4 skinMat = mat4(0.0);
            float totalW = 0.0;
            for (int i = 0; i < 4; ++i) {
                int id = aBoneIDs[i];
                float w = aBoneWeights[i];
                if (id >= 0 && id < 128 && w > 0.0) {
                    skinMat += boneMatrices[id] * w;
                    totalW += w;
                }
            }
            if (totalW > 0.0001) {
                localPos = skinMat * localPos;
            }
        }
        vec4 worldPos = model * localPos;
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

void EnsureShadowResources() {
    if (!glad_glGenTextures) return;

    for (unsigned int& cubemapID : g_shadowCubemaps) {
        if (cubemapID != 0) continue;

        glGenTextures(1, &cubemapID);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapID);
        for (unsigned int face = 0; face < 6; ++face) {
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

    const float borderColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    for (unsigned int& texID : g_dirSpotShadowMaps) {
        if (texID != 0) continue;

        glGenTextures(1, &texID);
        glBindTexture(GL_TEXTURE_2D, texID);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_DEPTH_COMPONENT24,
            SHADOW_MAP_SIZE,
            SHADOW_MAP_SIZE,
            0,
            GL_DEPTH_COMPONENT,
            GL_FLOAT,
            nullptr
        );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    if (!g_shadowDepthShader || !g_shadowDepthShader->IsValid()) {
        g_shadowDepthShader = std::make_unique<Shader>(g_shadowDepthVertShader, g_shadowDepthFragShader);
    }

    if (!g_dirSpotShadowDepthShader || !g_dirSpotShadowDepthShader->IsValid()) {
        g_dirSpotShadowDepthShader = std::make_unique<Shader>(g_dirSpotShadowDepthVertShader, g_dirSpotShadowDepthFragShader);
    }
}

unsigned int GetShadowFBOForCurrentContext() {
    if (!glad_glGenFramebuffers) return 0;

    GLFWwindow* currentContext = glfwGetCurrentContext();
    if (!currentContext) return 0;

    auto it = g_shadowFBOs.find(currentContext);
    if (it != g_shadowFBOs.end() && it->second != 0) {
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

} // namespace

void ShadowMapSystem::ClearFrameState() {
    g_pointShadowIndices.clear();
    g_dirSpotShadowIndices.clear();
    g_pointShadowFarPlanes.clear();
    g_lightSpaceMatrices.clear();
}

void ShadowMapSystem::ShutdownResources() {
    g_shadowDepthShader.reset();
    g_dirSpotShadowDepthShader.reset();
    ClearFrameState();

    if (glad_glDeleteTextures) {
        for (unsigned int& cubemapID : g_shadowCubemaps) {
            if (cubemapID != 0) {
                glDeleteTextures(1, &cubemapID);
                cubemapID = 0;
            }
        }
        for (unsigned int& texID : g_dirSpotShadowMaps) {
            if (texID != 0) {
                glDeleteTextures(1, &texID);
                texID = 0;
            }
        }
    }

    g_shadowFBOs.clear();
}

void ShadowMapSystem::DestroyWindowResources(void* glfwWindow) {
    if (!glfwWindow) return;
    GLFWwindow* win = static_cast<GLFWwindow*>(glfwWindow);
    auto it = g_shadowFBOs.find(win);
    if (it != g_shadowFBOs.end()) {
        if (it->second != 0 && glad_glDeleteFramebuffers) {
            glDeleteFramebuffers(1, &it->second);
        }
        g_shadowFBOs.erase(it);
    }
}

void ShadowMapSystem::apply(Registry& registry) {
    ClearFrameState();
    if (!glad_glBindFramebuffer) return;

    const RenderPassContext& ctx = Renderer::GetRenderContext();
    EnsureShadowResources();

    std::array<const Light*, Renderer::MAX_SHADOW_LIGHTS> pointShadowLights = {};
    int pointShadowCount = 0;

    std::array<const Light*, Renderer::MAX_2D_SHADOW_LIGHTS> dirSpotShadowLights = {};
    int dirSpotShadowCount = 0;

    for (const Light* light : ctx.lights) {
        if (!light || !light->transform || !light->lightSource || !light->lightSource->cast_shadows) continue;

        if (const auto* pointLight = dynamic_cast<const PointLight*>(light->lightSource)) {
            if (pointShadowCount < Renderer::MAX_SHADOW_LIGHTS) {
                g_pointShadowIndices[light->lightSource] = pointShadowCount;
                g_pointShadowFarPlanes[light->lightSource] = std::max(1.0f, pointLight->range);
                pointShadowLights[static_cast<std::size_t>(pointShadowCount)] = light;
                ++pointShadowCount;
            }
        } else if (dirSpotShadowCount < Renderer::MAX_2D_SHADOW_LIGHTS) {
            g_dirSpotShadowIndices[light->lightSource] = dirSpotShadowCount;
            dirSpotShadowLights[static_cast<std::size_t>(dirSpotShadowCount)] = light;
            ++dirSpotShadowCount;
        }
    }

    if (pointShadowCount == 0 && dirSpotShadowCount == 0) {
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

    auto drawShadowCasters = [&](const Shader* depthShader) {
        registry.ForEach<Transform, MeshRenderer>([&](Entity, Transform& transform, MeshRenderer& meshRenderer) {
            if (dynamic_cast<const UnlitMaterial*>(meshRenderer.material.get()) != nullptr) {
                return;
            }
            if (meshRenderer.material && meshRenderer.material->IsTransparent()) {
                return;
            }
            depthShader->setMat4("model", transform.GetModelMatrix());

            const bool useSkinned = meshRenderer.mesh &&
                meshRenderer.mesh->HasSkinning() &&
                meshRenderer.boneMatrices &&
                !meshRenderer.boneMatrices->empty();
            depthShader->setBool("useSkinning", useSkinned);
            if (useSkinned) {
                const int boneCount = static_cast<int>(std::min<std::size_t>(meshRenderer.boneMatrices->size(), 128));
                depthShader->setMat4Array("boneMatrices", meshRenderer.boneMatrices->data(), boneCount);
            }

            meshRenderer.DrawGeometry();
        });
    };

    if (pointShadowCount > 0 && g_shadowDepthShader && g_shadowDepthShader->IsValid()) {
        g_shadowDepthShader->use();

        for (int s = 0; s < pointShadowCount; ++s) {
            const Light* light = pointShadowLights[static_cast<std::size_t>(s)];
            const unsigned int cubemapID = g_shadowCubemaps[static_cast<std::size_t>(s)];
            if (!light || cubemapID == 0) continue;

            const float farPlane = GetShadowFarPlane(light->lightSource);
            const glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, SHADOW_NEAR_PLANE, farPlane);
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
            g_shadowDepthShader->setFloat("farPlane", farPlane);

            for (unsigned int face = 0; face < 6; ++face) {
                glFramebufferTexture2D(
                    GL_FRAMEBUFFER,
                    GL_DEPTH_ATTACHMENT,
                    GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
                    cubemapID,
                    0
                );
                glClear(GL_DEPTH_BUFFER_BIT);

                g_shadowDepthShader->setMat4("lightSpaceMatrix", shadowTransforms[face]);
                drawShadowCasters(g_shadowDepthShader.get());
            }
        }
    }

    if (dirSpotShadowCount > 0 && g_dirSpotShadowDepthShader && g_dirSpotShadowDepthShader->IsValid()) {
        g_dirSpotShadowDepthShader->use();

        for (int s = 0; s < dirSpotShadowCount; ++s) {
            const Light* light = dirSpotShadowLights[static_cast<std::size_t>(s)];
            const unsigned int texID = g_dirSpotShadowMaps[static_cast<std::size_t>(s)];
            if (!light || texID == 0) continue;

            glm::mat4 lightSpaceMatrix(1.0f);
            const glm::vec3 lightDir = glm::normalize(light->transform->Forward());

            if (const auto* dirLight = dynamic_cast<const DirectionalLight*>(light->lightSource)) {
                const float d = std::max(1.0f, dirLight->shadowDistance);
                const glm::vec3 focus = ctx.cameraTransform.GetWorldPosition();
                const glm::mat4 lightView = SafeLookAt(focus - lightDir * d, focus);
                const glm::mat4 lightProj = glm::ortho(-d, d, -d, d, 0.1f, d * 2.5f);
                lightSpaceMatrix = lightProj * lightView;
            } else if (const auto* spotLight = dynamic_cast<const SpotLight*>(light->lightSource)) {
                const glm::vec3 lightPos = light->transform->GetWorldPosition();
                const float fovDeg = std::clamp(spotLight->spotAngle, 1.0f, 179.0f);
                const float farPlane = std::max(1.0f, spotLight->range);
                const glm::mat4 lightView = SafeLookAt(lightPos, lightPos + lightDir);
                const glm::mat4 lightProj = glm::perspective(glm::radians(fovDeg), 1.0f, SHADOW_NEAR_PLANE, farPlane);
                lightSpaceMatrix = lightProj * lightView;
            }

            g_lightSpaceMatrices[light->lightSource] = lightSpaceMatrix;

            glFramebufferTexture2D(
                GL_FRAMEBUFFER,
                GL_DEPTH_ATTACHMENT,
                GL_TEXTURE_2D,
                texID,
                0
            );
            glClear(GL_DEPTH_BUFFER_BIT);

            g_dirSpotShadowDepthShader->setMat4("lightSpaceMatrix", lightSpaceMatrix);
            drawShadowCasters(g_dirSpotShadowDepthShader.get());
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glDepthMask(prevDepthMask);
    if (prevDepthTest) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
}

void ShadowMapSystem::BindShadowMaps() {
    for (int i = 0; i < Renderer::MAX_SHADOW_LIGHTS; ++i) {
        const unsigned int cubemapID = g_shadowCubemaps[static_cast<std::size_t>(i)];
        if (cubemapID != 0) {
            Texture::BindCubemap(
                cubemapID,
                Renderer::SHADOW_TEXTURE_UNIT_START + static_cast<unsigned int>(i)
            );
        }
    }

    for (int i = 0; i < Renderer::MAX_2D_SHADOW_LIGHTS; ++i) {
        const unsigned int texID = g_dirSpotShadowMaps[static_cast<std::size_t>(i)];
        if (texID != 0) {
            glActiveTexture(GL_TEXTURE0 + Renderer::SHADOW_2D_TEXTURE_UNIT_START + static_cast<unsigned int>(i));
            glBindTexture(GL_TEXTURE_2D, texID);
        }
    }
}

void ShadowMapSystem::UnbindShadowMaps() {
    for (int i = 0; i < Renderer::MAX_SHADOW_LIGHTS; ++i) {
        Texture::UnbindCubemap(
            Renderer::SHADOW_TEXTURE_UNIT_START + static_cast<unsigned int>(i)
        );
    }

    for (int i = 0; i < Renderer::MAX_2D_SHADOW_LIGHTS; ++i) {
        glActiveTexture(GL_TEXTURE0 + Renderer::SHADOW_2D_TEXTURE_UNIT_START + static_cast<unsigned int>(i));
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

int ShadowMapSystem::GetShadowMapIndex(const LightSource* lightSource) {
    if (!lightSource || !lightSource->cast_shadows) return -1;

    if (dynamic_cast<const PointLight*>(lightSource) != nullptr) {
        auto it = g_pointShadowIndices.find(lightSource);
        return (it != g_pointShadowIndices.end()) ? it->second : -1;
    }

    auto it = g_dirSpotShadowIndices.find(lightSource);
    return (it != g_dirSpotShadowIndices.end()) ? it->second : -1;
}

float ShadowMapSystem::GetShadowFarPlane(const LightSource* lightSource) {
    if (dynamic_cast<const PointLight*>(lightSource) != nullptr) {
        auto it = g_pointShadowFarPlanes.find(lightSource);
        if (it != g_pointShadowFarPlanes.end()) {
            return it->second;
        }
    }
    return SHADOW_FAR_PLANE;
}

glm::mat4 ShadowMapSystem::GetLightSpaceMatrix(const LightSource* lightSource) {
    if (!lightSource) return glm::mat4(1.0f);

    auto it = g_lightSpaceMatrices.find(lightSource);
    return (it != g_lightSpaceMatrices.end()) ? it->second : glm::mat4(1.0f);
}
