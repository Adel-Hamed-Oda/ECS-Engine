#pragma once

#include <glm/glm.hpp>

#include "core/ecs/System.h"

struct LightSource;

class ShadowMapSystem : public ISystem {
public:
    void apply(Registry& registry) override;

    static void ClearFrameState();
    static void BindShadowMaps();
    static void UnbindShadowMaps();
    static void ShutdownResources();
    static void DestroyWindowResources(void* glfwWindow);

    static int GetShadowMapIndex(const LightSource* lightSource);
    static float GetShadowFarPlane(const LightSource* lightSource = nullptr);
    static glm::mat4 GetLightSpaceMatrix(const LightSource* lightSource);
};
