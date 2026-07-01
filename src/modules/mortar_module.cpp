#include "modules/mortar_module.hpp"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>
#include <projectile_system.inl>
#include "components.hpp"

MortarModule MortarModule::sMortarModule{};

const TowerStats::towerBaseStats MortarModule::sMortarStats = {
    .health           = 120,
    .fireCooldown     = 3.8f,
    .projectileDamage = 7.f,
    .projectileSpeed  = 200.f,
    .attackRange      = 310.f,
    .goopCost         = 50,
};

entt::entity MortarModule::target(entt::registry& r, entt::entity tower)
{
    return getNearestEnemy(r, tower);
}

void MortarModule::applyToTower(entt::registry& r, entt::entity tower)
{
    Module::applyToTower(r, tower);
}

void MortarModule::fireAt(entt::registry& r, entt::entity tower, entt::entity target)
{
    if (!r.valid(tower) || !r.valid(target) || !r.all_of<Position>(tower) || !r.all_of<Position>(target))
        return;

    const Position& towerPos  = r.get<Position>(tower);
    const Position& enemyPos  = r.get<Position>(target);
    const glm::vec2 start     = towerPos.pos;
    const glm::vec2 impactPos = enemyPos.pos; // snapshot at fire time

    const float speed    = getProjectileSpeed(r, tower);
    const float distance = glm::length(impactPos - start);
    const float duration = glm::max(0.8f, distance / glm::max(1.0f, speed)); // time-of-flight
    const int   damage   = (int)glm::round(getProjectileDamage(r, tower));
    const float radius   = 50.f;

    // Arc height scales with distance
    const float arcHeight = glm::clamp(distance * 0.60f, 48.f, 240.f);
    spawnMortarProjectile(r, towerPos, impactPos, duration, arcHeight, damage, radius);

    // Reset cooldown
    r.patch<Tower>(tower, [](Tower& t) { t.sinceLastFired = 0.f; });
}
