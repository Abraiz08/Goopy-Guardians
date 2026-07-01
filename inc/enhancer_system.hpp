#pragma once
#include <string>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "game_grid.hpp"
#include "components.hpp"
#include "holding_system.inl"

// Minimal system to spawn enhancer items, place them on the grid, and apply buffs to nearby towers.
class EnhancerSystem
{
public:
    EnhancerSystem(entt::registry& r, GameGrid& g)
        : registry(r)
        , gameGrid(g)
    {
        r.on_destroy<PlacedEnhancer>().connect<&EnhancerSystem::enhancerDestructionCleanup>(this);
    }

    // Spawn an enhancer as a pickup-able item
    entt::entity spawnEnhancerItem(glm::vec2 worldPos, const TowerStats::towerModifiers& mods, Rarity rarity);

    // Place an enhancer at worldPos
    // Converts the item into a placed enhancer
    // Applies its buffs to all nearby towers immediately.
    bool placeEnhancerDown(glm::vec2 worldPos, entt::entity enhancerItemEntity);

    // For applying buffs on demand if a new tower is created later near existing enhancers.
    void applyAllNearbyEnhancersToTower(entt::entity tower) const;

    // Handle dismantling of placed enhancers (hold E while looking at an enhancer).
    void handleEnhancerDestruction(float dt);

    // Update pulsating visual effects for placed enhancers
    void updateEnhancerEffects(float dt);

    void enhancerDestructionCleanup(entt::registry& registry, entt::entity enhancer);

    static inline glm::vec4 getEnhancerTint(TowerStats::towerModifiers const& mods, Rarity r)
    {
        glm::vec4 col{};
        if (mods.healthFlat > 0 || mods.healthPercent > 0)
            col = glm::vec4(0.f, 0.502f, 0.502f, 1.f); // teal
        else if (mods.fireCooldownFlat != 0.f || mods.fireCooldownPercent != 0.f)
            col = glm::vec4(0.949f, 0.396f, 0.22f, 1.f); // orange
        else if (mods.projectileDamageFlat > 0 || mods.projectileDamagePercent > 0)
            col = glm::vec4(0.933f, 0.243f, 0.502f, 1.f); // pink
        else if (mods.attackRangeFlat > 0 || mods.attackRangePercent > 0)
            col = glm::vec4(0.42f, 0.329f, 0.639f, 1.f); // purple
        else if (mods.goopCostFlat != 0 || mods.goopCostPercent != 0.f)
            col = glm::vec4(0.2f, 0.8f, 0.2f, 1.f); // green
        else
            col = glm::vec4(1.f, 1.f, 1.f, 1.f);

        return col;
    }

private:
    entt::registry& registry;
    GameGrid&       gameGrid;

    // Destruction stuff
    const float ENHANCER_DESTRUCTION_TIME = 0.5f;
    float       enhancerDestructionTimer  = 0.0f;

    entt::entity createPlacedEnhancer(glm::vec2 snappedPos, glm::ivec2 gridIdx, EnhancerHolder& enhancer);

    static void addModifiers(TowerStats::towerModifiers& dst, const TowerStats::towerModifiers& src);

    static bool towerInEnhancerNeighborhood(glm::ivec2 towerCenter, glm::ivec2 enhancerCell);

    void applyBuffsAroundCell(glm::ivec2 gridIdx, const entt::entity enhancerEntity) const;

    void addEnhancerToCollisionMap(entt::entity& enhancer);

    void removeEnhancerFromCollisionMap(entt::entity& enhancer);

    // Recompute and set total enhancer modifiers for a single tower
    void recomputeEnhancerModifiersForTower(entt::entity tower) const;

    const glm::vec2 PROGRESS_BAR_OFFSET     = glm::vec2(0.0f, -20.0f);
    const float     MAX_PROGRESS_BAR_LENGTH = 24.0;
    ProgressBar*    pbToHide                = nullptr;
};
