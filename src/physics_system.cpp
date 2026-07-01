#include "physics_system.hpp"
#include "components.hpp"
#include "game.hpp"
#include "game.hpp"
#include <cmath>
#include <algorithm>

void PhysicsSystem::update(float deltaTime)
{
    // Update all physics-related behaviors
    applyDecelerationToPlayer(deltaTime);
    resolvePlayerMapCollisions(deltaTime); // Collision resolution BEFORE movement
    resolveEnemyMapCollisions(deltaTime);  // Enemy collision resolution
    updateMovement(deltaTime);
    // Add more update calls here as you add features:
    // updateProjectiles(deltaTime);
}

void PhysicsSystem::applyDecelerationToPlayer(float deltaTime)
{
    // Apply deceleration to player entities
    auto view = registry.view<Motion, Player>();

    for (auto entity: view)
    {
        auto& motion = view.get<Motion>(entity);

        // we probably want to get rid of these magic numbers?
        float deceleration = 2000.0f;

        // Apply deceleration to velocity
        if (motion.velocity.x != 0.0f || motion.velocity.y != 0.0f)
        {
            float speed = length(motion.velocity); // magnitude of velocity

            if (speed > 0.0f)
            {
                float decelerationAmount = deceleration * deltaTime;

                // decelerate per "step" until we reach 0 (not moving)
                float newSpeed = std::max(0.0f, speed - decelerationAmount);

                // apply new speed in same direction
                if (speed > 0.0f)
                {
                    motion.velocity = normalize(motion.velocity) * newSpeed;
                }
            }
        }
    }
}

void PhysicsSystem::updateMovement(float deltaTime)
{
    // Get all entities with both Position and Motion components
    auto view = registry.view<Position, Motion>();

    for (auto entity: view)
    {
        // check if enemy frozen
        if (Frozen* frozen = registry.try_get<Frozen>(entity); frozen != nullptr)
        {
            frozen->duration -= deltaTime;
            if (frozen->duration < 0.f)
            {
                // restore original tint before removing frozen component
                if (registry.all_of<SpriteRenderer>(entity))
                {
                    glm::vec4 originalTint = frozen->originalTint;
                    registry.patch<SpriteRenderer>(
                        entity, [originalTint](SpriteRenderer& sprite) { sprite.tint = originalTint; }
                    );
                }
                registry.remove<Frozen>(entity);
            }
            continue;
        }

        auto& position = view.get<Position>(entity);
        auto& motion   = view.get<Motion>(entity);

        // Update position based on velocity
        position.x += motion.velocity.x * deltaTime;
        position.y += motion.velocity.y * deltaTime;
    }
}

void PhysicsSystem::resolvePlayerMapCollisions(float deltaTime)
{
    auto view = registry.view<Position, Motion, Player>();

    for (auto entity: view)
    {
        auto& position = view.get<Position>(entity);
        auto& motion   = view.get<Motion>(entity);
        auto& player   = view.get<Player>(entity);

        // if already stuck in a wall, push out in the direction opposite to velocity
        if (checkCircleCollision(position.x, position.y, player.CircleCollisionRadius))
        {
            // try to push player out by moving in small steps opposite to their velocity
            float     pushStep = 0.5f;
            glm::vec2 pushDir  = glm::length(motion.velocity) > 0.0f
                                     ? -glm::normalize(motion.velocity)
                                     : glm::vec2(0.0f, 1.0f); // default push up if no velocity

            // try up to 20 steps to push out
            for (int i = 0; i < 20; ++i)
            {
                position.x += pushDir.x * pushStep;
                position.y += pushDir.y * pushStep;

                if (!checkCircleCollision(position.x, position.y, player.CircleCollisionRadius))
                    break; // successfully pushed out
            }

            motion.velocity = glm::vec2(0.0f, 0.0f); // stop movement after being pushed
            continue;
        }

        float nextX = position.x + motion.velocity.x * deltaTime;
        float nextY = position.y + motion.velocity.y * deltaTime;

        // separate axis collision resolution for smooth wall sliding
        bool xCollision = checkCircleCollision(nextX, position.y, player.CircleCollisionRadius);
        if (xCollision)
        {
            motion.velocity.x = 0.0f;
        }

        // use updated X if we didn't collide in X-axis
        float finalX     = xCollision ? position.x : nextX;
        bool  yCollision = checkCircleCollision(finalX, nextY, player.CircleCollisionRadius);
        if (yCollision)
        {
            motion.velocity.y = 0.0f;
        }
    }
}

bool PhysicsSystem::checkCircleCollision(float x, float y, float radius) const
{
    // convert player position to grid coordinates
    glm::vec2 centerGridPos = gameGrid.worldToGrid(glm::vec2(x, y));

    // calculate how many grid cells the radius spans
    // using width as cell size incase height gets shortened in the future
    int radiusInCells = static_cast<int>(std::ceil(radius / gameGrid.getCellWidth()));

    // only check grid cells within radius distance from player
    int minGridX = static_cast<int>(std::floor(centerGridPos.x)) - radiusInCells;
    int maxGridX = static_cast<int>(std::floor(centerGridPos.x)) + radiusInCells;
    int minGridY = static_cast<int>(std::floor(centerGridPos.y)) - radiusInCells;
    int maxGridY = static_cast<int>(std::floor(centerGridPos.y)) + radiusInCells;

    // clamp to grid bounds
    minGridX = std::max(0, minGridX);
    maxGridX = std::min(gameGrid.getNumRows() - 1, maxGridX);
    minGridY = std::max(0, minGridY);
    maxGridY = std::min(gameGrid.getNumCols() - 1, maxGridY);

    // check only nearby grid cells
    for (int gridY = minGridY; gridY <= maxGridY; ++gridY)
    {
        for (int gridX = minGridX; gridX <= maxGridX; ++gridX)
        {
            // skip walkable cells
            if (gameGrid.getCell(glm::vec2(gridX, gridY)).terrain == WALKABLE)
                continue;

            // for non-walkable cells, check if circle actually overlaps this grid cell
            // get grid cell center in world space

            glm::vec2 cellCenter = gameGrid.getCellCenter(glm::ivec2(gridX, gridY));

            // find closest point on grid cell to circle center
            float halfCellWidth  = gameGrid.getCellWidth() * 0.5f;
            float halfCellHeight = gameGrid.getCellHeight() * 0.5f;
            float closestX       = std::max(cellCenter.x - halfCellWidth, std::min(x, cellCenter.x + halfCellWidth));
            float closestY       = std::max(cellCenter.y - halfCellHeight, std::min(y, cellCenter.y + halfCellHeight));

            // check distance from circle center to closest point
            float dx              = x - closestX;
            float dy              = y - closestY;
            float distanceSquared = dx * dx + dy * dy;

            // if distance < radius, circle overlaps this cell
            if (distanceSquared < radius * radius)
                return true;
        }
    }

    return false; // no collision
}

// Uses Tag_Swarm for optimized queries + uses tangential sliding for collision resolution
void PhysicsSystem::resolveEnemyMapCollisions(float deltaTime)
{
    // Handle collision for enemies with swarm behavior (optimized via Tag_Swarm)
    auto view = registry.view<Tag<Tag_Swarm>, Position, Motion, EnemyStats>();

    for (auto entity: view)
    {
        auto& position = view.get<Position>(entity);
        auto& motion   = view.get<Motion>(entity);
        auto& stats    = view.get<EnemyStats>(entity);

        // Use a small radius for collision detection (half a tile)
        const float collisionRadius = 8.0f;

        // Check 5 points: center and 4 edges
        glm::vec2 checkPoints[5] = {
            position.pos,
            position.pos + glm::vec2(collisionRadius, 0.0f),
            position.pos + glm::vec2(-collisionRadius, 0.0f),
            position.pos + glm::vec2(0.0f, collisionRadius),
            position.pos + glm::vec2(0.0f, -collisionRadius)
        };

        // Find if any point is in a non-walkable tile
        for (int i = 0; i < 5; i++)
        {
            glm::ivec2 gridPos = gameGrid.worldToGrid(checkPoints[i]);

            // Skip if out of bounds or walkable
            if (!gameGrid.isIndexValid(gridPos))
                continue;

            TerrainType terrain = gameGrid.getCell(gridPos).terrain;

            if (terrain != WALKABLE)
            {
                // Collision detected - Calculate wall normal
                glm::vec2 tileCenter = gameGrid.getCellCenter(gridPos);
                glm::vec2 toEntity   = position.pos - tileCenter;

                // Determine which edge of the tile is closest
                float cellWidth  = static_cast<float>(gameGrid.getCellWidth());
                float cellHeight = static_cast<float>(gameGrid.getCellHeight());
                float halfWidth  = cellWidth * 0.5f;
                float halfHeight = cellHeight * 0.5f;

                // Calculate distances to each edge
                float distToRight  = halfWidth - toEntity.x;
                float distToLeft   = halfWidth + toEntity.x;
                float distToTop    = halfHeight + toEntity.y;
                float distToBottom = halfHeight - toEntity.y;

                // Find closest edge
                float minDist = std::min({distToRight, distToLeft, distToTop, distToBottom});

                // Determine wall normal (points away from wall into walkable space)
                glm::vec2 wallNormal;
                if (minDist == distToRight && distToRight >= 0.0f)
                    wallNormal = glm::vec2(1, 0); // Right edge
                else if (minDist == distToLeft && distToLeft >= 0.0f)
                    wallNormal = glm::vec2(-1, 0); // Left edge
                else if (minDist == distToTop && distToTop >= 0.0f)
                    wallNormal = glm::vec2(0, 1); // Top edge
                else if (minDist == distToBottom && distToBottom >= 0.0f)
                    wallNormal = glm::vec2(0, -1); // Bottom edge
                else
                {
                    // Fallback: normal points from tile center to entity
                    wallNormal = glm::length(toEntity) > 0.001f ? glm::normalize(toEntity) : glm::vec2(0, 1);
                }

                // Calculate wall tangent (perpendicular to normal)
                glm::vec2 wallTangent = glm::vec2(-wallNormal.y, wallNormal.x);

                // Get current velocity direction and speed
                float currentSpeed = glm::length(motion.velocity);

                // If moving into the wall, redirect velocity along tangent (tangential sliding)
                if (currentSpeed > 0.001f && glm::dot(motion.velocity, wallNormal) < 0.0f)
                {
                    // Project velocity onto wall tangent
                    float     tangentComponent = glm::dot(motion.velocity, wallTangent);
                    glm::vec2 tangentVelocity  = wallTangent * tangentComponent;

                    // Maintain original speed from stats while moving along wall
                    float targetSpeed = stats.speed;

                    if (glm::length(tangentVelocity) > 0.001f)
                    {
                        // Slide along wall at original speed
                        motion.velocity = glm::normalize(tangentVelocity) * targetSpeed;
                    }
                    else
                    {
                        // If no tangent component, push away from wall slightly
                        motion.velocity = wallNormal * targetSpeed * 0.5f;
                    }
                }

                // Only handle first collision found
                break;
            }
        }
    }
}
