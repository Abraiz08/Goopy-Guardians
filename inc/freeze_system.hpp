#pragma once
#include "game_grid.hpp"
#include "system.hpp"
#include <entt/entt.hpp>

class FreezeSystem : System
{
private:
public:
    FreezeSystem(entt::registry& r, GameGrid& gg)
        : System(r, gg)
    {
    }

    ~FreezeSystem() = default;

    // updates frozen entities, decrements duration, removes component when expired
    virtual void update(float dt) override;
};
