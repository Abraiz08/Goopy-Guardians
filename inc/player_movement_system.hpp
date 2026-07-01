#pragma once
#include <entt/entt.hpp>

#include "system.hpp"

class PlayerMovementSystem : public System
{
public:
    PlayerMovementSystem(entt::registry& r, GameGrid& g)
        : System(r, g)
    {
    }

    void update(float dt) override;
};
