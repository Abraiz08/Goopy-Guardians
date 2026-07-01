#include "imgui/imgui_wave_manager.hpp"
#include "components.hpp"
#include <imgui.h>
#include <string>

const char* RoundText[WaveState_Count] = {"Tutorial", "New Round", "Prep", "Combat", "Reward"};

bool ImGuiWaveManagerWindow::render()
{
    bool isOpen = true;
    if (ImGui::Begin("Wave Management", &isOpen, ImGuiWindowFlags_None))
    {
        auto        waveEntity = registry.view<Wave>().front();
        Wave const& wave       = registry.get<Wave>(waveEntity);

        size_t selected = wave.state;
        if (ImGui::BeginCombo("State", RoundText[selected], ImGuiComboFlags_None))
        {
            for (size_t i = 0; i < WaveState_Count; ++i)
            {
                const bool isSelected = (selected == i);
                if (ImGui::Selectable(RoundText[i], isSelected))
                    selected = i;

                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }

        int   nRound      = wave.round;
        int   nSpawnAvail = wave.spawnAvail;
        float nPrepTimer  = wave.prepTimer.count();

        ImGui::InputInt("Round Number", &nRound);
        ImGui::InputInt("Spawn Available", &nSpawnAvail);
        ImGui::Text(("Enemies Spawned: " + std::to_string(wave.enemiesSpawned)).c_str());
        ImGui::Text(("Enemies Killed: " + std::to_string(wave.enemiesKilled)).c_str());
        ImGui::InputFloat("Prep Timer", &nPrepTimer);

        Wave nWave = {
            .state           = (WaveState)selected,
            .round           = (unsigned int)nRound,
            .spawnAvail      = (unsigned int)nSpawnAvail,
            .enemiesSpawned  = wave.enemiesSpawned,
            .enemiesKilled   = wave.enemiesKilled,
            .prepTimer       = std::chrono::duration<float>(nPrepTimer),
            .TEMP_spawnTimer = wave.TEMP_spawnTimer
        };

        registry.patch<Wave>(waveEntity, [selected, nWave](Wave& w) { w = nWave; });
    }
    ImGui::End();

    return isOpen;
}
