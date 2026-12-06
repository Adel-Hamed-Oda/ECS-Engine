#include "core/inbuilt/systems/ButtonSystem.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <vector>
#include <glm/glm.hpp>

#include "core/inbuilt/components/Button.h"
#include "core/inbuilt/components/ImageRenderer.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/scenes/Scene.h"
#include "core/window/Window.h"

ButtonSystem::ButtonSystem(Scene* scene) : m_scene(scene) {}

Scene* ButtonSystem::FindSceneForRegistry(const Registry& registry) {
    for (Scene* scene : Scene::GetAllScenes()) {
        if (scene && &scene->GetRegistry() == &registry) {
            return scene;
        }
    }
    return nullptr;
}

Window* ButtonSystem::FindWindowForScene(const Scene& scene) {
    for (Window* win : Window::GetAllWindows()) {
        if (win && win->IsOpen() && win->GetScene() == &scene) {
            return win;
        }
    }
    return nullptr;
}

void ButtonSystem::ApplyButtonTint(Registry& registry, Entity entity, Button& btn) {
    if (!btn.applyColorTint || !registry.HasComponent<ImageRenderer>(entity)) {
        return;
    }

    ImageRenderer& image = registry.GetComponent<ImageRenderer>(entity);
    if (!btn.m_tintInitialized) {
        btn.m_tintInitialized = true;
        // Preserve a custom ImageRenderer base color when Button colors were left at defaults
        if (btn.normalColor == glm::vec4(1.0f) && image.color != glm::vec4(1.0f)) {
            const glm::vec4 baseColor = image.color;
            btn.normalColor = baseColor;
            btn.hoverColor *= baseColor;
            btn.pressedColor *= baseColor;
            btn.disabledColor *= baseColor;
        }
    }

    if (!btn.interactable) {
        image.color = btn.disabledColor;
    } else if (btn.isPressed) {
        image.color = btn.pressedColor;
    } else if (btn.isHovered) {
        image.color = btn.hoverColor;
    } else {
        image.color = btn.normalColor;
    }
}

void ButtonSystem::UpdateSceneButtons(Registry& registry, Scene* scene, Window* targetWindow) {
    if (!targetWindow || !targetWindow->IsOpen() || !targetWindow->m_window) {
        return;
    }

    const glm::ivec2 winSize = targetWindow->GetSize();
    const glm::ivec2 fbSize = targetWindow->GetFramebufferSize();
    if (winSize.x <= 0 || winSize.y <= 0 || fbSize.x <= 0 || fbSize.y <= 0) {
        return;
    }

    GLFWwindow* glfwWin = targetWindow->m_window;
    const bool cursorEnabled = (glfwGetInputMode(glfwWin, GLFW_CURSOR) != GLFW_CURSOR_DISABLED);

    double cursorX = 0.0;
    double cursorY = 0.0;
    if (cursorEnabled) {
        glfwGetCursorPos(glfwWin, &cursorX, &cursorY);
    }

    const glm::vec2 uiMousePos(
        static_cast<float>(cursorX) * (static_cast<float>(fbSize.x) / static_cast<float>(winSize.x)),
        static_cast<float>(fbSize.y) - static_cast<float>(cursorY) * (static_cast<float>(fbSize.y) / static_cast<float>(winSize.y))
    );

    std::vector<Entity> buttonEntities;
    registry.ForEach<Transform2D, Button>([&](Entity e, Transform2D&, Button&) {
        buttonEntities.push_back(e);
    });

    if (buttonEntities.empty()) {
        return;
    }

    // Topmost interactable button matching the cursor wins hover/click focus
    Entity topmostHovered = NULL_ENTITY;
    if (cursorEnabled) {
        for (Entity e : buttonEntities) {
            const auto& transform2D = registry.GetComponent<Transform2D>(e);
            const auto& btn = registry.GetComponent<Button>(e);
            if (btn.interactable && btn.ContainsPoint(transform2D, uiMousePos)) {
                topmostHovered = e;
            }
        }
    }

    auto isStillValid = [&]() -> bool {
        return targetWindow->IsOpen() &&
               (!scene || (scene->GetState() != SceneState::Unloaded && targetWindow->GetScene() == scene));
    };

    for (Entity e : buttonEntities) {
        if (!isStillValid()) {
            return;
        }
        if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e) || !registry.HasComponent<Transform2D>(e)) {
            continue;
        }

        Button& btn = registry.GetComponent<Button>(e);
        const bool mouseDown = cursorEnabled &&
            (glfwGetMouseButton(glfwWin, static_cast<int>(btn.triggerButton)) == GLFW_PRESS);

        if (!btn.m_initialized) {
            btn.m_initialized = true;
            btn.m_wasMouseDown = mouseDown;
        }

        const bool mouseJustPressed = mouseDown && !btn.m_wasMouseDown;
        const bool mouseJustReleased = !mouseDown && btn.m_wasMouseDown;
        btn.m_wasMouseDown = mouseDown;

        if (!btn.interactable) {
            if (btn.isHovered) {
                btn.isHovered = false;
                btn.onHoverExit.Invoke();
                if (!isStillValid()) return;
                if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e)) continue;
            }
            registry.GetComponent<Button>(e).isPressed = false;
            ApplyButtonTint(registry, e, registry.GetComponent<Button>(e));
            continue;
        }

        const bool hoveredNow = (e == topmostHovered);
        if (hoveredNow && !btn.isHovered) {
            btn.isHovered = true;
            btn.onHoverEnter.Invoke();
            if (!isStillValid()) return;
            if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e)) continue;
        } else if (!hoveredNow && btn.isHovered) {
            btn.isHovered = false;
            btn.onHoverExit.Invoke();
            if (!isStillValid()) return;
            if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e)) continue;
        }

        if (mouseJustPressed && registry.GetComponent<Button>(e).isHovered) {
            Button& currentBtn = registry.GetComponent<Button>(e);
            currentBtn.isPressed = true;
            currentBtn.onPress.Invoke();
            if (!isStillValid()) return;
            if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e)) continue;
        }

        if (mouseJustReleased) {
            Button& currentBtn = registry.GetComponent<Button>(e);
            const bool wasPressed = currentBtn.isPressed;
            currentBtn.isPressed = false;
            if (wasPressed) {
                currentBtn.onRelease.Invoke();
                if (!isStillValid()) return;
                if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e)) continue;

                Button& postReleaseBtn = registry.GetComponent<Button>(e);
                if (postReleaseBtn.isHovered) {
                    postReleaseBtn.onClick.Invoke();
                    if (!isStillValid()) return;
                    if (!registry.IsAlive(e) || !registry.HasComponent<Button>(e)) continue;
                }
            }
        }

        ApplyButtonTint(registry, e, registry.GetComponent<Button>(e));
    }
}

void ButtonSystem::apply(Registry& registry) {
    Scene* targetScene = m_scene ? m_scene : FindSceneForRegistry(registry);
    Window* targetWindow = targetScene ? FindWindowForScene(*targetScene) : Window::GetPrimaryWindow();
    if (!targetWindow) {
        return;
    }
    UpdateSceneButtons(registry, targetScene, targetWindow);
}
