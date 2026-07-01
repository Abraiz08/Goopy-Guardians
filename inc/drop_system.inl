#pragma once
#include <entt/entt.hpp>
#include "macros.hpp"
#include "items/enhancer_item.hpp"
#include "items/module_item.hpp"
#include "modules/sniper_module.hpp"
#include "modules/radial_module.hpp"
#include "modules/mortar_module.hpp"
#include "modules/aerial_module.hpp"
#include "tools/freeze_tool.hpp"
#include "components.hpp"
#include "tools/portal_gun_tool.hpp"

// Deterministic enhancer definitions.
struct EnhancerDefinitions
{
    TowerStats::towerModifiers mods;
    const char*                enhancerLabel;
};

// Order: Health, Damage, FireCooldown, GoopCost, Range
static constexpr EnhancerDefinitions CommonEnhancerDefs[]{
    {                TowerStats::towerModifiers{.healthFlat = 10},        "COMMON HEALTH"},
    {TowerStats::towerModifiers{.projectileDamagePercent = 0.10f},        "COMMON DAMAGE"},
    {      TowerStats::towerModifiers{.fireCooldownFlat = -0.02f}, "COMMON FIRE COOLDOWN"},
    {              TowerStats::towerModifiers{.goopCostFlat = -3},     "COMMON GOOP COST"},
    {     TowerStats::towerModifiers{.attackRangePercent = 0.05f},         "COMMON RANGE"},
};

static constexpr EnhancerDefinitions UncommonEnhancerDefs[]{
    {                TowerStats::towerModifiers{.healthFlat = 20},        "UNCOMMON HEALTH"},
    {TowerStats::towerModifiers{.projectileDamagePercent = 0.15f},        "UNCOMMON DAMAGE"},
    {      TowerStats::towerModifiers{.fireCooldownFlat = -0.05f}, "UNCOMMON FIRE COOLDOWN"},
    {              TowerStats::towerModifiers{.goopCostFlat = -6},     "UNCOMMON GOOP COST"},
    {     TowerStats::towerModifiers{.attackRangePercent = 0.10f},         "UNCOMMON RANGE"},
};

static constexpr EnhancerDefinitions RareEnhancerDefs[]{
    {                TowerStats::towerModifiers{.healthFlat = 30},        "RARE HEALTH"},
    {TowerStats::towerModifiers{.projectileDamagePercent = 0.20f},        "RARE DAMAGE"},
    {      TowerStats::towerModifiers{.fireCooldownFlat = -0.08f}, "RARE FIRE COOLDOWN"},
    {              TowerStats::towerModifiers{.goopCostFlat = -9},     "RARE GOOP COST"},
    {     TowerStats::towerModifiers{.attackRangePercent = 0.15f},         "RARE RANGE"},
};

template<size_t N>
static entt::entity spawnEnhancer(
    entt::registry&                        registry,
    std::uniform_real_distribution<float>& unif,
    std::default_random_engine&            re,
    const EnhancerDefinitions (&defs)[N],
    Rarity rarity
)
{
    float  rnd = unif(re);
    size_t idx = static_cast<size_t>(rnd * N);
    if (idx >= N)
        idx = N - 1;

    DEBUG_PRINTLN(defs[idx].enhancerLabel);
    return EnhancerItem::spawnEnhancerItem(registry, glm::vec2(0.f, 0.f), defs[idx].mods, rarity);
}

entt::entity DropSystem::makeCommonDrop()
{
    return spawnEnhancer(registry, unif, re, CommonEnhancerDefs, Rarity::Common);
}

entt::entity DropSystem::makeUncommonDrop()
{
    return spawnEnhancer(registry, unif, re, UncommonEnhancerDefs, Rarity::Uncommon);
}

entt::entity DropSystem::makeRareDrop()
{
    return spawnEnhancer(registry, unif, re, RareEnhancerDefs, Rarity::Rare);
}

entt::entity DropSystem::makeEpicDrop()
{
    float modRnd = unif(re);
    if (modRnd < (1.f / 4.f))
    {
        DEBUG_PRINTLN("SNIPER MODULE");
        return ModuleItem::spawnModuleItem(registry, &SniperModule::sSniperModule, glm::vec2(0.f, 0.f));
    }
    else if (modRnd < (2.f / 4.f))
    {
        DEBUG_PRINTLN("MORTAR MODULE");
        return ModuleItem::spawnModuleItem(registry, &MortarModule::sMortarModule, glm::vec2(0.f, 0.f));
    }
    else if (modRnd < (3.f / 4.f))
    {
        DEBUG_PRINTLN("AERIAL MODULE");
        return ModuleItem::spawnModuleItem(registry, &AerialModule::sAerialModule, glm::vec2(0.f, 0.f));
    }
    else
    {
        DEBUG_PRINTLN("RADIAL MODULE");
        return ModuleItem::spawnModuleItem(registry, &RadialModule::sRadialModule, glm::vec2(0.f, 0.f));
    }
}

entt::entity DropSystem::makeLegendaryDrop()
{
    float modRnd = unif(re);
    if (modRnd < (1.f / 2.f))
    {
        if (registry.view<FreezeToolCooldown>().empty())
            return FreezeToolItem::spawnFreezeToolItem(registry, glm::vec2(0.f, 0.f));
    }
    else
    {
        if (registry.view<PortalGunState>().empty())
            return PortalGunToolItem::spawnPortalGunToolItem(registry, glm::vec2(0.f, 0.f));
    }
    return makeRareDrop();
}
