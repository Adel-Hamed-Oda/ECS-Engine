#include "peripherals/KeyBoard.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

bool KeyBoard::IsPressed(KeyCode key) {
    if (!glfwGetCurrentContext()) return false;
    return glfwGetKey(glfwGetCurrentContext(), static_cast<int>(key)) == GLFW_PRESS;
}

bool KeyBoard::IsReleased(KeyCode key) {
    if (!glfwGetCurrentContext()) return false;
    return glfwGetKey(glfwGetCurrentContext(), static_cast<int>(key)) == GLFW_RELEASE;
}

bool KeyBoard::IsDown(KeyCode key) {
    if (!glfwGetCurrentContext()) return false;
    return glfwGetKey(glfwGetCurrentContext(), static_cast<int>(key)) == GLFW_REPEAT;
}
