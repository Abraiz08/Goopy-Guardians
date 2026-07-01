#include "imgui/imgui_entity_list.hpp"
#include "components.hpp"
#include "components.inl"
#include "entt/entity/fwd.hpp"
#include "imgui.h"
#include <string>

bool ImGuiEntityListWindow::render()
{
    bool isOpen = true;
    if (ImGui::Begin("Entity List", &isOpen, ImGuiWindowFlags_None))
    {
        // make a view of all entities
        //  MAKE SURE TO ADD ANY COMPONENTS YOU CREATE HERE TOO
        auto viewAll = registry.view<entt::entity>();

        ImGui::BeginTable("Entities", 2, ImGuiTableFlags_BordersH | ImGuiTableFlags_Resizable);
        size_t i = 0;
        for (auto entity: viewAll)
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

            // TODO: make this collapsible (for now it's fine as-is I think, but as entity count and component count
            // grows, we want to collapse and filter this stuff)

            // draw all components

            Player* pl = registry.try_get<Player>(entity);
            if (pl)
                imguiDrawComponent(*pl);

            Position* p = registry.try_get<Position>(entity);
            if (p)
                imguiDrawComponent(*p);

            Motion* m = registry.try_get<Motion>(entity);
            if (m)
                imguiDrawComponent(*m);

            SpriteRenderer* sr = registry.try_get<SpriteRenderer>(entity);
            if (sr)
                imguiDrawComponent(*sr);

            GameInfo* gi = registry.try_get<GameInfo>(entity);
            if (gi)
                imguiDrawComponent(*gi);

            TrackingProjectile* tp = registry.try_get<TrackingProjectile>(entity);
            if (tp)
                imguiDrawComponent(*tp);

            InterpolatedProjectile* ip = registry.try_get<InterpolatedProjectile>(entity);
            if (ip)
                imguiDrawComponent(*ip);

            ReroutingProjectile* rp = registry.try_get<ReroutingProjectile>(entity);
            if (rp)
                imguiDrawComponent(*rp);

            MortarProjectile* mp = registry.try_get<MortarProjectile>(entity);
            if (mp)
                imguiDrawComponent(*mp);

            Tower* t = registry.try_get<Tower>(entity);
            if (t)
                imguiDrawComponent(*t);

            Health* h = registry.try_get<Health>(entity);
            if (h)
                imguiDrawComponent(*h);

            PathfindingAStar* pf = registry.try_get<PathfindingAStar>(entity);
            if (pf)
                imguiDrawComponent(*pf);

            TextRenderer* tr = registry.try_get<TextRenderer>(entity);
            if (tr)
                imguiDrawComponent(*tr);

            Wave* w = registry.try_get<Wave>(entity);
            if (w)
                imguiDrawComponent(*w);

            // DO NOT PUT ANY COMPONENTS AFTER THIS LINE POPID
            ImGui::PopID();
            ++i;
        }
        ImGui::EndTable();
    }
    ImGui::End();

    return isOpen;
}
