#pragma once
#include <entt/entt.hpp>
#include "modules/module.hpp"
#include "components.hpp"

class SniperModule : public Module
{
private:
    SniperModule() {};
    ~SniperModule() = default;

public:
    virtual void         fireAt(entt::registry& r, entt::entity tower, entt::entity target) override;
    virtual entt::entity target(entt::registry& r, entt::entity target) override;

    virtual TowerStats::towerBaseStats getBaseStats() override { return sSniperStats; }

    virtual void applyToTower(entt::registry& r, entt::entity tower) override;

    virtual const char* getTowerTextureName() const override { return "tower_sniper"; }

    virtual const char* getProjectileTextureName() const override { return "projectile_sniper"; }

    virtual const char* getModuleTextureName() const override { return "module_sniper"; }

    virtual const char* getModuleName() const override { return "Sniper"; }

    virtual const char* getModuleInfoText() const override { return "Sniper Module: hard-hitting\nbut slow-firing"; }

    static SniperModule                     sSniperModule;
    static const TowerStats::towerBaseStats sSniperStats;
};
