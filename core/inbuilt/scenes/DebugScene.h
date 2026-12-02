#pragma once

#include <glad/gl.h>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "core/scenes/Scene.h"
#include "core/window/Window.h"
#include "core/global/EngineTime.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/inbuilt/components/ImageRenderer.h"
#include "core/inbuilt/components/TextRenderer.h"
#include "core/rendering/font/Font.h"
#include "core/rendering/material/TextMaterial.h"

namespace InbuiltScenes {

struct DebugSceneData {
    std::vector<float> history = std::vector<float>(60, 16.6f);
    size_t historyIndex = 0;

    std::shared_ptr<Font> font;

    Entity topDivider = NULL_ENTITY;
    Entity bottomDivider = NULL_ENTITY;

    Entity titleText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> titleMat;

    Entity currentFpsText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> currentFpsMat;

    Entity averageFpsText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> averageFpsMat;

    Entity targetFpsText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> targetFpsMat;

    Entity minMsText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> minMsMat;

    Entity maxMsText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> maxMsMat;

    Entity stabilityText = NULL_ENTITY;
    std::shared_ptr<TextMaterial> stabilityMat;
};

inline std::string FormatDebugFloat(float val, int precision) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.*f", precision, static_cast<double>(val));
    return std::string(buf);
}

inline Scene* s_inbuiltDebugScene = nullptr;

inline Scene* CreateDebugScene(const std::string& name = "DebugScene") {
    if (Scene* existing = Scene::Get(name)) {
        return existing;
    }

    Scene* scene = new Scene(name);
    if (name == "DebugScene") {
        s_inbuiltDebugScene = scene;
    }

    scene->onLoad.AddListener([scene]() {
        auto createRect = [&](const glm::vec4& color) -> Entity {
            Entity e = scene->Instantiate();
            scene->AddComponent<Transform2D>(e, glm::vec2(0.0f), 0.0f, glm::vec2(0.0f));
            scene->AddComponent<ImageRenderer>(e, nullptr, nullptr, color);
            return e;
        };

        std::shared_ptr<Font> initialFont = (glad_glGenTextures != nullptr)
            ? Font::Create("fonts/arial.ttf", 15.0f)
            : nullptr;

        auto createText = [&](const std::string& initialStr, const glm::vec3& color, std::shared_ptr<TextMaterial>& outMat) -> Entity {
            Entity e = scene->Instantiate();
            scene->AddComponent<Transform2D>(e, glm::vec2(0.0f), 0.0f, glm::vec2(1.0f));
            outMat = std::make_shared<TextMaterial>(nullptr, color);
            scene->AddComponent<TextRenderer>(e, initialStr, initialFont, outMat);
            return e;
        };

        const glm::vec4 dividerColor(0.20f, 0.24f, 0.32f, 0.85f);

        DebugSceneData data;
        data.font = initialFont;
        data.topDivider = createRect(dividerColor);
        data.bottomDivider = createRect(dividerColor);

        data.titleText = createText("DEBUG", glm::vec3(0.45f, 0.75f, 1.0f), data.titleMat);
        data.currentFpsText = createText("", glm::vec3(0.25f, 0.85f, 0.40f), data.currentFpsMat);
        data.averageFpsText = createText("", glm::vec3(0.90f, 0.92f, 0.95f), data.averageFpsMat);
        data.targetFpsText = createText("Target: 60.0 FPS  (16.67 ms)", glm::vec3(0.40f, 0.85f, 0.45f), data.targetFpsMat);
        data.minMsText = createText("", glm::vec3(0.70f, 0.75f, 0.80f), data.minMsMat);
        data.maxMsText = createText("", glm::vec3(0.70f, 0.75f, 0.80f), data.maxMsMat);
        data.stabilityText = createText("", glm::vec3(0.40f, 0.85f, 0.45f), data.stabilityMat);

        Entity controller = scene->Instantiate();
        scene->AddComponent<DebugSceneData>(controller, std::move(data));

        auto updateScene = [scene](DebugSceneData& d) {
            Registry& reg = scene->GetRegistry();

            if ((!d.font || !d.font->IsValid()) && glad_glGenTextures != nullptr) {
                d.font = Font::Create("fonts/arial.ttf", 15.0f);
                if (d.font && d.font->IsValid()) {
                    reg.ForEach<TextRenderer>([&](Entity, TextRenderer& tr) {
                        tr.font = d.font;
                    });
                }
            }

            float dt = static_cast<float>(Time::deltaTime);
            float currentMs = dt * 1000.0f;

            if (d.history.empty()) {
                d.history.assign(60, 16.6f);
                d.historyIndex = 0;
            }

            d.history[d.historyIndex] = currentMs;
            d.historyIndex = (d.historyIndex + 1) % d.history.size();

            float sumMs = 0.0f;
            float minMs = 9999.0f;
            float maxMs = 0.0f;
            int at60Count = 0;
            const size_t streamCount = 50;

            for (size_t i = 0; i < d.history.size(); ++i) {
                float ms = d.history[i];
                sumMs += ms;
                if (ms < minMs) minMs = ms;
                if (ms > maxMs) maxMs = ms;
                if (i < streamCount && ms <= 18.0f) {
                    at60Count++;
                }
            }

            float avgMs = sumMs / static_cast<float>(d.history.size());
            float avgFps = (avgMs > 0.001f) ? (1000.0f / avgMs) : 0.0f;
            float currentFps = (currentMs > 0.001f) ? (1000.0f / currentMs) : 0.0f;

            glm::vec3 badgeColor;
            if (avgFps >= 50.0f) {
                badgeColor = glm::vec3(0.25f, 0.85f, 0.40f);
            } else if (avgFps >= 30.0f) {
                badgeColor = glm::vec3(0.95f, 0.75f, 0.15f);
            } else {
                badgeColor = glm::vec3(0.95f, 0.25f, 0.25f);
            }

            glm::vec3 stabilityColor = (at60Count >= 38)
                ? glm::vec3(0.40f, 0.85f, 0.45f)
                : ((at60Count >= 18) ? glm::vec3(0.95f, 0.75f, 0.15f) : glm::vec3(0.95f, 0.25f, 0.25f));

            glm::ivec2 viewport = scene->GetViewportSize(glm::ivec2(320, 190));

            auto setRect = [&](Entity e, float x, float y, float w, float h, const glm::vec4& col) {
                if (!reg.IsAlive(e)) return;
                Transform2D& t = reg.GetComponent<Transform2D>(e);
                t.position = glm::vec2(x, y);
                t.scale = glm::vec2(std::max(0.0f, w), std::max(0.0f, h));
                reg.GetComponent<ImageRenderer>(e).color = col;
            };

            auto setText = [&](Entity e, const std::shared_ptr<TextMaterial>& mat, const std::string& str, float x, float y, const glm::vec3& col) {
                if (!reg.IsAlive(e)) return;
                Transform2D& t = reg.GetComponent<Transform2D>(e);
                t.position = glm::vec2(x, y);
                t.scale = glm::vec2(1.0f, 1.0f);
                reg.GetComponent<TextRenderer>(e).text = str;
                if (mat) {
                    mat->textColor = col;
                }
            };

            const float fHeight = static_cast<float>(viewport.y);
            const float leftMargin = 24.0f;
            const float divW = std::max(0.0f, static_cast<float>(viewport.x) - leftMargin * 2.0f);
            const glm::vec4 divCol(0.20f, 0.24f, 0.32f, 0.85f);

            float cursorY = fHeight - 26.0f;

            setText(d.titleText, d.titleMat, "DEBUG", leftMargin, cursorY, glm::vec3(0.45f, 0.75f, 1.0f));
            cursorY -= 12.0f;

            setRect(d.topDivider, leftMargin, cursorY, divW, 1.0f, divCol);
            cursorY -= 18.0f;

            setText(
                d.currentFpsText, d.currentFpsMat,
                "Current: " + FormatDebugFloat(currentFps, 1) + " FPS  (" + FormatDebugFloat(currentMs, 2) + " ms)",
                leftMargin, cursorY, badgeColor
            );
            cursorY -= 18.0f;

            setText(
                d.averageFpsText, d.averageFpsMat,
                "Average: " + FormatDebugFloat(avgFps, 1) + " FPS  (" + FormatDebugFloat(avgMs, 2) + " ms)",
                leftMargin, cursorY, glm::vec3(0.90f, 0.92f, 0.95f)
            );
            cursorY -= 18.0f;

            setText(
                d.targetFpsText, d.targetFpsMat,
                "Target: 60.0 FPS  (16.67 ms)",
                leftMargin, cursorY, glm::vec3(0.40f, 0.85f, 0.45f)
            );
            cursorY -= 18.0f;

            setText(
                d.minMsText, d.minMsMat,
                "Min: " + FormatDebugFloat(minMs, 2) + " ms",
                leftMargin, cursorY, glm::vec3(0.70f, 0.75f, 0.80f)
            );
            cursorY -= 18.0f;

            setText(
                d.maxMsText, d.maxMsMat,
                "Max: " + FormatDebugFloat(maxMs, 2) + " ms",
                leftMargin, cursorY, glm::vec3(0.70f, 0.75f, 0.80f)
            );
            cursorY -= 18.0f;

            setText(
                d.stabilityText, d.stabilityMat,
                "Stability: " + std::to_string((at60Count * 100) / static_cast<int>(streamCount)) + "% @ 60 FPS",
                leftMargin, cursorY, stabilityColor
            );
            cursorY -= 12.0f;

            setRect(d.bottomDivider, leftMargin, cursorY, divW, 1.0f, divCol);
        };

        updateScene(scene->GetComponent<DebugSceneData>(controller));

        scene->AddSystem<System<DebugSceneData>>(SystemType::Update, [updateScene](Entity, DebugSceneData& d) {
            updateScene(d);
        });
    });

    return scene;
}

inline void DestroyDebugScene() {
    if (s_inbuiltDebugScene) {
        const auto& allScenes = Scene::GetAllScenes();
        if (std::find(allScenes.begin(), allScenes.end(), s_inbuiltDebugScene) != allScenes.end()) {
            delete s_inbuiltDebugScene;
        }
        s_inbuiltDebugScene = nullptr;
    }
}

} // namespace InbuiltScenes
