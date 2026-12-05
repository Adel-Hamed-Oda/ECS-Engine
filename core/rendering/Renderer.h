#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "core/scenes/Scene.h"
#include "core/inbuilt/components/Fog.h"
#include "core/rendering/material/WorldspaceMaterial.h"

class Shader;
struct LightSource;

class Renderer
{
public:
    static constexpr int MAX_SHADOW_LIGHTS = 4;
    static constexpr unsigned int SHADOW_TEXTURE_UNIT_START = 3;
    static constexpr int MAX_2D_SHADOW_LIGHTS = 4;
    static constexpr unsigned int SHADOW_2D_TEXTURE_UNIT_START = 7;

    static void SetupRendering();
    static void ShutdownRendering();

    static void RenderScene(
        Scene* scene,
        int viewportWidth = 1920,
        int viewportHeight = 1080,
        Entity cameraEntity = NULL_ENTITY
    );

    static int GetShadowMapIndex(const LightSource* lightSource);
    static float GetShadowFarPlane(const LightSource* lightSource = nullptr);
    static glm::mat4 GetLightSpaceMatrix(const LightSource* lightSource);
    static const Fog& GetActiveFog();

private:
    inline static void* ft = nullptr;
    inline static std::vector<Light*> lights;

    inline static bool screenspace2DStateSet = false;
    inline static unsigned char depthEnabled = 0;
    inline static unsigned char depthMask = 1;

    static void SendLights(const Shader* shader);
    static void RenderSkybox(
        const Camera& cam,
        const Transform& camTransform,
        const glm::mat4& viewProj
    );
    static void EnsureShadowResources();
    static unsigned int GetShadowFBOForCurrentContext();
    static void RenderShadowMaps(Registry& registry, const Transform& camTransform);
    static void BindShadowCubemaps();
    static void UnbindShadowCubemaps();
    static void Enable2DState();
    static void Disable2DState();
};
