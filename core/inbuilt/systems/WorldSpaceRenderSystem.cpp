#include "core/inbuilt/systems/WorldSpaceRenderSystem.h"

#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/Transform.h"
#include "core/inbuilt/systems/ShadowMapSystem.h"
#include "core/rendering/Renderer.h"

void WorldSpaceRenderSystem::apply(Registry& registry) {
    RenderPassContext& ctx = Renderer::GetRenderContext();

    ctx.activeFog = ctx.cameraFog;
    ShadowMapSystem::BindShadowMaps();

    registry.ForEach<Transform, MeshRenderer>([&](Entity, Transform& transform, MeshRenderer& meshRenderer) {
        meshRenderer.Draw(&transform, &ctx.cameraTransform, ctx.viewProj, ctx.lights);
    });

    ShadowMapSystem::UnbindShadowMaps();
    ctx.activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
}
