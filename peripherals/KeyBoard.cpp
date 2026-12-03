#include "peripherals/KeyBoard.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <array>

namespace {
    constexpr size_t MAX_KEY_INDEX = 512;

    constexpr int kAllKeyCodes[] = {
        32, // Space
        48, 49, 50, 51, 52, 53, 54, 55, 56, 57, // 0-9
        65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77,
        78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, // A-Z
        256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269,
        280, 282,
        290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301,
        340, 341, 342, 344, 345, 346
    };

    std::array<bool, MAX_KEY_INDEX> s_currentStates{};
    std::array<bool, MAX_KEY_INDEX> s_previousStates{};
}

void KeyBoard::Update() {
    s_previousStates = s_currentStates;

    GLFWwindow* ctx = glfwGetCurrentContext();
    if (!ctx) {
        s_currentStates.fill(false);
        return;
    }

    for (int code : kAllKeyCodes) {
        s_currentStates[static_cast<size_t>(code)] = (glfwGetKey(ctx, code) != GLFW_RELEASE);
    }
}

bool KeyBoard::IsDown(KeyCode key) {
    GLFWwindow* ctx = glfwGetCurrentContext();
    if (!ctx) return false;
    return glfwGetKey(ctx, static_cast<int>(key)) != GLFW_RELEASE;
}

bool KeyBoard::IsUp(KeyCode key) {
    GLFWwindow* ctx = glfwGetCurrentContext();
    if (!ctx) return true;
    return glfwGetKey(ctx, static_cast<int>(key)) == GLFW_RELEASE;
}

bool KeyBoard::WasDown(KeyCode key) {
    const size_t code = static_cast<size_t>(key);
    if (code >= MAX_KEY_INDEX) return false;
    return s_currentStates[code] && !s_previousStates[code];
}

bool KeyBoard::WasUp(KeyCode key) {
    const size_t code = static_cast<size_t>(key);
    if (code >= MAX_KEY_INDEX) return false;
    return !s_currentStates[code] && s_previousStates[code];
}
