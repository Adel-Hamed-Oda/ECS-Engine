#pragma once

#include <string>

#include "core/scenes/Scene.h"

namespace InbuiltScenes {

inline Scene* s_inbuiltDebugScene = nullptr;

Scene* CreateDebugScene(const std::string& name = "DebugScene");
void DestroyDebugScene();

} // namespace InbuiltScenes
