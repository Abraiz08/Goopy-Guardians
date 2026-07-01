#pragma once

#include "imgui_system.hpp"

class ImGuiParticleListWindow final : public ImGuiCustomWindow
{
public:
    using ImGuiCustomWindow::ImGuiCustomWindow;

    virtual ~ImGuiParticleListWindow() {}

    virtual bool render() override;
};
