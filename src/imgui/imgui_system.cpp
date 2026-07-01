#include "imgui/imgui_system.hpp"
#include "imgui/imgui_entity_list.hpp"
#include "imgui/imgui_player_info.hpp"
#include "imgui/imgui_particle_list.hpp"
#include "imgui/imgui_wave_manager.hpp"
#include "imgui/imgui_cheat_menu.hpp"

#include <iostream>
#include <memory>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "entt/entity/fwd.hpp"
#include "imgui.h"

#include "imgui/imgui_player_info.hpp"
#include "macros.hpp"

#ifdef IMGUI_DEBUG_LOG
    #undef IMGUI_DEBUG_LOG
#endif

#define IMGUI_DEBUG_LOG(str) DEBUG_CERR("ImGuiSystem: " << str)

using namespace ImGui;

ImGuiSystem::ImGuiSystem(GLFWwindow* w, entt::registry& r)
    : registry(r)
    , m_glfwWindow(w)
    , m_openWindows()
{
    IMGUI_DEBUG_LOG("start of init");
    bool success = true;

    CreateContext();

    // add any config here
    ImGuiIO& io = GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#if IMGUI_VIEWPORTS_ENABLED
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
#endif

    // backend init
    success &= ImGui_ImplGlfw_InitForOpenGL(m_glfwWindow, false);
    if (!success)
    {
        IMGUI_DEBUG_LOG("Failed on GLFW init");
        return;
    }
    success &= ImGui_ImplOpenGL3_Init();
    if (!success)
    {
        IMGUI_DEBUG_LOG("Failed on OpenGL init");
        return;
    }

    // hookup callbacks
    ImGui_ImplGlfw_InstallCallbacks(m_glfwWindow);

    IMGUI_DEBUG_LOG("Finished ImGui init");
}

ImGuiSystem::~ImGuiSystem()
{
    for (ImGuiCustomWindow* window: m_openWindows) { free(window); }

    IMGUI_DEBUG_LOG("start ImGui destroy");
    // backend tear-down
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    IMGUI_DEBUG_LOG("end ImGui destroy");
}

void ImGuiSystem::onNewFrame()
{
    // backend NewFrame calls
    ImGui_ImplGlfw_NewFrame();
    ImGui_ImplOpenGL3_NewFrame();

    // ImGui::NewFrame call
    NewFrame();
}

void ImGuiSystem::render()
{
    ImGui::Begin("Hub", nullptr, (IMGUI_VIEWPORTS_ENABLED ? ImGuiWindowFlags_MenuBar : ImGuiWindowFlags_None));

#if IMGUI_VIEWPORTS_ENABLED
    ImGui::BeginMenuBar();
#else
    ImGui::BeginMainMenuBar();
#endif

    // set up the menu bar
    // NOTE: any additional ImGui windows you wish to make
    // must be added here and must follow the pattern below
    if (ImGui::MenuItem("Entities"))
    {
        // menu item button is clicked
        m_openWindows.push_back((ImGuiCustomWindow*)new ImGuiEntityListWindow(registry));
    }

    if (ImGui::MenuItem("Player"))
    {
        m_openWindows.push_back((ImGuiCustomWindow*)new ImGuiPlayerInfoWindow(registry));
    }

    if (ImGui::MenuItem("Particles"))
    {
        m_openWindows.push_back((ImGuiCustomWindow*)new ImGuiParticleListWindow(registry));
    }

    if (ImGui::MenuItem("Wave Manager"))
    {
        m_openWindows.push_back((ImGuiCustomWindow*)new ImGuiWaveManagerWindow(registry));
    }

    if (ImGui::MenuItem("Cheat Menu"))
    {
        m_openWindows.push_back((ImGuiCustomWindow*)new ImGuiCheatMenuWindow(registry));
    }

#if IMGUI_VIEWPORTS_ENABLED
    ImGui::EndMenuBar();
#else
    ImGui::EndMainMenuBar();
#endif

    // render all opened windows
    for (auto iter = m_openWindows.begin(); iter != m_openWindows.end();)
    {
        auto current = iter++;

        if (!(*current)->render())
        {
            free(*current);
            m_openWindows.erase(current);
        }
    }

    ImGui::End();

    // ImGui::Render call
    Render();

    // backend Render calls
    ImGui_ImplOpenGL3_RenderDrawData(GetDrawData());
}

void ImGuiSystem::renderViewports()
{
    UpdatePlatformWindows();
    RenderPlatformWindowsDefault();
}
