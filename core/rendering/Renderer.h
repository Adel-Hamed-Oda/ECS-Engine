#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "core/scenes/Scene.h"
#include "core/inbuilt/components/Camera.h"
#include "core/inbuilt/components/Fog.h"
#include "core/inbuilt/components/Transform.h"
#include "core/rendering/material/WorldspaceMaterial.h"

class Shader;
struct LightSource;

struct RenderPassContext {
    int viewportWidth = 1920;
    int viewportHeight = 1080;
    Entity cameraEntity = NULL_ENTITY;
    Camera camera;
    Transform cameraTransform;
    Fog cameraFog = Fog(glm::vec3(0.0f), 0.0f, false);
    glm::mat4 viewProj = glm::mat4(1.0f);
    glm::mat4 orthoProjection = glm::mat4(1.0f);
    std::vector<Light*> lights;
    Fog activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
    const std::vector<glm::mat4>* activeBoneMatrices = nullptr;
};

class Renderer
{
public:
    static constexpr int MAX_SHADOW_LIGHTS = 4;
    static constexpr unsigned int SHADOW_TEXTURE_UNIT_START = 3;
    static constexpr int MAX_2D_SHADOW_LIGHTS = 4;
    static constexpr unsigned int SHADOW_2D_TEXTURE_UNIT_START = 7;

    static void SetupRendering();
    static void ShutdownRendering();
    static void CleanupWindowResources(void* glfwWindow);

    static void BeginRenderPass(
        Scene* scene,
        int viewportWidth = 1920,
        int viewportHeight = 1080,
        Entity cameraEntity = NULL_ENTITY
    );
    static void EndRenderPass();

    static void RenderScene(
        Scene* scene,
        int viewportWidth = 1920,
        int viewportHeight = 1080,
        Entity cameraEntity = NULL_ENTITY
    );

    static RenderPassContext& GetRenderContext();

    static void Enable2DState();
    static void Disable2DState();

    static int GetShadowMapIndex(const LightSource* lightSource);
    static float GetShadowFarPlane(const LightSource* lightSource = nullptr);
    static glm::mat4 GetLightSpaceMatrix(const LightSource* lightSource);
    static const Fog& GetActiveFog();
    static void SetActiveBoneMatrices(const std::vector<glm::mat4>* matrices);
    static const std::vector<glm::mat4>* GetActiveBoneMatrices();

private:
    inline static void* ft = nullptr;
    inline static RenderPassContext passContext;

    inline static bool screenspace2DStateSet = false;
    inline static unsigned char depthEnabled = 0;
    inline static unsigned char depthMask = 1;
};
