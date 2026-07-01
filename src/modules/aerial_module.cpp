#include "modules/aerial_module.hpp"
#include <glm/gtx/norm.hpp>
#include <entt/entt.hpp>
#include <projectile_system.inl>
#include "components.hpp"
#include "audio_system.hpp"
#include <iostream>

AerialModule AerialModule::sAerialModule{};

const TowerStats::towerBaseStats AerialModule::sAerialStats = {
    .health           = 70,
    .fireCooldown     = 2.0f, // full cooldown (after burst)
    .projectileDamage = 5.f,
    .projectileSpeed  = 220.f,
    .attackRange      = 210.f,
    .goopCost         = 30,
};

entt::entity AerialModule::getNearestVolitantEnemy(entt::registry& r, entt::entity tower)
{
    if (!r.valid(tower) || !r.all_of<Position>(tower))
        return entt::null;

    Position const& towerPos = r.get<Position>(tower);
    float           range    = getAttackRange(r, tower);
    float           range2   = range * range;

    float        closestDist2 = std::numeric_limits<float>::max();
    entt::entity closest      = entt::null;

    auto view = r.view<Position, Tag<Tag_Enemy_Volitant>>();
    for (auto e: view)
    {
        Position const& ep = view.get<Position>(e);
        float           d2 = glm::distance2(towerPos.pos, ep.pos);
        if (d2 <= range2 && d2 < closestDist2)
        {
            closestDist2 = d2;
            closest      = e;
        }
    }
    return closest;
}

entt::entity AerialModule::target(entt::registry& r, entt::entity tower)
{
    return getNearestVolitantEnemy(r, tower);
}

void AerialModule::applyToTower(entt::registry& r, entt::entity tower)
{
    Module::applyToTower(r, tower);
    auto& stats = r.get<TowerStats>(tower);

    if (!r.all_of<AerialModuleState>(tower))
    {
        AerialModuleState st;
        st.originalFlat    = stats.modifiers.fireCooldownFlat;
        st.originalPercent = stats.modifiers.fireCooldownPercent;
        r.emplace<AerialModuleState>(tower, st);
    }
    else
    {
        r.patch<AerialModuleState>(
            tower,
            [&](AerialModuleState& st)
            {
                st.shotsFired      = 0;
                st.inBurst         = false;
                st.originalFlat    = stats.modifiers.fireCooldownFlat;
                st.originalPercent = stats.modifiers.fireCooldownPercent;
            }
        );
    }
}

void AerialModule::fireAt(entt::registry& r, entt::entity tower, entt::entity target)
{
    if (!r.valid(tower) || !r.valid(target))
        return;
    if (!r.all_of<Position>(tower) || !r.all_of<Position>(target))
        return;
    if (!r.all_of<Tag<Tag_Enemy_Volitant>>(target))
        return;
    if (!r.all_of<AerialModuleState>(tower))
        return;

    auto& burst = r.get<AerialModuleState>(tower);
    auto& stats = r.get<TowerStats>(tower);

    // start burst
    if (!burst.inBurst)
    {
        burst.inBurst         = true;
        burst.shotsFired      = 0;
        burst.originalFlat    = stats.modifiers.fireCooldownFlat;
        burst.originalPercent = stats.modifiers.fireCooldownPercent;
    }

    fireReroutingProjectile(r, tower, target);
    const Position& towerPos = r.get<Position>(tower);
    Audio::playSoundAt("base_projectile_fire", towerPos.pos, 0.7f);

    burst.shotsFired++;
    bool finished = (burst.shotsFired >= burst.shotsPerBurst);

    if (!finished)
    {
        // modifiers shopuld not affect fire time while in burst
        stats.modifiers.fireCooldownPercent = 0.f;
        stats.modifiers.fireCooldownFlat    = burst.perShotInterval - stats.baseStats.fireCooldown;
    }
    // finish burst
    else
    {
        // restore modifiers for regular cooldown
        stats.modifiers.fireCooldownFlat    = burst.originalFlat;
        stats.modifiers.fireCooldownPercent = burst.originalPercent;
        burst.inBurst                       = false;
        burst.shotsFired                    = 0;
    }
    r.patch<Tower>(tower, [](Tower& t) { t.sinceLastFired = 0.f; });
}
