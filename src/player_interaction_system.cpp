#include "player_interaction_system.hpp"
#include "components.hpp"
#include "entt/entity/entity.hpp"
#include <glm/glm.hpp>
#include <limits>
#ifndef NOMINMAX
    #define NOMINMAX
#endif

void PlayerInteractionSystem::update(float dt)
{
    // get player entity
    auto playerView = registry.view<Player, Position, Motion>();

    for (auto playerEntity: playerView)
    {
        auto& player       = playerView.get<Player>(playerEntity);
        auto& playerPos    = playerView.get<Position>(playerEntity);
        auto& playerMotion = playerView.get<Motion>(playerEntity);

        // find all interactable entities
        auto interactableView = registry.view<Interactable, Position>();

        entt::entity closestEntity   = entt::null;
        float        closestDistance = std::numeric_limits<float>::max();

        for (auto entity: interactableView)
        {
            if (player.heldItem != entt::null && player.heldItem == entity)
                continue;

            auto& entityPos = interactableView.get<Position>(entity);

            // convert facing direction enum to vec2 for collision check
            glm::vec2 facingVec = directionToVec2(player.facingDir);

            // use entity dimension to multiply interaction range
            float multiplier = 1.0f;
            if (registry.any_of<Dimensions>(entity))
            {
                auto& dim = registry.get<Dimensions>(entity);
                multiplier *= dim.size.x;
            }

            // check if entity is within interaction box
            if (isInInteractionBox(
                    playerPos.pos,
                    facingVec,
                    player.interactionRange * multiplier,
                    player.interactionWidth,
                    entityPos.pos
                ))
            {
                // calculate distance to player
                float distance = glm::distance(playerPos.pos, entityPos.pos);

                // track closest entity
                if (distance < closestDistance)
                {
                    closestDistance = distance;
                    closestEntity   = entity;
                }
            }
        }

        // update player's lookingAt field
        player.lookingAt = closestEntity;
    }
}

bool PlayerInteractionSystem::isInInteractionBox(
    const glm::vec2& playerPos,
    const glm::vec2& facingDir,
    float            interactionRange,
    float            interactionWidth,
    const glm::vec2& entityPos
) const
{
    // Note: dist formula is sqrt(dot * dot) [automatically positive]

    // calculate vector from player to entity
    glm::vec2 toEntity = entityPos - playerPos;

    // project entity position onto facing direction (forward distance)
    float forwardDist = std::sqrt(glm::dot(toEntity, facingDir) * glm::dot(toEntity, facingDir));

    // entity must be in front of player
    if (forwardDist < 0.0f || forwardDist > interactionRange)
        return false;

    // calculate perpendicular distance (lateral distance)
    glm::vec2 perpDir(-facingDir.y, facingDir.x); // perpendicular to facing direction
    float     lateralDist = std::sqrt((glm::dot(toEntity, perpDir) * glm::dot(toEntity, perpDir)));

    // check if within width bounds
    if (lateralDist > interactionWidth * 0.5f)
        return false;

    return true;
}
