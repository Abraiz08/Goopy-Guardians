#pragma once

#include "imgui_system.hpp"

class ImGuiEntityListWindow final : public ImGuiCustomWindow
{
public:
    using ImGuiCustomWindow::ImGuiCustomWindow;

    virtual ~ImGuiEntityListWindow() {};
    virtual bool render() override;
};
