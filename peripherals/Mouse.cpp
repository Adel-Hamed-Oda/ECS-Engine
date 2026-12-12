#include "peripherals/Mouse.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

void Mouse::SetPosition(float x, float y) {
    if (!glfwGetCurrentContext()) return;
    glfwSetCursorPos(glfwGetCurrentContext(), static_cast<double>(x), static_cast<double>(y));
}

void Mouse::SetCursorVisibility(bool visible) {
    if (!glfwGetCurrentContext()) return;
    glfwSetInputMode(glfwGetCurrentContext(), GLFW_CURSOR, visible ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
}

bool Mouse::IsCursorVisible() {
    if (!glfwGetCurrentContext()) return true;
    const int mode = glfwGetInputMode(glfwGetCurrentContext(), GLFW_CURSOR);
    return mode != GLFW_CURSOR_DISABLED && mode != GLFW_CURSOR_HIDDEN;
}

glm::vec2 Mouse::GetPosition() {
    if (!glfwGetCurrentContext()) return glm::vec2(0.0f);
    double xpos = 0.0, ypos = 0.0;
    glfwGetCursorPos(glfwGetCurrentContext(), &xpos, &ypos);
    return glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
}

glm::vec2 Mouse::GetDelta() {
    if (!glfwGetCurrentContext()) return glm::vec2(0.0f);
    double xpos = 0.0, ypos = 0.0;
    glfwGetCursorPos(glfwGetCurrentContext(), &xpos, &ypos);
    static glm::vec2 lastMousePos(static_cast<float>(xpos), static_cast<float>(ypos));
    glm::vec2 mouseDelta(static_cast<float>(xpos) - lastMousePos.x, static_cast<float>(ypos) - lastMousePos.y);
    lastMousePos = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
    return mouseDelta;
}

bool Mouse::IsPressed(MouseButton button) {
    if (!glfwGetCurrentContext()) return false;
    return glfwGetMouseButton(glfwGetCurrentContext(), static_cast<int>(button)) == GLFW_PRESS;
}

bool Mouse::IsReleased(MouseButton button) {
    if (!glfwGetCurrentContext()) return false;
    return glfwGetMouseButton(glfwGetCurrentContext(), static_cast<int>(button)) == GLFW_RELEASE;
}
