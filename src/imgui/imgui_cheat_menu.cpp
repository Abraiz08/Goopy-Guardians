#include "imgui/imgui_cheat_menu.hpp"
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "imgui.h"
#include "items/enhancer_item.hpp"
#include "items/module_item.hpp"
#include "mineral_system.hpp"
#include "modules/radial_module.hpp"
#include "modules/sniper_module.hpp"
#include "modules/mortar_module.hpp"
#include "modules/aerial_module.hpp"

#include "tools/freeze_tool.hpp"
#include "tools/magnet_tool.hpp"
#include "tools/wrench_tool.hpp"
#include "tools/portal_gun_tool.hpp"

#define DEFINE_SPAWN_ENHANCER_INT(NAME)                                                                        \
    void spawn_##NAME(entt::registry& r, float v)                                                              \
    {                                                                                                          \
        auto mods = TowerStats::towerModifiers{                                                                \
            .NAME = (int)v,                                                                                    \
        };                                                                                                     \
        EnhancerItem::spawnEnhancerItem(r, r.get<Position>(r.view<Player>().front()).pos, mods, Rarity::None); \
    }

#define DEFINE_SPAWN_ENHANCER(NAME)                                                                            \
    void spawn_##NAME(entt::registry& r, float v)                                                              \
    {                                                                                                          \
        auto mods = TowerStats::towerModifiers{                                                                \
            .NAME = v,                                                                                         \
        };                                                                                                     \
        EnhancerItem::spawnEnhancerItem(r, r.get<Position>(r.view<Player>().front()).pos, mods, Rarity::None); \
    }

#define DEFINE_SPAWN_ENHANCER_PERCENT(NAME)                                                                    \
    void spawn_##NAME(entt::registry& r, float v)                                                              \
    {                                                                                                          \
        auto mods = TowerStats::towerModifiers{                                                                \
            .NAME = v / 100.0f, /* divide by 100 so UI input of "50" = 50% = 0.5 internal */                   \
        };                                                                                                     \
        EnhancerItem::spawnEnhancerItem(r, r.get<Position>(r.view<Player>().front()).pos, mods, Rarity::None); \
    }

constexpr const size_t NumOptions = 12;

constexpr const char* ModifierNames[NumOptions] = {
    "Health (flat)",
    "Health (percent)",
    "Cooldown (flat)",
    "Cooldown (percent)",
    "Damage (flat)",
    "Damage (percent)",
    "Speed (flat)",
    "Speed (percent)",
    "Range (flat)",
    "Range (percent)",
    "Cost (flat)",
    "Cost (percent)",
};

DEFINE_SPAWN_ENHANCER_INT(healthFlat);
DEFINE_SPAWN_ENHANCER_PERCENT(healthPercent);
DEFINE_SPAWN_ENHANCER(fireCooldownFlat);
DEFINE_SPAWN_ENHANCER_PERCENT(fireCooldownPercent);
DEFINE_SPAWN_ENHANCER(projectileDamageFlat);
DEFINE_SPAWN_ENHANCER_PERCENT(projectileDamagePercent);
DEFINE_SPAWN_ENHANCER(projectileSpeedFlat);
DEFINE_SPAWN_ENHANCER_PERCENT(projectileSpeedPercent);
DEFINE_SPAWN_ENHANCER(attackRangeFlat);
DEFINE_SPAWN_ENHANCER_PERCENT(attackRangePercent);

void spawn_goopCostFlat(entt::registry& r, float v)
{
    auto mods = TowerStats::towerModifiers{
        .goopCostFlat = (int)v,
    };
    EnhancerItem::spawnEnhancerItem(r, r.get<Position>(r.view<Player>().front()).pos, mods, Rarity::None);
}

void spawn_goopCostPercent(entt::registry& r, float v)
{
    auto mods = TowerStats::towerModifiers{
        .goopCostPercent = v / 100.0f, // divide by 100 for percentage
    };
    EnhancerItem::spawnEnhancerItem(r, r.get<Position>(r.view<Player>().front()).pos, mods, Rarity::None);
}

void (*dispatchMap[NumOptions])(entt::registry& r, float v) = {
    spawn_healthFlat,
    spawn_healthPercent,
    spawn_fireCooldownFlat,
    spawn_fireCooldownPercent,
    spawn_projectileDamageFlat,
    spawn_projectileDamagePercent,
    spawn_projectileSpeedFlat,
    spawn_projectileSpeedPercent,
    spawn_attackRangeFlat,
    spawn_attackRangePercent,
    spawn_goopCostFlat,
    spawn_goopCostPercent,
};

bool ImGuiCheatMenuWindow::render()
{
    bool isOpen = true;
    if (ImGui::Begin("Cheat Menu", &isOpen, ImGuiWindowFlags_None))
    {
        // Hive Controls
        ImGui::SeparatorText("Hive");

        GameInfo const& gi       = registry.get<GameInfo>(registry.view<GameInfo>().front());
        int             minerals = gi.mineralCount;
        Health const&   hp       = registry.get<Health>(registry.view<Hive>().front());
        int             hpCurr   = hp.current;
        int             hpMax    = hp.max;

        ImGui::InputInt("HP current", &hpCurr);
        ImGui::InputInt("HP max", &hpMax);
        if (hpCurr != hp.current || hpMax != hp.max)
            registry.patch<Health>(
                registry.view<Hive>().front(),
                [hpCurr, hpMax](Health& h)
                {
                    h.current = hpCurr;
                    h.max     = hpMax;
                }
            );
        ImGui::InputInt("Minerals", &minerals);
        if (minerals != gi.mineralCount)
            registry.patch<GameInfo>(
                registry.view<GameInfo>().front(), [minerals](GameInfo& gi) { gi.mineralCount = minerals; }
            );

        // Enhancer dropping
        ImGui::SeparatorText("Enhancers");

        // flat value ranges:
        ImGui::InputFloat("Value", &enhancerVal);
        // types of enhancers
        if (ImGui::BeginCombo("Enhancer Type", ModifierNames[enhancerType], ImGuiComboFlags_None))
        {
            for (size_t i = 0; i < NumOptions; ++i)
            {
                const bool isSelected = (enhancerType == i);
                if (ImGui::Selectable(ModifierNames[i], isSelected))
                    enhancerType = i;

                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }
        if (ImGui::Button("Spawn"))
            dispatchMap[enhancerType](registry, enhancerVal);

        glm::vec2 p = registry.get<Position>(registry.view<Player>().front()).pos;

        // Modules
        ImGui::SeparatorText("Modules");

        if (ImGui::Button("Spawn Sniper"))
            ModuleItem::spawnModuleItem(registry, &SniperModule::sSniperModule, p);

        if (ImGui::Button("Spawn Radial"))
            ModuleItem::spawnModuleItem(registry, &RadialModule::sRadialModule, p);

        if (ImGui::Button("Spawn Mortar"))
            ModuleItem::spawnModuleItem(registry, &MortarModule::sMortarModule, p);

        if (ImGui::Button("Spawn Aerial"))
            ModuleItem::spawnModuleItem(registry, &AerialModule::sAerialModule, p);

        // Tools
        ImGui::SeparatorText("Tools");
        if (ImGui::Button("Spawn Wrench"))
            WrenchToolItem::spawnWrenchToolItem(registry, p);

        if (ImGui::Button("Spawn Freeze Gun"))
            FreezeToolItem::spawnFreezeToolItem(registry, p);

        if (ImGui::Button("Spawn Portal Gun"))
            PortalGunToolItem::spawnPortalGunToolItem(registry, p);

        if (ImGui::Button("Spawn Magnet"))
            MagnetToolItem::spawnMagnetToolItem(registry, p);

        // Minerals
        ImGui::SeparatorText("Minerals");
        ImGui::InputInt("Spawn Count", &mineralSpawnCount);
        if (mineralSpawnCount < 1)
            mineralSpawnCount = 1;
        if (mineralSpawnCount > 50)
            mineralSpawnCount = 50;

        if (ImGui::Button("Spawn Minerals"))
        {
            for (int i = 0; i < mineralSpawnCount; ++i)
            {
                float offsetX = static_cast<float>((i % 5) - 2) * 20.0f;
                float offsetY = static_cast<float>((i / 5) - 2) * 20.0f;
                MineralSystem::spawnMineral(registry, p.x + offsetX, p.y + offsetY);
            }
        }
    }
    ImGui::End();

    return isOpen;
}
