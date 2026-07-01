#include "modules/base_module.hpp"
#include <glm/gtx/norm.hpp>
#include <entt/entt.hpp>
#include <projectile_system.inl>
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "audio_system.hpp"

BaseModule BaseModule::sBaseModule{};

const TowerStats::towerBaseStats BaseModule::sBaseStats = {
    .health           = 100,
    .fireCooldown     = 0.5f, // seconds
    .projectileDamage = 1.f,
    .projectileSpeed  = 200.f, // pixels per second
    .attackRange      = 200.f, // pixels
    .goopCost         = 20,
};

void BaseModule::fireAt(entt::registry& r, entt::entity tower, entt::entity target)
{
    fireReroutingProjectile(r, tower, target);
    Position const& towerPos = r.get<Position>(tower);
    Audio::playSoundAt("base_projectile_fire", towerPos.pos, 0.6f);
}

entt::entity BaseModule::target(entt::registry& r, entt::entity tower)
{
    return getNearestEnemy(r, tower);
}

void BaseModule::applyToTower(entt::registry& r, entt::entity tower)
{
    Module::applyToTower(r, tower);
}
