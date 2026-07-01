#pragma once

#include "backends/imgui_impl_glfw.h"
#include <list>
#include "entt/entt.hpp"

class ImGuiCustomWindow
{
protected:
    entt::registry& registry;

public:
    ImGuiCustomWindow(entt::registry& r)
        : registry(r)
    {
    }

    virtual ~ImGuiCustomWindow() {}

    virtual bool render() = 0;
};

class ImGuiSystem
{
    entt::registry&               registry;
    GLFWwindow*                   m_glfwWindow;
    std::list<ImGuiCustomWindow*> m_openWindows;

public:
    ImGuiSystem(GLFWwindow* w, entt::registry& r);
    ~ImGuiSystem();
    // prevent use of copy/move constructors
    ImGuiSystem(const ImGuiSystem&)            = delete;
    ImGuiSystem(ImGuiSystem&&)                 = delete;
    ImGuiSystem& operator=(const ImGuiSystem&) = delete;
    ImGuiSystem& operator=(ImGuiSystem&&)      = delete;

    void onNewFrame();
    void render();
    void renderViewports();
};
