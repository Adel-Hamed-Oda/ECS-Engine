#include "core/scenes/Scene.h"
#include "core/inbuilt/systems/AnimatorSystem.h"
#include "core/inbuilt/systems/ButtonSystem.h"
#include "core/inbuilt/systems/Collider3DHandler.h"
#include "core/inbuilt/systems/PhysicsSystem.h"
#include "core/inbuilt/systems/LightCollectionSystem.h"
#include "core/inbuilt/systems/ScreenSpaceRenderSystem.h"
#include "core/inbuilt/systems/ShadowMapSystem.h"
#include "core/inbuilt/systems/SkyboxRenderSystem.h"
#include "core/inbuilt/systems/WorldSpaceRenderSystem.h"
#include "core/window/Window.h"
#include <algorithm>
#include <vector>
#include <string>

std::vector<Scene*> Scene::scenes;

Scene* Scene::Get(const std::string& name) {
    for (Scene* scene : scenes) {
        if (scene && scene->name == name) return scene;
    }
    return nullptr;
}
const std::vector<Scene*>& Scene::GetAllScenes() {
    return scenes;
}

Scene::Scene(const std::string& name, bool raw) : name(name), raw(raw) {
    scenes.push_back(this);
    if (!raw) {
        LoadDefaultSystems();
    }
}

Scene::~Scene() {
    // Detach this scene from any window currently pointing to it
    for (Window* win : Window::GetAllWindows()) {
        if (win && win->GetScene() == this) {
            win->SetScene(nullptr);
        }
    }

    registry.DestroyAllEntities();

    scenes.erase(std::remove(scenes.begin(), scenes.end(), this), scenes.end());
}

void Scene::Load() {
    if (state == SceneState::Unloaded) {
        if (!raw && !defaultSystemsLoaded) {
            LoadDefaultSystems();
        }
        onLoad.Invoke();
        state = SceneState::Loaded;
    }
}

void Scene::Unload() {
    if (state == SceneState::Unloaded) return;

    onUnload.Invoke();
    registry.DestroyAllEntities();
    for (auto& systemList : systems) {
        systemList.clear();
    }
    defaultSystemsLoaded = false;
    state = SceneState::Unloaded;
}

void Scene::Update() {
    // If the scene is already active, just apply the update systems
    // otherwise the start systems will be applied first, and then the update systems
    const auto& updateSystems = systems[static_cast<int>(SystemType::Update)];
    for (size_t i = 0; i < updateSystems.size(); ++i) {
        updateSystems[i]->apply(registry);
        if (state == SceneState::Unloaded) {
            return;
        }
    }
    if (state != SceneState::Active) {
        state = SceneState::Active;
    }

    const auto& lateUpdateSystems = systems[static_cast<int>(SystemType::LateUpdate)];
    for (size_t i = 0; i < lateUpdateSystems.size(); ++i) {
        lateUpdateSystems[i]->apply(registry);
        if (state == SceneState::Unloaded) {
            return;
        }
    }
}

void Scene::Render() {
    const auto& renderSystems = systems[static_cast<int>(SystemType::Render)];
    for (size_t i = 0; i < renderSystems.size(); ++i) {
        renderSystems[i]->apply(registry);
        if (state == SceneState::Unloaded) {
            return;
        }
    }
}

void Scene::LoadDefaultSystems() {
    if (defaultSystemsLoaded) return;
    AddSystem<ButtonSystem>(SystemType::Update, this);
    AddSystem<AnimatorSystem>(SystemType::Update);
    AddSystem<PhysicsSystem>(SystemType::Update);
    AddSystem<Collider3DHandler>(SystemType::LateUpdate, this);
    AddSystem<LightCollectionSystem>(SystemType::Render);
    AddSystem<ShadowMapSystem>(SystemType::Render);
    AddSystem<SkyboxRenderSystem>(SystemType::Render);
    AddSystem<WorldSpaceRenderSystem>(SystemType::Render);
    AddSystem<ScreenSpaceRenderSystem>(SystemType::Render);
    defaultSystemsLoaded = true;
}

bool Scene::IsRaw() const {
    return raw;
}

const std::string& Scene::GetName() const {
    return name;
}
SceneState Scene::GetState() const {
    return state;
}

glm::ivec2 Scene::GetViewportSize(glm::ivec2 fallback) const {
    for (Window* win : Window::GetAllWindows()) {
        if (win && win->IsOpen() && win->GetScene() == this) {
            glm::ivec2 fb = win->GetFramebufferSize();
            if (fb.x > 0 && fb.y > 0) {
                return fb;
            }
        }
    }
    return fallback;
}

Registry& Scene::GetRegistry() {
    return registry;
}
