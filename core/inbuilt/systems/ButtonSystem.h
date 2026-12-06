#pragma once

#include "core/ecs/System.h"

class Registry;
class Scene;
class Window;
struct Button;

class ButtonSystem : public ISystem {
public:
    explicit ButtonSystem(Scene* scene = nullptr);

    void apply(Registry& registry) override;

private:
    Scene* m_scene = nullptr;

    static Scene* FindSceneForRegistry(const Registry& registry);
    static Window* FindWindowForScene(const Scene& scene);
    static void ApplyButtonTint(Registry& registry, Entity entity, Button& btn);
    static void UpdateSceneButtons(Registry& registry, Scene* scene, Window* targetWindow);
};
