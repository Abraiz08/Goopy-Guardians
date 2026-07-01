#pragma once
#include <entt/entt.hpp>
#include "modules/module.hpp"
#include "components.hpp"

class MortarModule : public Module
{
private:
    MortarModule() {};
    ~MortarModule() = default;

public:
    virtual void         fireAt(entt::registry& r, entt::entity tower, entt::entity target) override;
    virtual entt::entity target(entt::registry& r, entt::entity tower) override;

    virtual TowerStats::towerBaseStats getBaseStats() override { return sMortarStats; }

    virtual void applyToTower(entt::registry& r, entt::entity tower) override;

    virtual const char* getTowerTextureName() const override { return "tower_mortar"; }

    virtual const char* getProjectileTextureName() const override { return "projectile_mortar"; }

    virtual const char* getModuleTextureName() const override { return "module_mortar"; }

    virtual const char* getModuleName() const override { return "Mortar"; }

    virtual const char* getModuleInfoText() const override
    {
        return "Mortar Module: lobs an explosive\n"
               "shell towards the enemy";
    }

    static MortarModule                     sMortarModule;
    static const TowerStats::towerBaseStats sMortarStats;
};
