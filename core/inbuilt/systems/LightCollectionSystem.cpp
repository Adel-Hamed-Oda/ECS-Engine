#include "core/inbuilt/systems/LightCollectionSystem.h"

#include "core/inbuilt/components/DirectionalLight.h"
#include "core/inbuilt/components/PointLight.h"
#include "core/inbuilt/components/SpotLight.h"
#include "core/inbuilt/components/Transform.h"
#include "core/rendering/Renderer.h"

void LightCollectionSystem::apply(Registry& registry) {
    RenderPassContext& ctx = Renderer::GetRenderContext();

    for (Light* light : ctx.lights) {
        delete light;
    }
    ctx.lights.clear();

    registry.ForEach<Transform, PointLight>([&](Entity, Transform& transform, PointLight& lightSource) {
        Light* light = new Light();
        light->lightSource = &lightSource;
        light->transform = &transform;
        ctx.lights.push_back(light);
    });

    registry.ForEach<Transform, SpotLight>([&](Entity, Transform& transform, SpotLight& lightSource) {
        Light* light = new Light();
        light->lightSource = &lightSource;
        light->transform = &transform;
        ctx.lights.push_back(light);
    });

    registry.ForEach<Transform, DirectionalLight>([&](Entity, Transform& transform, DirectionalLight& lightSource) {
        Light* light = new Light();
        light->lightSource = &lightSource;
        light->transform = &transform;
        ctx.lights.push_back(light);
    });
}
