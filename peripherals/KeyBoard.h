#pragma once

#include "KeyCode.h"

class KeyBoard {
public:
    static bool IsPressed(KeyCode key);
    static bool IsReleased(KeyCode key);
    static bool IsDown(KeyCode key);
};
