#pragma once

#include <glm/glm.hpp>

enum class MouseButton {
    Left = 0,
    Right = 1,
    Middle = 2,
    Button4 = 3,
    Button5 = 4,
    Button6 = 5,
    Button7 = 6,
    Button8 = 7
};

class Mouse {
public:
    static void SetPosition(float x, float y);
    static void SetCursorVisibility(bool visible);
    static bool IsCursorVisible();
    static glm::vec2 GetPosition();
    static glm::vec2 GetDelta();
    static bool IsPressed(MouseButton button);
    static bool IsReleased(MouseButton button);
};
