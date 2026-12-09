#pragma once

#include "core/ecs/System.h"

class SkyboxRenderSystem : public ISystem {
public:
    void apply(Registry& registry) override;
    static void ShutdownResources();
    static void DestroyWindowResources(void* glfwWindow);
};
