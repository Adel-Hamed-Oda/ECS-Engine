#pragma once

#include "core/ecs/System.h"

class WorldSpaceRenderSystem : public ISystem {
public:
    void apply(Registry& registry) override;
};
