#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

#include "system.hpp"

class PlayerInteractionSystem : System
{
public:
    PlayerInteractionSystem(entt::registry& r, GameGrid& g)
        : System(r, g) {};
    void update(float deltaTime) override;

private:
    // check if entity is within interaction bounding box
    bool isInInteractionBox(
        const glm::vec2& playerPos,
        const glm::vec2& facingDir,
        float            interactionRange,
        float            interactionWidth,
        const glm::vec2& entityPos
    ) const;
};
