#pragma once

#include <cmath>
#include <utility>
#include <glm/glm.hpp>

#include "core/events/Action.h"
#include "core/inbuilt/components/Transform2D.h"
#include "peripherals/Mouse.h"

class ButtonSystem;

struct Button {
    friend class ButtonSystem;

public:
    bool interactable = true;
    bool applyColorTint = true;
    MouseButton triggerButton = MouseButton::Left;

    // Optional local-space hitbox size when not using a unit-quad ImageRenderer scale (0 = use [0,1]x[0,1] unit quad)
    glm::vec2 size = glm::vec2(0.0f);

    // Visual state colors applied to ImageRenderer::color when applyColorTint is enabled
    glm::vec4 normalColor = glm::vec4(1.0f);
    glm::vec4 hoverColor = glm::vec4(0.85f, 0.85f, 0.85f, 1.0f);
    glm::vec4 pressedColor = glm::vec4(0.65f, 0.65f, 0.65f, 1.0f);
    glm::vec4 disabledColor = glm::vec4(0.5f, 0.5f, 0.5f, 0.7f);

    // Read-only runtime interaction states updated by ButtonSystem
    bool isHovered = false;
    bool isPressed = false;

    // Lifecycle callbacks
    Action<> onClick;
    Action<> onHoverEnter;
    Action<> onHoverExit;
    Action<> onPress;
    Action<> onRelease;

    Button() = default;

    explicit Button(Action<>::Callback onClickCallback, bool interactable = true)
        : interactable(interactable), onClick(std::move(onClickCallback)) {}

    Button(
        Action<>::Callback onClickCallback,
        const glm::vec4& normalColor,
        const glm::vec4& hoverColor,
        const glm::vec4& pressedColor,
        bool interactable = true
    )
        : interactable(interactable),
          normalColor(normalColor),
          hoverColor(hoverColor),
          pressedColor(pressedColor),
          onClick(std::move(onClickCallback)) {}

    bool ContainsPoint(const Transform2D& transform2D, const glm::vec2& uiPoint) const {
        const bool useCustomSize = (size.x > 0.0f && size.y > 0.0f);
        if (!useCustomSize && (transform2D.scale.x <= 0.0f || transform2D.scale.y <= 0.0f)) {
            return false;
        }

        const glm::mat3 model = transform2D.GetModelMatrix();
        if (std::abs(glm::determinant(model)) < 1e-6f) {
            return false;
        }

        const glm::vec2 localPoint = glm::vec2(glm::inverse(model) * glm::vec3(uiPoint, 1.0f));
        const float maxX = useCustomSize ? size.x : 1.0f;
        const float maxY = useCustomSize ? size.y : 1.0f;

        return localPoint.x >= 0.0f && localPoint.x <= maxX &&
               localPoint.y >= 0.0f && localPoint.y <= maxY;
    }

private:
    bool m_initialized = false;
    bool m_tintInitialized = false;
    bool m_wasMouseDown = false;
};
