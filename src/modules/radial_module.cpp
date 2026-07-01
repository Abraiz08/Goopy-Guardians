#define _USE_MATH_DEFINES
#include "modules/radial_module.hpp"
#include <glm/gtx/norm.hpp>
#include <entt/entt.hpp>
#include <projectile_system.inl>
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include <cmath>
#include <macros.hpp>

RadialModule RadialModule::sRadialModule{};

const TowerStats::towerBaseStats RadialModule::sRadialStats = {
    .health           = 150,
    .fireCooldown     = 2.0, // seconds
    .projectileDamage = 2.0f,
    .projectileSpeed  = 300.f, // pixels per second
    .attackRange      = 130.f, // pixels
    .goopCost         = 40,
};

void RadialModule::fireAt(entt::registry& r, entt::entity tower, entt::entity target)
{
    Position const& towerPos = r.get<Position>(tower);
    float           speed    = getProjectileSpeed(r, tower);
    int             damage   = getProjectileDamage(r, tower);
    float           maxDist  = getAttackRange(r, tower);
    constexpr float twoPi    = 2 * M_PI;

    for (int i = 0; i < NUM_PROJECTILES; ++i)
    {
        float     angle = (twoPi * i) / NUM_PROJECTILES;
        glm::vec2 dir(std::cos(angle), std::sin(angle));
        spawnDirectionalProjectile(r, towerPos, dir, speed, damage, maxDist, tower);
    }
    aoeDamage(r, tower);

    // Reset cooldown
    r.patch<Tower>(tower, [](Tower& t) { t.sinceLastFired = 0.f; });
}

entt::entity RadialModule::target(entt::registry& r, entt::entity tower)
{
    return getNearestEnemy(r, tower);
}

void RadialModule::applyToTower(entt::registry& r, entt::entity tower)
{
    Module::applyToTower(r, tower);
}

// TODO: maybe move this?
void RadialModule::aoeDamage(entt::registry& r, entt::entity tower)
{
    const Position& pos    = r.get<Position>(tower);
    const float     radius = getAttackRange(r, tower);
    const int       damage = (int)glm::round(getProjectileDamage(r, tower));
    applyAoEDamage(r, pos.pos, radius, damage);
}
