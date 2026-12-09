#include "core/window/Window.h"
#include "Engine.h"

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
#include <string>

std::vector<Window*> Window::AllWindows;
int Window::nextId = 0;

Window* Window::GetPrimaryWindow() {
    // debug windows shouldn't be considered primary windows
    for (Window* win : AllWindows) {
        if (win && !win->m_isDebugWindow && win->IsOpen()) {
            return win;
        }
    }
    return nullptr;
}

Window* Window::Get(int id) {
    for (Window* win : AllWindows) {
        if (win && win->id == id) return win;
    }
    return nullptr;
}

Window* Window::Get(const std::string& title) {
    for (Window* win : AllWindows) {
        if (win && win->IsOpen() && win->GetTitle() == title) return win;
    }
    return nullptr;
}

std::vector<Window*> Window::GetOpenWindows() {
    std::vector<Window*> result;
    for (Window* win : AllWindows) {
        if (win && win->IsOpen()) {
            result.push_back(win);
        }
    }
    return result;
}

bool Window::Close(int id) {
    if (Window* win = Get(id)) {
        win->Close();
        return true;
    }
    return false;
}

bool Window::Close(const std::string& title) {
    if (Window* win = Get(title)) {
        win->Close();
        return true;
    }
    return false;
}

void Window::CloseAll() {
    std::vector<Window*> snapshot = AllWindows;
    for (Window* win : snapshot) {
        if (std::find(AllWindows.begin(), AllWindows.end(), win) != AllWindows.end() && win && win->IsOpen()) {
            win->Close();
        }
    }
}

const std::vector<Window*>& Window::GetAllWindows() {
    return AllWindows;
}

Window::Window(const char* title, glm::ivec2 position, glm::ivec2 size, Window* shareWindow, bool isDebug) {
    Engine::init();

    id = nextId++;
    m_isDebugWindow = isDebug;

    Window* previousPrimary = GetPrimaryWindow();

    // Share OpenGL resources (textures, buffers, shaders) across windows
    GLFWwindow* shareContext = nullptr;
    if (shareWindow && shareWindow->m_window) {
        shareContext = shareWindow->m_window;
    } else if (previousPrimary && previousPrimary->m_window) {
        shareContext = previousPrimary->m_window;
    } else if (!AllWindows.empty() && AllWindows[0]->m_window) {
        shareContext = AllWindows[0]->m_window;
    }

    glfwWindowHint(GLFW_SAMPLES, Config::MSAA ? 4 : 0);
    m_window = glfwCreateWindow(size.x, size.y, title, nullptr, shareContext);
    if (m_window) {
        glfwSetWindowUserPointer(m_window, reinterpret_cast<void*>(static_cast<uintptr_t>(id + 1)));
        glfwSetWindowPos(m_window, position.x, position.y);
        AllWindows.push_back(this);

        glfwMakeContextCurrent(m_window);
        glfwSwapInterval(Config::VSYNC ? 1 : 0);
        gladLoadGL((GLADloadfunc)glfwGetProcAddress);
        Renderer::SetupRendering();
        if (glad_glClearColor) {
            glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        }
        glfwSetFramebufferSizeCallback(m_window, framebuffer_size_callback);

        if (isDebug) {
            Scene* debugScene = InbuiltScenes::CreateDebugScene("DebugScene");
            SetScene(debugScene);
            if (debugScene && debugScene->GetState() == SceneState::Unloaded) {
                debugScene->Load();
            }
            if (previousPrimary && previousPrimary != this && previousPrimary->IsOpen()) {
                previousPrimary->MakeContextCurrent();
            }
        }
    } else {
        std::cerr << "Failed to create GLFW window: " << title << std::endl;
    }
}

Window::Window(const char* title, glm::ivec2 position, glm::ivec2 size, bool isDebug)
    : Window(title, position, size, nullptr, isDebug)
{
}

Window::Window(bool isDebug)
    : Window(
        isDebug ? "Debug" : "New window",
        isDebug ? glm::ivec2(40, 40) : glm::ivec2(0, 0),
        isDebug ? glm::ivec2(320, 190) : glm::ivec2(1920, 1080),
        nullptr,
        isDebug
    )
{
}

Window::~Window() {
    Close();
}

void Window::Close() {
    if (!m_window) return;

    const bool wasDebug = m_isDebugWindow;

    auto it = std::remove(AllWindows.begin(), AllWindows.end(), this);
    AllWindows.erase(it, AllWindows.end());

    GLFWwindow* windowToDestroy = m_window;
    m_window = nullptr;

    onWindowClose.Invoke();

    if (windowToDestroy) {
        if (glfwGetCurrentContext() != windowToDestroy) {
            glfwMakeContextCurrent(windowToDestroy);
        }
        Renderer::CleanupWindowResources(windowToDestroy);
        glfwMakeContextCurrent(nullptr);
        glfwDestroyWindow(windowToDestroy);
    }

    // If the last non-debug window just closed, close any leftover debug overlay windows cleanly
    if (!wasDebug && GetPrimaryWindow() == nullptr) {
        std::vector<Window*> remaining = AllWindows;
        for (Window* win : remaining) {
            if (std::find(AllWindows.begin(), AllWindows.end(), win) != AllWindows.end() &&
                win && win->m_isDebugWindow && win->IsOpen()) {
                win->Close();
            }
        }
    }

    if (Window* primary = GetPrimaryWindow()) {
        if (primary->m_window) {
            glfwMakeContextCurrent(primary->m_window);
        }
    } else if (!AllWindows.empty() && AllWindows[0]->m_window) {
        glfwMakeContextCurrent(AllWindows[0]->m_window);
    }
}

void Window::RequestClose() {
    if (m_window) {
        glfwSetWindowShouldClose(m_window, GLFW_TRUE);
    }
}

void Window::CancelClose() {
    if (m_window) {
        glfwSetWindowShouldClose(m_window, GLFW_FALSE);
    }
}

bool Window::ShouldClose() const {
    return !m_window || glfwWindowShouldClose(m_window) != 0;
}

bool Window::IsOpen() const {
    return m_window != nullptr;
}

bool Window::IsDebugWindow() const {
    return m_isDebugWindow;
}

int Window::GetId() const {
    return id;
}

bool Window::GLWindowShouldClose() const {
    return !m_window || glfwWindowShouldClose(m_window);
}

glm::ivec2 Window::GetPosition() const {
    if (!m_window) return glm::ivec2(0, 0);
    int x, y;
    glfwGetWindowPos(m_window, &x, &y);
    return glm::ivec2(x, y);
}

glm::ivec2 Window::GetSize() const {
    if (!m_window) return glm::ivec2(0, 0);
    int width, height;
    glfwGetWindowSize(m_window, &width, &height);
    return glm::ivec2(width, height);
}

glm::ivec2 Window::GetFramebufferSize() const {
    if (!m_window) return glm::ivec2(0, 0);
    int width, height;
    glfwGetFramebufferSize(m_window, &width, &height);
    return glm::ivec2(width, height);
}

std::string Window::GetTitle() const {
    if (!m_window) return "";
    const char* title = glfwGetWindowTitle(m_window);
    return title ? std::string(title) : "";
}

void Window::SetPosition(int x, int y) {
    if (m_window) glfwSetWindowPos(m_window, x, y);
}

void Window::SetSize(int width, int height) {
    if (!m_window) return;
    glm::ivec2 size = GetSize();
    if (width == -1) width = size.x;
    if (height == -1) height = size.y;
    glfwSetWindowSize(m_window, width, height);
}

void Window::SetTitle(const std::string& title) {
    if (m_window) glfwSetWindowTitle(m_window, title.c_str());
}

void Window::SetBackgroundColor(const glm::vec4& color) {
    m_clearColor = color;
    if (m_window && glad_glClearColor) {
        GLFWwindow* previousContext = glfwGetCurrentContext();
        if (previousContext != m_window) {
            glfwMakeContextCurrent(m_window);
        }
        glClearColor(m_clearColor.r, m_clearColor.g, m_clearColor.b, m_clearColor.a);
        if (previousContext != m_window) {
            glfwMakeContextCurrent(previousContext);
        }
    }
}

void Window::SetBackgroundColor(const glm::vec3& color) {
    SetBackgroundColor(glm::vec4(color, 1.0f));
}

void Window::SetAsPrimaryWindow() {
    auto it = std::find(AllWindows.begin(), AllWindows.end(), this);
    if (it != AllWindows.end()) {
        std::iter_swap(AllWindows.begin(), it);
    }
    if (m_window) {
        glfwMakeContextCurrent(m_window);
        glfwSwapInterval(Config::VSYNC ? 1 : 0);
    }
}

void Window::MakeContextCurrent() {
    if (m_window && glfwGetCurrentContext() != m_window) {
        glfwMakeContextCurrent(m_window);
    }
}

void Window::SwapBuffers() {
    if (m_window) glfwSwapBuffers(m_window);
}

Scene* Window::GetScene() const {
    return m_scene;
}

void Window::SetScene(Scene* scene) {
    m_scene = scene;
}

void Window::SetScene(const std::string& sceneName) {
    Scene* scene = Scene::Get(sceneName);
    if (!scene && sceneName == "DebugScene") {
        scene = InbuiltScenes::CreateDebugScene("DebugScene");
    }
    m_scene = scene;
}

Entity Window::GetCamera() const {
    return m_assignedCamera;
}

void Window::SetCamera(Entity camera) {
    m_assignedCamera = camera;
}

void Window::Render() {
    glm::ivec2 fbSize = GetFramebufferSize();
    if (fbSize.x <= 0 || fbSize.y <= 0) return;

    if (glad_glViewport) {
        glViewport(0, 0, fbSize.x, fbSize.y);
    }

    if (glad_glClearColor) {
        glClearColor(m_clearColor.r, m_clearColor.g, m_clearColor.b, m_clearColor.a);
    }

    if (glad_glClear) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    if (Scene* targetScene = GetScene()) {
        if (targetScene->GetState() == SceneState::Unloaded) {
            targetScene->Load();
        }
        Renderer::RenderScene(targetScene, fbSize.x, fbSize.y, GetCamera());
    }
}

void Window::framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    if (!glad_glViewport || width <= 0 || height <= 0) return;

    GLFWwindow* previousContext = glfwGetCurrentContext();
    if (previousContext != window) {
        glfwMakeContextCurrent(window);
    }

    glViewport(0, 0, width, height);

    if (previousContext != window) {
        glfwMakeContextCurrent(previousContext);
    }
}
