#pragma once
#include "game_grid.hpp"
#include "system.hpp"
#include <entt/entt.hpp>

class PortalSystem : System
{
public:
    PortalSystem(entt::registry& r, GameGrid& gg)
        : System(r, gg)
    {
    }

    ~PortalSystem() = default;

    virtual void update(float dt) override;

private:
    static constexpr float TELEPORT_COOLDOWN      = 0.5f;
    static constexpr float PORTAL_RADIUS          = 12.0f;
    static constexpr float PORTAL_HITBOX_OFFSET_Y = 10.0f;

    void checkPlayerPortalCollision(float dt);
    void updatePortalCooldowns(float dt);
};
