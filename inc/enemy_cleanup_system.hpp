#pragma once
#include <entt/entt.hpp>

#include "system.hpp"

class MineralSystem;

class EnemyCleanupSystem : System
{
public:
    EnemyCleanupSystem(entt::registry& r, GameGrid& g)
        : System(r, g)
        , m_mineralSystem(nullptr)
    {
    }

    ~EnemyCleanupSystem() = default;

    void setMineralSystem(MineralSystem* mineralSystem) { m_mineralSystem = mineralSystem; }

    void update(float dt) override;

private:
    MineralSystem* m_mineralSystem;
};
