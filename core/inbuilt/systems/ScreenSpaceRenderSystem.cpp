#include "core/inbuilt/systems/ScreenSpaceRenderSystem.h"

#include "core/inbuilt/components/ImageRenderer.h"
#include "core/inbuilt/components/TextRenderer.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/rendering/Renderer.h"

void ScreenSpaceRenderSystem::apply(Registry& registry) {
    const RenderPassContext& ctx = Renderer::GetRenderContext();

    Renderer::Enable2DState();

    registry.ForEach<Transform2D, ImageRenderer>([&](Entity, Transform2D& transform2D, ImageRenderer& imageRenderer) {
        imageRenderer.Draw(&transform2D, ctx.orthoProjection);
    });

    registry.ForEach<Transform2D, TextRenderer>([&](Entity, Transform2D& transform2D, TextRenderer& textRenderer) {
        textRenderer.Draw(&transform2D, ctx.orthoProjection);
    });

    Renderer::Disable2DState();
}
