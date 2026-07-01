#pragma once
#include <entt/entt.hpp>

#include "system.hpp"

class MineralSystem : System
{
public:
    MineralSystem(entt::registry& r, GameGrid& g)
        : System(r, g)
    {
    }

    ~MineralSystem() = default;

    // spawns a mineral at the given position
    static entt::entity spawnMineral(entt::registry& r, float x, float y);

    // checks for minerals within player's pickup range and collects them
    void update(float dt) override;
};
