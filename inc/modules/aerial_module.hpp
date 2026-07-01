#pragma once
#include <entt/entt.hpp>
#include "modules/module.hpp"
#include "components.hpp"

class AerialModule : public Module
{
private:
    AerialModule() {};
    ~AerialModule() = default;

    static entt::entity getNearestVolitantEnemy(entt::registry& r, entt::entity tower);

public:
    virtual void         fireAt(entt::registry& r, entt::entity tower, entt::entity target) override;
    virtual entt::entity target(entt::registry& r, entt::entity tower) override;

    virtual TowerStats::towerBaseStats getBaseStats() override { return sAerialStats; }

    virtual void applyToTower(entt::registry& r, entt::entity tower) override;

    virtual const char* getTowerTextureName() const override { return "tower_air"; }

    virtual const char* getProjectileTextureName() const override { return "projectile_air"; }

    virtual const char* getModuleTextureName() const override { return "module_air"; }

    virtual const char* getModuleName() const override { return "Aerial"; }

    virtual const char* getModuleInfoText() const override { return "Aerial Module: fires a\nburst at flying enemies"; }

    static AerialModule                     sAerialModule;
    static const TowerStats::towerBaseStats sAerialStats;
};
