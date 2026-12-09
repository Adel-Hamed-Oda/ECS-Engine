#include "Engine.h"

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <iostream>
#include <unordered_set>
#include <vector>
#include <thread>
#include <chrono>

#include "core/rendering/Renderer.h"

void Engine::init() {
    if (active) {
        return;
    }

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    if (glfwGetCurrentContext() != nullptr) {
        gladLoadGL((GLADloadfunc)glfwGetProcAddress);
    }

    Renderer::SetupRendering();
    AudioSource::InitEngine();

    active = true;
}

void Engine::run() {
    if (!active) {
        init();
    }
    if (!active) return;

    MainLoop();
}

void Engine::terminate() {
    if (!active) return;
    active = false;

    // Unload all loaded scenes while OpenGL contexts are still valid
    std::vector<Scene*> allScenes = Scene::GetAllScenes();
    for (Scene* scene : allScenes) {
        if (scene && scene->GetState() != SceneState::Unloaded) {
            scene->Unload();
        }
    }

    InbuiltScenes::DestroyDebugScene();
    Renderer::ShutdownRendering();

    // Close all open GLFW windows before terminating GLFW
    std::vector<Window*> openWindows = Window::GetAllWindows();
    for (Window* win : openWindows) {
        if (win && win->IsOpen()) {
            win->Close();
        }
    }

    Timer::ClearAll();
    Tween::ClearAll();
    AudioSource::ShutdownEngine();

    glfwTerminate();
}

void Engine::UpdateScenes() {
    if (!active) return;

    const auto& windows = Window::GetAllWindows();

    // Collect unique target scenes across all open windows so a shared scene
    // is updated only once per frame even if multiple windows view it.
    std::unordered_set<Scene*> scenesToUpdate;

    if (windows.empty()) {
        // Headless mode (no windows created): update all existing non-debug scenes
        for (Scene* scene : Scene::GetAllScenes()) {
            if (scene && scene != InbuiltScenes::s_inbuiltDebugScene) {
                scenesToUpdate.insert(scene);
            }
        }
    } else {
        for (Window* win : windows) {
            if (win && win->IsOpen()) {
                if (Scene* target = win->GetScene()) {
                    scenesToUpdate.insert(target);
                }
            }
        }
    }

    if (scenesToUpdate.empty()) return;

    // Ensure OpenGL context is current on the primary game window during updates
    if (Window* primary = Window::GetPrimaryWindow()) {
        primary->MakeContextCurrent();
    }

    for (Scene* scene : scenesToUpdate) {
        if (!active) break;
        if (!windows.empty() && Window::GetOpenWindows().empty()) break;
        if (scene->GetState() == SceneState::Unloaded) {
            scene->Load();
            if (!active) break;
        }
        scene->Update();
    }
}

void Engine::RenderWindows() {
    if (!active) return;

    // Snapshot open windows in case callbacks close or open windows mid-frame
    std::vector<Window*> windows = Window::GetAllWindows();
    bool vsyncAppliedThisFrame = false;

    for (Window* win : windows) {
        if (!active) break;
        const auto& liveWindows = Window::GetAllWindows();
        if (std::find(liveWindows.begin(), liveWindows.end(), win) == liveWindows.end()) {
            continue;
        }
        if (!win || !win->IsOpen()) continue;

        glm::ivec2 fbSize = win->GetFramebufferSize();
        if (fbSize.x <= 0 || fbSize.y <= 0) {
            // Skip rendering minimized or zero-area windows
            continue;
        }

        win->MakeContextCurrent();
        win->Render();

        // Pace the frame on the first presented window when VSYNC is enabled so N windows don't divide FPS by N
        glfwSwapInterval((Config::VSYNC && !vsyncAppliedThisFrame) ? 1 : 0);
        vsyncAppliedThisFrame = true;

        win->SwapBuffers();
    }

    // Ensure OpenGL context is returned to the primary window after all windows render
    if (Window* primary = Window::GetPrimaryWindow()) {
        primary->MakeContextCurrent();
    }

    // Throttle CPU usage when running without windows or when all windows are minimized
    // to prevent crashes and excessive CPU usage.
    if (!vsyncAppliedThisFrame && active) {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

void Engine::MainLoop() {
    float lastFrameTime = static_cast<float>(glfwGetTime());

    while (active) {
        float currentFrameTime = static_cast<float>(glfwGetTime());
        Time::Update(&lastFrameTime, currentFrameTime);
        deltaTime = Time::deltaTime;

        glfwPollEvents();

        // Close any individual windows that requested to close
        auto closeRequestedWindows = [&]() {
            std::vector<Window*> currentWindows = Window::GetAllWindows();
            for (Window* win : currentWindows) {
                if (!active) break;
                const auto& liveWindows = Window::GetAllWindows();
                if (std::find(liveWindows.begin(), liveWindows.end(), win) == liveWindows.end()) {
                    continue;
                }
                if (win && win->GLWindowShouldClose()) {
                    win->Close();
                }
            }
        };

        closeRequestedWindows();
        if (!active || Window::GetOpenWindows().empty()) {
            break;
        }

        if (Window* primary = Window::GetPrimaryWindow()) {
            primary->MakeContextCurrent();
        }
        
        KeyBoard::Update();
        Timer::UpdateAll();
        Tween::UpdateAll();

        if (!active) break;

        UpdateScenes();

        // Process any deferred RequestClose() / direct Close() calls triggered during scene updates
        closeRequestedWindows();
        if (!active || Window::GetOpenWindows().empty()) {
            break;
        }

        RenderWindows();
    }

    terminate();
}
