#include "imgui/imgui_particle_list.hpp"
#include "components.hpp"
#include "components.inl"
#include <entt/entt.hpp>
#include <imgui.h>

bool ImGuiParticleListWindow::render()
{
    bool isOpen = true;
    if (ImGui::Begin("Particles", &isOpen, ImGuiWindowFlags_None))
    {
        auto simpleColoredEmitters = registry.view<SimpleColoredParticleEmitter>();

        ImGui::BeginTable("Particle Emitters", 2, ImGuiTableFlags_BordersH | ImGuiTableFlags_Resizable);
        size_t i = 0;
        for (auto entity: simpleColoredEmitters)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            DebugInfo* di = registry.try_get<DebugInfo>(entity);
            if (di)
            {
                ImGui::Text("%s", (di->name + "(" + std::to_string((unsigned int)entity) + ")").c_str());
                ImGui::TableSetColumnIndex(1);
                imguiDrawComponent(*di);
            }
            else
            {
                ImGui::Text("UNKNOWN (%d)", (unsigned int)entity);
                ImGui::TableSetColumnIndex(1);
            }
            // DO NOT PUT ANY COMPONENTS ABOVE THIS PUSHID
            ImGui::PushID(i);

            SimpleColoredParticleEmitter* scpe = registry.try_get<SimpleColoredParticleEmitter>(entity);
            if (scpe)
                imguiDrawComponent(*scpe);

            ImGui::PopID();
            ++i;
        }
        ImGui::EndTable();
    }
    ImGui::End();

    return isOpen;
}
