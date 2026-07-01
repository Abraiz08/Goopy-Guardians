#pragma once
#include <entt/entt.hpp>
#include "entt/entity/fwd.hpp"
#include "components.hpp"

class Module
{
protected:
    Module() {};
    virtual ~Module() = default;

    // common helpers
    inline static void         fireCommon(entt::registry& r, entt::entity tower, entt::entity target);
    inline static void         fireReroutingProjectile(entt::registry& r, entt::entity tower, entt::entity target);
    inline static entt::entity getNearestEnemy(entt::registry& r, entt::entity tower);
    inline static entt::entity getFurthestEnemy(entt::registry& r, entt::entity tower);
    inline static std::vector<entt::entity> getEnemiesInRange(entt::registry& r, entt::entity tower);

public:
    virtual void                       fireAt(entt::registry& r, entt::entity tower, entt::entity target) = 0;
    virtual entt::entity               target(entt::registry& r, entt::entity target)                     = 0;
    virtual TowerStats::towerBaseStats getBaseStats()                                                     = 0;
    virtual void                       applyToTower(entt::registry& r, entt::entity tower);
    virtual const char*                getTowerTextureName() const      = 0;
    virtual const char*                getProjectileTextureName() const = 0;
    virtual const char*                getModuleTextureName() const     = 0;
    virtual const char*                getModuleName() const            = 0;
    virtual const char*                getModuleInfoText() const        = 0;

    // Getters for the stats which account for the modifiers
    inline static int   getHealth(entt::registry const& r, entt::entity const& tower);
    inline static float getFireCooldown(entt::registry const& r, entt::entity const& tower);
    inline static float getProjectileDamage(entt::registry const& r, entt::entity const& tower);
    inline static float getProjectileSpeed(entt::registry const& r, entt::entity const& tower);
    inline static float getAttackRange(entt::registry const& r, entt::entity const& tower);
    inline static int   getGoopCostOn(entt::registry const& r, entt::entity const& tower);
};

#include "modules/module.inl"
