#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "core/ecs/Entity.h"
#include "core/events/Event.h"

// Forward declaration of GLFWwindow to avoid exposing GLFW headers to users
struct GLFWwindow;
class Scene;

class Window
{
    friend class Engine;
    friend class Scene;
    friend class ButtonSystem;

public:
    Event<Window> onWindowClose;

    static Window* GetPrimaryWindow(); // used to ensure scenes don't load on empty contexts
    static Window* Get(int id);
    static Window* Get(const std::string& title);
    static std::vector<Window*> GetOpenWindows();
    static bool Close(int id);
    static bool Close(const std::string& title);
    static void CloseAll();

    Window(
        const char* title = "New window",
        glm::ivec2 position = glm::ivec2(0, 0),
        glm::ivec2 size = glm::ivec2(1920, 1080),
        Window* shareWindow = nullptr,
        bool isDebug = false
    );
    Window(
        const char* title,
        glm::ivec2 position,
        glm::ivec2 size,
        bool isDebug
    );
    explicit Window(bool isDebug);
    virtual ~Window();

    virtual void Close();
    void RequestClose();
    void CancelClose();
    bool ShouldClose() const;
    bool IsOpen() const;
    bool IsDebugWindow() const;
    int GetId() const;

    glm::ivec2 GetPosition() const;
    glm::ivec2 GetSize() const;
    std::string GetTitle() const;

    void SetPosition(int x, int y);
    void SetSize(int width = -1, int height = -1);
    void SetTitle(const std::string& title);
    void SetBackgroundColor(const glm::vec4& color);
    void SetBackgroundColor(const glm::vec3& color);
    virtual void SetAsPrimaryWindow();

    Scene* GetScene() const;
    virtual void SetScene(Scene* scene);
    virtual void SetScene(const std::string& sceneName);

    Entity GetCamera() const;
    virtual void SetCamera(Entity camera);

protected:
    static std::vector<Window*> AllWindows;
    static int nextId;

    static const std::vector<Window*>& GetAllWindows();
    static void framebuffer_size_callback(GLFWwindow* window, int width, int height);

    int id = 0;
    bool m_isDebugWindow = false;
    GLFWwindow* m_window = nullptr;
    Scene* m_scene = nullptr;
    Entity m_assignedCamera = NULL_ENTITY;
    glm::vec4 m_clearColor = glm::vec4(0.1f, 0.1f, 0.1f, 1.0f);

    glm::ivec2 GetFramebufferSize() const;
    bool GLWindowShouldClose() const;
    void MakeContextCurrent();
    void SwapBuffers();
    virtual void Render();
};
