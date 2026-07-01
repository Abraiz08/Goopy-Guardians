#include "modules/sniper_module.hpp"
#include <glm/gtx/norm.hpp>
#include <entt/entt.hpp>
#include <projectile_system.hpp>
#include "components.hpp"
#include "entt/entity/fwd.hpp"

SniperModule SniperModule::sSniperModule{};

const TowerStats::towerBaseStats SniperModule::sSniperStats = {
    .health           = 50,
    .fireCooldown     = 2.5f, // seconds
    .projectileDamage = 5.f,
    .projectileSpeed  = 750.f,     // pixels per second
    .attackRange      = 1000000.f, // pixels
    .goopCost         = 50,
};

void SniperModule::fireAt(entt::registry& r, entt::entity tower, entt::entity target)
{
    fireReroutingProjectile(r, tower, target);
    Position const& towerPos = r.get<Position>(tower);
    Audio::playSoundAt("sniper_projectile_fire", towerPos.pos, 0.4f);
}

entt::entity SniperModule::target(entt::registry& r, entt::entity tower)
{
    // Sniper towers prioritize boss enemies
    // Optimized: check boss view first (usually 0 or 1 entity)
    auto bossView = r.view<Tag<Tag_Enemy_Boss>, Position>();

    if (!(bossView.begin() == bossView.end()))
    {
        // Boss exists - check if in range
        const Position& towerPos    = r.get<Position>(tower);
        float           attackRange = getAttackRange(r, tower);
        float           range2      = attackRange * attackRange;

        for (auto bossEntity: bossView)
        {
            const Position& bossPos   = bossView.get<Position>(bossEntity);
            float           distance2 = glm::distance2(towerPos.pos, bossPos.pos);

            if (distance2 <= range2)
            {
                // Boss is in range - prioritize it
                return bossEntity;
            }
        }
    }

    // No boss in range - use normal furthest enemy targeting
    return getFurthestEnemy(r, tower);
}

void SniperModule::applyToTower(entt::registry& r, entt::entity tower)
{
    Module::applyToTower(r, tower);
}
