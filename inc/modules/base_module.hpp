#pragma once
#include <entt/entt.hpp>
#include "entt/entity/fwd.hpp"
#include "modules/module.hpp"
#include "components.hpp"

class BaseModule : public Module
{
private:
    BaseModule() {};
    ~BaseModule() = default;

public:
    static const TowerStats::towerBaseStats sBaseStats;
    virtual void                            fireAt(entt::registry& r, entt::entity tower, entt::entity target) override;
    virtual entt::entity                    target(entt::registry& r, entt::entity target) override;

    virtual TowerStats::towerBaseStats getBaseStats() override { return sBaseStats; }

    virtual void applyToTower(entt::registry& r, entt::entity tower) override;

    virtual const char* getTowerTextureName() const override { return "tower"; }

    virtual const char* getProjectileTextureName() const override { return "projectile_base"; }

    virtual const char* getModuleTextureName() const override { return "default"; }

    virtual const char* getModuleName() const override { return "Basic"; }

    virtual const char* getModuleInfoText() const override { return "Basic Module"; }

    static BaseModule sBaseModule;
};
