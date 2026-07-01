#pragma once

#include "imgui_system.hpp"

class ImGuiCheatMenuWindow final : public ImGuiCustomWindow
{
private:
    float  enhancerVal{0.f};
    size_t enhancerType{0};
    int    mineralSpawnCount{5};

public:
    using ImGuiCustomWindow::ImGuiCustomWindow;

    virtual ~ImGuiCheatMenuWindow() {};
    virtual bool render() override;
};
