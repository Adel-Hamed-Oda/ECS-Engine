#include "core/inbuilt/systems/WorldSpaceRenderSystem.h"

#include <glad/gl.h>
#include <algorithm>
#include <vector>

#include "core/inbuilt/components/MeshRenderer.h"
#include "core/inbuilt/components/Transform.h"
#include "core/inbuilt/systems/ShadowMapSystem.h"
#include "core/rendering/Renderer.h"

namespace {

struct TransparentDrawItem {
    Transform* transform = nullptr;
    MeshRenderer* meshRenderer = nullptr;
    float distSqToCamera = 0.0f;
};

} // namespace

void WorldSpaceRenderSystem::apply(Registry& registry) {
    RenderPassContext& ctx = Renderer::GetRenderContext();

    ctx.activeFog = ctx.cameraFog;
    ShadowMapSystem::BindShadowMaps();

    const glm::vec3 camPos = glm::vec3(ctx.cameraTransform.GetModelMatrix()[3]);
    std::vector<TransparentDrawItem> transparentQueue;

    // 1. Opaque pass first with depth writes enabled so all static & animated meshes populate depth
    glDepthMask(GL_TRUE);
    registry.ForEach<Transform, MeshRenderer>([&](Entity, Transform& transform, MeshRenderer& meshRenderer) {
        if (meshRenderer.material && meshRenderer.material->IsTransparent()) {
            const glm::vec3 worldPos = glm::vec3(transform.GetModelMatrix()[3]);
            const glm::vec3 diff = worldPos - camPos;
            transparentQueue.push_back({ &transform, &meshRenderer, glm::dot(diff, diff) });
            return;
        }
        meshRenderer.Draw(&transform, &ctx.cameraTransform, ctx.viewProj, ctx.lights);
    });

    // 2. Transparent pass sorted back-to-front with depth writes disabled so objects behind remain visible
    if (!transparentQueue.empty()) {
        std::sort(transparentQueue.begin(), transparentQueue.end(),
            [](const TransparentDrawItem& a, const TransparentDrawItem& b) {
                return a.distSqToCamera > b.distSqToCamera;
            });

        glDepthMask(GL_FALSE);
        for (const TransparentDrawItem& item : transparentQueue) {
            item.meshRenderer->Draw(item.transform, &ctx.cameraTransform, ctx.viewProj, ctx.lights);
        }
        glDepthMask(GL_TRUE);
    }

    ShadowMapSystem::UnbindShadowMaps();
    ctx.activeFog = Fog(glm::vec3(0.0f), 0.0f, false);
}
