#include "imgui/imgui_player_info.hpp"
#include <string>
#include "components.hpp"
#include "imgui.h"

bool ImGuiPlayerInfoWindow::render()
{
    bool isOpen = true;
    if (ImGui::Begin("Player Debug", &isOpen, ImGuiWindowFlags_None))
    {
        auto   playersView = registry.view<Player, Position, Motion>();
        size_t i           = 0;
        for (const auto& playerEntity: playersView)
        {
            if (i > 0)
                ImGui::SameLine();
            ImGui::BeginChild((std::string("Player (") + std::to_string(i) + ")").c_str());

            auto& player       = playersView.get<Player>(playerEntity);
            auto& playerPos    = playersView.get<Position>(playerEntity);
            auto& playerMotion = playersView.get<Motion>(playerEntity);

            ImGui::Text("Player Position: (%.1f, %.1f)", playerPos.pos.x, playerPos.pos.y);

            const char* dirNames[] = {"Up", "Down", "Left", "Right"};
            ImGui::Text("Facing: %s", dirNames[(int)player.facingDir]);
            ImGui::Text("Direction Priority: %d", player.lastDirectionPressed);

            ImGui::Separator();
            ImGui::Text("Interaction Box:");
            ImGui::Text("  Range: %.1f", player.interactionRange);
            ImGui::Text("  Width: %.1f", player.interactionWidth);

            ImGui::Separator();
            ImGui::Text("Minerals in backpack: %d / 5", player.backpackMineralCount);
            ImGui::Text(
                "Total minerals deposited: %d", registry.get<GameInfo>(registry.view<GameInfo>().front()).mineralCount
            );

            if (player.heldItem != entt::null)
            {
                ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Holding item: %d", (int)player.heldItem);
            }
            if (player.lookingAt != entt::null)
            {
                ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Looking at entity: %d", (int)player.lookingAt);

                // show position of entity being looked at
                if (registry.all_of<Position>(player.lookingAt))
                {
                    auto& targetPos = registry.get<Position>(player.lookingAt);
                    ImGui::Text("  Entity pos: (%.1f, %.1f)", targetPos.pos.x, targetPos.pos.y);
                    float dist = glm::distance(playerPos.pos, targetPos.pos);
                    ImGui::Text("  Distance: %.1f", dist);
                }

                // show tower state if looking at a tower
                if (registry.all_of<Tag<Tag_Tower>, Tower>(player.lookingAt))
                {
                    auto& tower = registry.get<Tower>(player.lookingAt);
                    ImGui::Text("  Tower - State: %s", tower.isOn ? "ON" : "OFF");
                    ImGui::Text("  Tower - Goop Cost: %d", tower.goopCost);
                }
            }
            else
            {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Not looking at anything");
            }

            ImGui::EndChild();
        }
    }
    ImGui::End();

    return isOpen;
}
