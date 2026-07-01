#pragma once
#include "game_grid.hpp"
#include "system.hpp"
#include "items/item.hpp"
#include <entt/entt.hpp>

class ItemSystem : System
{
private:
public:
    ItemSystem(entt::registry& r, GameGrid& gg)
        : System(r, gg)
    {
    }

    ~ItemSystem() = default;

    virtual void update(float dt) override;
};
