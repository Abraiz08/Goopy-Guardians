#pragma once
#include <entt/entt.hpp>
#include "modules/module.hpp"
#include "components.hpp"

class RadialModule : public Module
{
private:
    RadialModule() {};
    ~RadialModule()           = default;
    const int NUM_PROJECTILES = 16;

public:
    virtual void         fireAt(entt::registry& r, entt::entity tower, entt::entity target) override;
    virtual entt::entity target(entt::registry& r, entt::entity target) override;

    virtual TowerStats::towerBaseStats getBaseStats() override { return sRadialStats; }

    virtual void applyToTower(entt::registry& r, entt::entity tower) override;

    virtual const char* getTowerTextureName() const override { return "tower_radial"; }

    virtual const char* getProjectileTextureName() const override { return "projectile_radial"; }

    // TODO make call to proper texture
    virtual const char* getModuleTextureName() const override { return "module_radial"; }

    virtual const char* getModuleName() const override { return "Radial"; }

    virtual const char* getModuleInfoText() const override { return "Radial Module: fires in all \ndriections"; }

    void aoeDamage(entt::registry& r, entt::entity tower);

    static RadialModule                     sRadialModule;
    static const TowerStats::towerBaseStats sRadialStats;
};
