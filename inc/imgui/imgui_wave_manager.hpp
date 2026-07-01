#pragma once

#include "imgui_particle_list.hpp"
#include "imgui_system.hpp"

class ImGuiWaveManagerWindow final : public ImGuiCustomWindow
{
public:
    using ImGuiCustomWindow::ImGuiCustomWindow;

    virtual ~ImGuiWaveManagerWindow() {}

    virtual bool render() override;
};
