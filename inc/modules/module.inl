#pragma once
#include "modules/module.hpp"
#include <glm/gtx/norm.hpp>
#include <entt/entt.hpp>
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "projectile_system.inl"
#include "audio_system.hpp"

void Module::fireCommon(entt::registry& r, entt::entity tower, entt::entity target)
{
    r.patch<Tower>(tower, [](Tower& t) { t.sinceLastFired = 0.f; });
}

void Module::fireReroutingProjectile(entt::registry& r, entt::entity tower, entt::entity target)
{
    fireCommon(r, tower, target);

    // play projectile fire sound at tower position
    Position const& towerPos = r.get<Position>(tower);
    Tower&          t        = r.get<Tower>(tower);

    spawnReroutingProjectile(
        r,
        r.get<Position>(tower),
        target,
        getProjectileSpeed(r, tower),
        getProjectileDamage(r, tower),
        t.currentModule->getProjectileTextureName()
    );
}

entt::entity Module::getNearestEnemy(entt::registry& r, entt::entity tower)
{
    Position const& towerPos = r.get<Position>(tower);

    // Find and target the nearest enemy
    float        closestDistance = std::numeric_limits<float>::max();
    entt::entity closestEnemy    = entt::null;

    auto enemyView = r.view<Position, Tag<Tag_Enemy>>();

    for (auto& enemyEntity: enemyView)
    {
        Position const& enemyPos    = enemyView.get<Position>(enemyEntity);
        float           distance    = glm::distance2(towerPos.pos, enemyPos.pos);
        float           attackRange = getAttackRange(r, tower);

        if (distance <= attackRange * attackRange && distance < closestDistance)
        {
            closestDistance = distance;
            closestEnemy    = enemyEntity;
        }
    }

    return closestEnemy;
}

entt::entity Module::getFurthestEnemy(entt::registry& r, entt::entity tower)
{
    Position const& towerPos = r.get<Position>(tower);

    // Find and target the nearest enemy
    float        furthestDistance = std::numeric_limits<float>::min();
    entt::entity furthestEnemy    = entt::null;

    auto enemyView = r.view<Position, Tag<Tag_Enemy>>();

    for (auto& enemyEntity: enemyView)
    {
        Position const& enemyPos    = enemyView.get<Position>(enemyEntity);
        float           distance    = glm::distance2(towerPos.pos, enemyPos.pos);
        float           attackRange = getAttackRange(r, tower);

        if (distance <= attackRange * attackRange && distance > furthestDistance)
        {
            furthestDistance = distance;
            furthestEnemy    = enemyEntity;
        }
    }

    return furthestEnemy;
}

inline std::vector<entt::entity> Module::getEnemiesInRange(entt::registry& r, entt::entity tower)
{
    std::vector<entt::entity> result;
    if (!r.valid(tower) || !r.all_of<Position, TowerStats>(tower))
        return result;

    Position const& towerPos    = r.get<Position>(tower);
    float           attackRange = getAttackRange(r, tower);
    float           range2      = attackRange * attackRange;

    auto enemyView = r.view<Position, Tag<Tag_Enemy>>();
    result.reserve(enemyView.size_hint()); // upper bound

    for (auto enemy: enemyView)
    {
        Position const& enemyPos = enemyView.get<Position>(enemy);
        if (glm::distance2(towerPos.pos, enemyPos.pos) <= range2)
            result.push_back(enemy);
    }

    return result;
}

int Module::getHealth(entt::registry const& r, entt::entity const& tower)
{
    auto& towerComp = r.get<TowerStats>(tower);

    // Calculate health: (base + flat_modifier) * (1 + percent_modifier)
    int   baseHealth = towerComp.baseStats.health;
    int   flatMod    = towerComp.modifiers.healthFlat;
    float percentMod = towerComp.modifiers.healthPercent;

    return static_cast<int>((baseHealth + flatMod) * (1.0f + percentMod));
}

float Module::getFireCooldown(entt::registry const& r, entt::entity const& tower)
{
    auto& towerComp = r.get<TowerStats>(tower);

    // Calculate cooldown: (base + flat_modifier) * (1 + percent_modifier)
    float baseCooldown = towerComp.baseStats.fireCooldown;
    float flatMod      = towerComp.modifiers.fireCooldownFlat;
    float percentMod   = towerComp.modifiers.fireCooldownPercent;

    return (baseCooldown + flatMod) * (1.0f + percentMod);
}

float Module::getProjectileDamage(entt::registry const& r, entt::entity const& tower)
{
    auto& towerComp = r.get<TowerStats>(tower);

    // Calculate damage: (base + flat_modifier) * (1 + percent_modifier)
    float baseDamage = towerComp.baseStats.projectileDamage;
    float flatMod    = towerComp.modifiers.projectileDamageFlat;
    float percentMod = towerComp.modifiers.projectileDamagePercent;

    return (baseDamage + flatMod) * (1.0f + percentMod);
}

float Module::getProjectileSpeed(entt::registry const& r, entt::entity const& tower)
{
    auto& towerComp = r.get<TowerStats>(tower);

    // Calculate speed: (base + flat_modifier) * (1 + percent_modifier)
    float baseSpeed  = towerComp.baseStats.projectileSpeed;
    float flatMod    = towerComp.modifiers.projectileSpeedFlat;
    float percentMod = towerComp.modifiers.projectileSpeedPercent;

    return (baseSpeed + flatMod) * (1.0f + percentMod);
}

float Module::getAttackRange(entt::registry const& r, entt::entity const& tower)
{
    auto& towerComp = r.get<TowerStats>(tower);

    // Calculate range: (base + flat_modifier) * (1 + percent_modifier)
    float baseRange  = towerComp.baseStats.attackRange;
    float flatMod    = towerComp.modifiers.attackRangeFlat;
    float percentMod = towerComp.modifiers.attackRangePercent;

    return (baseRange + flatMod) * (1.0f + percentMod);
}

int Module::getGoopCostOn(entt::registry const& r, entt::entity const& tower)
{
    auto& towerComp = r.get<TowerStats>(tower);

    // Calculate cost: (base + flat_modifier) * (1 + percent_modifier)
    int   baseCost   = towerComp.baseStats.goopCost;
    int   flatMod    = towerComp.modifiers.goopCostFlat;
    float percentMod = towerComp.modifiers.goopCostPercent;

    return static_cast<int>((baseCost + flatMod) * (1.0f + percentMod));
}
