#pragma once

#include "core/ecs/System.h"

class ScreenSpaceRenderSystem : public ISystem {
public:
    void apply(Registry& registry) override;
};
