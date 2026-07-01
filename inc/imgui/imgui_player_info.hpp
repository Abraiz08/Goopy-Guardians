#pragma once

#include "imgui_system.hpp"

class ImGuiPlayerInfoWindow final : public ImGuiCustomWindow
{
public:
    using ImGuiCustomWindow::ImGuiCustomWindow;

    virtual ~ImGuiPlayerInfoWindow() {};
    virtual bool render() override;
};
