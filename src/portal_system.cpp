#include "portal_system.hpp"
#include "components.hpp"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <audio_system.hpp>

void PortalSystem::update(float dt)
{
    updatePortalCooldowns(dt);
    checkPlayerPortalCollision(dt);
}

void PortalSystem::updatePortalCooldowns(float dt)
{
    auto portalView = registry.view<Portal>();
    for (auto entity: portalView)
    {
        registry.patch<Portal>(
            entity,
            [dt](Portal& p)
            {
                if (p.cooldown > 0.f)
                    p.cooldown -= dt;
            }
        );
    }
}

void PortalSystem::checkPlayerPortalCollision(float dt)
{
    auto playerView = registry.view<Player, Position>();
    auto portalView = registry.view<Portal, Position>();

    for (auto playerEntity: playerView)
    {
        Position& playerPos = registry.get<Position>(playerEntity);
        Player&   player    = registry.get<Player>(playerEntity);

        for (auto portalEntity: portalView)
        {
            Portal&         portal    = registry.get<Portal>(portalEntity);
            Position const& portalPos = registry.get<Position>(portalEntity);

            // offset collision check to bottom of portal sprite
            float portalCollisionY = portalPos.pos.y + PORTAL_HITBOX_OFFSET_Y;
            float dx               = playerPos.pos.x - portalPos.pos.x;
            float dy               = playerPos.pos.y - portalCollisionY;
            float distance         = std::sqrt(dx * dx + dy * dy);

            bool isInsideNow = distance < PORTAL_RADIUS;
            bool wasInside   = portal.playerInside;

            registry.patch<Portal>(portalEntity, [isInsideNow](Portal& p) { p.playerInside = isInsideNow; });

            if (!isInsideNow)
                continue;

            if (wasInside)
                continue;

            if (portal.cooldown > 0.f)
                continue;

            if (portal.linkedPortal == entt::null || !registry.valid(portal.linkedPortal))
                continue;

            Position const& destPortalPos = registry.get<Position>(portal.linkedPortal);

            registry.patch<Position>(playerEntity, [&destPortalPos](Position& pos) { pos.pos = destPortalPos.pos; });

            registry.patch<Portal>(
                portal.linkedPortal,
                [this](Portal& p)
                {
                    p.playerInside = true;
                    p.cooldown     = TELEPORT_COOLDOWN;
                }
            );

            Audio::playSoundAt("portal_teleport", destPortalPos.pos, 1.0f);

            break;
        }
    }
}
