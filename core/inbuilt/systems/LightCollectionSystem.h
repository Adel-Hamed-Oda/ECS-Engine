#pragma once

#include "core/ecs/System.h"

class LightCollectionSystem : public ISystem {
public:
    void apply(Registry& registry) override;
};
