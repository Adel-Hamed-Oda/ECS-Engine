#pragma once

#include "core/ecs/System.h"

class AnimatorSystem : public ISystem {
public:
    void apply(Registry& registry) override;
};
