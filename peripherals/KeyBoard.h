#pragma once

#include "KeyCode.h"

class Engine;

class KeyBoard {
    friend class Engine;

public:
    static bool IsDown(KeyCode key);
    static bool IsUp(KeyCode key);
    static bool WasDown(KeyCode key);
    static bool WasUp(KeyCode key);

private:
    static void Update();
};
