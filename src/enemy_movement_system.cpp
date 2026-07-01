#include "enemy_movement_system.hpp"
#include "components.hpp"
#include "pathfinding_system.hpp"
#include "spawn_system.hpp"
#include <iostream>
#include "macros.hpp"

// For your reference: http://www.kfish.org/boids/pseudocode.html
/* ------------------ BOIDS ALGORITHM FOR SWARM BEHAVIOR

BOIDS (Bird-oid Objects) is a flocking algorithm that simulates natural swarm behavior
thru three simple rules applied to each constituent (in the classic variant anyhow):

1. COHESION: Steer towards the average position of nearby swarm members (a calculated center of mass)
- Makes the swarm cluster together
- Each agent tries to move towards the center of mass of its neighbors

2. ALIGNMENT: Match velocity direction with nearby swarm members (a calculated average dir)
- Makes the swarm move in coordinated directions via aligning vel dir wt contituents

3. SEPARATION: Avoid crowding neighbors (maintain personal space)
- Prevents (or rather, deters) agents from overlapping
- Each agent steers away from neighbors that are too close

(EXTRA RULES - NOT classic AND NOT USED IN THE FINAL ITERATION)
(
4. OBSTACLE AVOIDANCE: Feeler-based wall detection and repulsion
- 4 rays cast at cardinal directions detect obstacles
- Repulsive forces prevent collision before it happens

5. PREDICTIVE HIT + SLIDE: Deterministic wall collision response
- Predicts next position based on velocity
- Detects wall intersections along movement path
- Projects velocity onto wall tangent for smooth sliding
- Prevents wall penetration entirely
)

IMPL NOTES:
 - Each rule (1 2 3) produces a steering force (velocity ADJUSTMENT)
 - These forces are weighted (weights are adjustable so as to have different behaviour) and combined to produce final
velocity
 - Detection radius determines which neighbors affect each agent (can be tuned for behaviour + frames)
 - Separation has a smaller radius than cohesion/alignment just because
 - Acceleration-based steering prevents jitter
 - Velocity smoothing creates fluid motion
 - Predictive collision ensures no wall overlap (not included in final)

 PARAMETERS (tunable for different behaviors):
  - PERCEPTION_RADIUS: How far agents can "see" neighbors
  - SEPARATION_RADIUS: Minimum distance to (endeavour to) maintain from neighbors
  - COHESION_WEIGHT: How strongly agents are pulled to group center
  - ALIGNMENT_WEIGHT: How strongly agents match neighbor velocities
  - SEPARATION_WEIGHT: How strongly agents avoid crowding
  --- Below were NOT included ---
  - FEELER_LENGTH: Lookahead distance for obstacle detection
  - AVOIDANCE_WEIGHT: Priority of obstacle avoidance
  --- Below WERE included
  - MAX_ACCELERATION: Maximum velocity change rate (anti-jitter)
  - VELOCITY_SMOOTHING: Lerp factor for smooth motion
 */

// BOIDS Parameters - Pre-tuned - TODO: experiment and adjust. - a tile was 16.0f?
// constexpr reduces runtime overhead by offloading work to compile time - so for runtime optimisation
namespace BoidsParams
{
constexpr float PERCEPTION_RADIUS = 40.0f + 20.f; // Range to detect neighbors for cohesion/alignment // from 80
constexpr float SEPARATION_RADIUS =
    16.0f + 8.0 + 8.0f; // Min distance to maintain from neighbors - keep a buffer so it acts a bit quicker
constexpr float COHESION_WEIGHT   = 0.3f; // Pull towards group center - be gentle
constexpr float ALIGNMENT_WEIGHT  = 0.3f; // Match neighbor velocities
constexpr float SEPARATION_WEIGHT = 0.8f; // Avoid crowding
constexpr float MAX_FORCE =
    50.0f; // Maximum steering force per frame i.e. the max possible adjustment to vel you can have a frame // from 150

// Acceleration-based steering (for jitter)
constexpr float MAX_ACCELERATION   = 300.0f; // Maximum acceleration per second
constexpr float VELOCITY_SMOOTHING = 0.85f;  // Velocity smoothing factor (0-1, higher = smoother but slower response)

// Feeler obstacle avoidance --- NOT included in the final
constexpr float FEELER_LENGTH = 24.0f; // Length of feeler rays (1.5 tiles)
constexpr float AVOIDANCE_WEIGHT =
    5000.0f; // Weight for obstacle avoidance (v high priority as don't want overlap and no collision checking)
constexpr int NUM_FEELERS = 4; // Number of feeler rays (at 90-degree intervals)

// Collision detection --- NOT included in the final
constexpr float ENTITY_RADIUS = 8.0f; // Entity collision radius in pixels (for tile overlap checks)
constexpr float WALL_OFFSET   = 4.0f; // Distance to ideally maintain from walls
} // namespace BoidsParams

EnemyMovementSystem::EnemyMovementSystem(entt::registry& r, GameGrid& g, PathfindingSystem& pfs, SpawnSystem& ss)
    : System(r, g)
    , pathfindingSystem(pfs)
    , spawnSystem(ss)
{
    // std::cout << "EnemyMovementSystem initialized" << std::endl;
    DEBUG_PRINTLN("EnemyMovementSystem initialized");
}

// Find all swarm neighbors within a given radius - OPTIMIZED with Tag_Swarm
std::vector<entt::entity> EnemyMovementSystem::findSwarmNeighbors(
    entt::entity entity, const Position& pos, float radius
)
{
    std::vector<entt::entity> neighbors;
    // OPTIMIZED: Use Tag_Swarm
    auto swarmView = registry.view<Tag<Tag_Swarm>, Position>();

    for (auto otherEntity: swarmView)
    {
        // Skip self
        if (otherEntity == entity)
            continue;

        auto& otherPos = swarmView.get<Position>(otherEntity);
        float distance = glm::distance(pos.pos, otherPos.pos);

        if (distance < radius)
        {
            neighbors.push_back(otherEntity);
        }
    }

    return neighbors;

    /* --- Previous implementation that checked EnemyStats.swarm flag
    std::vector<entt::entity> neighbors;
    auto swarmView = registry.view<Tag<Tag_Enemy>, EnemyStats, Position>();

    for (auto otherEntity : swarmView)
    {
        // Skip self
        if (otherEntity == entity)
            continue;

        auto& otherStats = swarmView.get<EnemyStats>(otherEntity);

        // Only consider other swarm enemies (not referring to tag but rather the flag)
        if (!otherStats.swarm)
            continue;

        auto& otherPos = swarmView.get<Position>(otherEntity);
        float distance = glm::distance(pos.pos, otherPos.pos);

        if (distance < radius)
        {
            neighbors.push_back(otherEntity);
        }
    }

    return neighbors;
    */
}

// COHESION: Steer towards average position of neighbors (center of mass)
glm::vec2 EnemyMovementSystem::calculateCohesion(
    entt::entity entity, const Position& pos, const std::vector<entt::entity>& neighbors
)
{
    if (neighbors.empty())
        return glm::vec2(0.0f); // no adjustment/steer

    glm::vec2 centerOfMass(0.0f); // Sigma poss/N

    // Calculate average position
    for (auto neighbor: neighbors)
    {
        auto& neighborPos = registry.get<Position>(neighbor);
        centerOfMass += neighborPos.pos;
    }

    centerOfMass /= static_cast<float>(neighbors.size());

    // Steer towards center of mass
    glm::vec2 desired = centerOfMass - pos.pos;

    if (glm::length(desired) > 0.0f) // not at the center already
    {
        desired = glm::normalize(desired) * BoidsParams::COHESION_WEIGHT;
    }

    return desired;
}

// ALIGNMENT: Match velocity (dir) with neighbors
glm::vec2 EnemyMovementSystem::calculateAlignment(
    entt::entity entity, const Motion& motion, const std::vector<entt::entity>& neighbors
)
{
    if (neighbors.empty())
        return glm::vec2(0.0f);

    glm::vec2 averageVelocity(0.0f); // Sigma vels/N (vel for dir not mag)

    // Calculate average velocity
    for (auto neighbor: neighbors)
    {
        if (registry.all_of<Motion>(neighbor))
        {
            auto& neighborMotion = registry.get<Motion>(neighbor);
            averageVelocity += neighborMotion.velocity;
        }
    }

    averageVelocity /= static_cast<float>(neighbors.size());

    // Steer towards average velocity
    glm::vec2 desired = averageVelocity - motion.velocity;

    if (glm::length(desired) > 0.0f) // not moving in the same dir already
    {
        desired = glm::normalize(desired) * BoidsParams::ALIGNMENT_WEIGHT;
    }

    return desired;
}

// SEPARATION: Avoid crowding neighbors (maintain personal space)
glm::vec2 EnemyMovementSystem::calculateSeparation(
    entt::entity entity, const Position& pos, const std::vector<entt::entity>& neighbors
)
{
    if (neighbors.empty())
        return glm::vec2(0.0f);

    glm::vec2 steer(0.0f);
    int       closeCount = 0;

    for (auto neighbor: neighbors)
    {
        auto& neighborPos = registry.get<Position>(neighbor);
        float distance    = glm::distance(pos.pos, neighborPos.pos);

        // Only consider neighbors within separation radius - overrides neighbours calculated by PERCEPTION_RADIUS
        if (distance > 0.0f && distance < BoidsParams::SEPARATION_RADIUS) // 0.0 is for div by 0
        {
            // Calculate vector pointing away from neighbor
            // Weight by inverse distance (closer = stronger repulsion)
            glm::vec2 diff = pos.pos - neighborPos.pos;
            diff           = glm::normalize(diff);
            diff /= distance; // Weight by distance - inverse
            steer += diff;
            closeCount++;
        }
    }

    if (closeCount > 0) // tbh just need 1 - is for div by 0 zero error
    {
        steer /= static_cast<float>(closeCount);

        if (glm::length(steer) > 0.0f)
        {
            steer = glm::normalize(steer) * BoidsParams::SEPARATION_WEIGHT;
        }
    }

    return steer;
}

// --- SUPERANNUATED Feelers---
/**
// TODO: see if this works cuz rn I break the moment there's an intersection anywhere along the feeler - shouldn't be a
problem
//       because have no such bottlenecks/aberrant terrains at present
// This DOES rely on the fact that don't have have to account for diagonal intersections.
// FEELER OBSTACLE AVOIDANCE: Cast rays to detect walls and avoid them before collision
// Uses 4 rays at 90-degree intervals (orientation-independent) to detect obstacles
// Returns a (strong - magnified in final calculation) repulsive force to steer away from detected obstacles
glm::vec2 EnemyMovementSystem::calculateFeelerAvoidance(const Position& pos, const Motion& motion)
{
    glm::vec2 avoidanceForce(0.0f);

    // Cast feelers in 4 cardinal directions (0, 90, 180, 270)
    // This ensures consistent detection regardless of agent orientation
    const float angleStep = 90.0f; // degrees

    for (int i = 0; i < BoidsParams::NUM_FEELERS; i++)
    {
        float angleDeg = i * angleStep;
        float angleRad = glm::radians(angleDeg);

        // Direction vector for this feeler
        glm::vec2 feelerDir(cos(angleRad), sin(angleRad));

        // Cast ray from current position along feeler direction
        glm::vec2 feelerEnd = pos.pos + feelerDir * BoidsParams::FEELER_LENGTH;

        // Sample multiple points along the ray to detect walls -- TODO: REDUCE to possibly 1
        const int numSamples = 2;
        bool hitObstacle = false;
        float hitDistance = BoidsParams::FEELER_LENGTH;
        glm::ivec2 hitCell;

        for (int step = 1; step <= numSamples; step++)
        {
            float t = static_cast<float>(step) / static_cast<float>(numSamples);
            glm::vec2 samplePoint = pos.pos + feelerDir * (BoidsParams::FEELER_LENGTH * t);

            // Convert to grid coordinates
            glm::ivec2 gridPos = gameGrid.worldToGrid(samplePoint);

            // Check if this cell is valid and walkable
            if (gameGrid.isIndexValid(gridPos))
            {
                TerrainType terrain = gameGrid.getCell(gridPos).terrain;

                // If hit non-walkable terrain, calculate avoidance
                if (terrain != WALKABLE)
                {
                    hitObstacle = true;
                    hitDistance = glm::distance(pos.pos, samplePoint);
                    hitCell = gridPos;
                    break;
                }
            }
            else
            {
                // Out of bounds - treat as obstacle
                hitObstacle = true;
                hitDistance = glm::distance(pos.pos, samplePoint);
                break;
            }
        }

        if (hitObstacle)
        {
            // Calculate repulsive force proportional to proximity
            // Closer obstacles produce stronger repulsion
            float strength = 1.0f - (hitDistance / BoidsParams::FEELER_LENGTH);
            strength = glm::clamp(strength, 0.0f, 1.0f);

            // Repel directly away from the obstacle (opposite of feeler direction)
            glm::vec2 repulsion = -feelerDir * strength * BoidsParams::AVOIDANCE_WEIGHT;
            avoidanceForce += repulsion;
        }
    }

    return avoidanceForce;
}
*/

// --- SUPERANNUATED Predicitive Hit ---
/**
// PREDICTIVE HIT DETECTION: Check if predicted position would cause collision with non-walkable tiles
// Accounts for entity radius and checks all tiles the entity would overlap at predicted position
// Returns hit information including point of contact and wall normal/tangent for sliding
EnemyMovementSystem::WallHit EnemyMovementSystem::detectWallCollision(
    const glm::vec2& currentPos, const glm::vec2& predictedPos
)
{
    WallHit result;
    result.hit = false;

    // Use entity collision radius from parameters (16 pixels = 1 tile)
    const float entityRadius = BoidsParams::ENTITY_RADIUS;

    // Calculate movement direction for normal calculation
    glm::vec2 movementDir = predictedPos - currentPos;
    float movementLength = glm::length(movementDir);
    glm::vec2 normalizedDir = (movementLength > 0.001f) ? glm::normalize(movementDir) : glm::vec2(0, -1);

    // DEBUG: Periodic logging
    static int debugCounter = 0;
    if (debugCounter++ % 120 == 0) // Print every ~2 seconds at 60fps
    {
        DEBUG_PRINTLN("Checking collision at predicted pos (" << predictedPos.x << "," << predictedPos.y << ")");
    }

    // Check if the predicted position would overlap with non-walkable tiles
    // Check center + 4 edge points based on entity radius
    glm::vec2 checkPoints[5] = {
        predictedPos,                                      // Center
        predictedPos + glm::vec2(entityRadius, 0.0f),    // Right edge
        predictedPos + glm::vec2(-entityRadius, 0.0f),   // Left edge
        predictedPos + glm::vec2(0.0f, entityRadius),    // Top edge
        predictedPos + glm::vec2(0.0f, -entityRadius)    // Bottom edge
    };

    // Check each point to see if it overlaps non-walkable terrain
    for (int p = 0; p < 2; p++)
    {
        glm::ivec2 gridPos = gameGrid.worldToGrid(checkPoints[p]);

        // Check if this grid cell is valid
        if (!gameGrid.isIndexValid(gridPos))
        {
            // Hit boundary - treat as wall
            DEBUG_PRINTLN("HIT BOUNDARY at point " << p << " gridPos(" << gridPos.x << "," << gridPos.y << ")");
            result.hit = true;
            result.hitPoint = checkPoints[p];

            // Calculate normal pointing inward from boundary
            glm::vec2 gridBounds = glm::vec2(
                gameGrid.getNumCols() * gameGrid.getCellWidth(),
                gameGrid.getNumRows() * gameGrid.getCellHeight()
            );

            // Determine which boundary was hit and set normal accordingly
            if (checkPoints[p].x < 0.0f) result.wallNormal = glm::vec2(1, 0);  // Left boundary
            else if (checkPoints[p].x > gridBounds.x) result.wallNormal = glm::vec2(-1, 0); // Right boundary
            else if (checkPoints[p].y < 0.0f) result.wallNormal = glm::vec2(0, 1);  // Top boundary
            else result.wallNormal = glm::vec2(0, -1); // Bottom boundary

            result.wallTangent = glm::vec2(-result.wallNormal.y, result.wallNormal.x);
            return result;
        }

        TerrainType terrain = gameGrid.getCell(gridPos).terrain;

        // DEBUG: Log terrain checks occasionally
        static int terrainDebugCounter = 0;
        if (terrainDebugCounter++ % 300 == 0 && p == 0) // Only log center point occasionally
        {
            DEBUG_PRINTLN("Predicted center: gridPos(" << gridPos.x << "," << gridPos.y
                         << ") terrain=" << static_cast<int>(terrain) << " (WALKABLE=" << static_cast<int>(WALKABLE) <<
")");
        }

        if (terrain != WALKABLE)
        {
            // Hit a non-walkable tile - calculate wall normal
            DEBUG_PRINTLN("HIT NON-WALKABLE TERRAIN at point " << p
                         << " gridPos(" << gridPos.x << "," << gridPos.y << ")");
            result.hit = true;
            result.hitPoint = checkPoints[p];

            // Calculate wall normal based on which edge point hit the wall
            // Determine which tile edge is closest to the collision point
            glm::vec2 tileCenter = gameGrid.getCellCenter(gridPos);
            glm::vec2 toHitPoint = checkPoints[p] - tileCenter;

            float cellWidth = static_cast<float>(gameGrid.getCellWidth());
            float cellHeight = static_cast<float>(gameGrid.getCellHeight());

            float halfWidth = cellWidth * 0.5f;
            float halfHeight = cellHeight * 0.5f;

            // Calculate distances to each edge of the tile
            float distToRight = halfWidth - toHitPoint.x;
            float distToLeft = halfWidth + toHitPoint.x;
            float distToTop = halfHeight + toHitPoint.y;
            float distToBottom = halfHeight - toHitPoint.y;

            // Find the closest edge
            float minDist = std::min({distToRight, distToLeft, distToTop, distToBottom});

            // Set normal based on closest edge (normal points away from solid tile)
            if (minDist == distToRight && distToRight >= 0.0f)
                result.wallNormal = glm::vec2(1, 0);  // Right edge
            else if (minDist == distToLeft && distToLeft >= 0.0f)
                result.wallNormal = glm::vec2(-1, 0); // Left edge
            else if (minDist == distToTop && distToTop >= 0.0f)
                result.wallNormal = glm::vec2(0, 1);  // Top edge
            else if (minDist == distToBottom && distToBottom >= 0.0f)
                result.wallNormal = glm::vec2(0, -1); // Bottom edge
            else
            {
                // Fallback: Normal points opposite to movement
                result.wallNormal = -normalizedDir;
            }

            // Wall tangent is perpendicular to normal (rotated 90 degrees)
            result.wallTangent = glm::vec2(-result.wallNormal.y, result.wallNormal.x);

            DEBUG_PRINTLN("Wall normal: (" << result.wallNormal.x << "," << result.wallNormal.y << ")");

            return result;
        }
    }

    return result; // No collision detected
}

// Project velocity onto wall tangent for sliding response
glm::vec2 EnemyMovementSystem::projectVelocityOntoTangent(
    const glm::vec2& velocity, const glm::vec2& wallTangent
)
{
    // Project velocity onto the tangent vector (allows sliding along wall)
    float dotProduct = glm::dot(velocity, wallTangent);
    return wallTangent * dotProduct;
}
*/

// Update movement for swarm enemies using BOIDS algorithm
// To mitigate against jitter, uses lerp, velocity smoothing, and acceleration.
// Presently, using acceleration-based steering for smooth movement.
void EnemyMovementSystem::updateSwarmMovement(entt::entity entity, float deltaTime)
{
    auto& pathfinding = registry.get<PathfindingAStar>(entity);
    auto& position    = registry.get<Position>(entity);
    auto& motion      = registry.get<Motion>(entity);
    auto& stats       = registry.get<EnemyStats>(entity);

    // Skip if no valid path -- Right now KILL (sol for placing towers on enemies)
    if (!pathfinding.pathValid || pathfinding.waypoints.empty())
    {
        registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });

        // Kill enemy through health system
        Health* health = registry.try_get<Health>(entity);
        if (health)
        {
            registry.patch<Health>(entity, [](Health& h) { h.current = 0; });
            registry.emplace_or_replace<Tag<Tag_HealthModified>>(entity);
        }
        return;
    }

    // Check if reached end of path
    if (pathfinding.currentWaypointIndex >= pathfinding.waypoints.size())
    {
        registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
        registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.hasTarget = false; });
        registry.patch<EnemyStats>(entity, [](EnemyStats& s) { s.isAttacking = true; });
        return;
    }

    // Get current waypoint (goal direction)
    glm::vec2 targetWaypoint     = pathfinding.waypoints[pathfinding.currentWaypointIndex];
    glm::vec2 toWaypoint         = targetWaypoint - position.pos;
    float     distanceToWaypoint = glm::length(toWaypoint);

    // Check if reached current waypoint
    // float waypointThreshold = 24.0f;  // TODO: Experiment
    float waypointThreshold = 16.0f; // from 8.0f
    if (distanceToWaypoint < waypointThreshold)
    {
        int nextWaypointIndex = pathfinding.currentWaypointIndex + 1;
        registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.currentWaypointIndex++; });

        if (nextWaypointIndex >= pathfinding.waypoints.size()) // TODO: CONFIRM
        {
            registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
            registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.hasTarget = false; });
            registry.patch<EnemyStats>(
                entity, [](EnemyStats& s) { s.isAttacking = true; }
            ); // reached TODO: verify swarm behavior when attacking and is needed
        }
        return;
    }

    // Check if arrived at final target
    float distanceToFinalTarget = glm::length(position.pos - pathfinding.targetPosition);
    // float targetArrivalThreshold = 20.0f; // TODO: Experiment
    float targetArrivalThreshold = 10.0f;

    if (distanceToFinalTarget < targetArrivalThreshold)
    {
        registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
        registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.hasTarget = false; });
        registry.patch<EnemyStats>(entity, [](EnemyStats& s) { s.isAttacking = true; });
        return;
    }

    // --- BOIDS BEHAVIOR ---

    // Base direction: towards waypoint
    glm::vec2 desiredDirection = glm::normalize(toWaypoint);

    // Find swarm neighbors
    std::vector<entt::entity> neighbors = findSwarmNeighbors(entity, position, BoidsParams::PERCEPTION_RADIUS);

    // Calculate BOIDS forces
    glm::vec2 cohesion   = calculateCohesion(entity, position, neighbors);
    glm::vec2 alignment  = calculateAlignment(entity, motion, neighbors);
    glm::vec2 separation = calculateSeparation(entity, position, neighbors);

    // Calculate obstacle avoidance using feelers - SUPERANNUATED
    // glm::vec2 avoidance = calculateFeelerAvoidance(position, motion);

    // Combine all forces/steers
    // Base pathfinding force gets higher weight (5.0f) to ensure enemies reach target
    // glm::vec2 totalForce = desiredDirection * 5.0f + cohesion + alignment + separation;// + avoidance; // from 2
    // if no neighbours, move naturally
    glm::vec2 totalForce;
    if (neighbors.empty())
    {
        totalForce = desiredDirection;
    }
    else
    {
        totalForce = desiredDirection * 5.0f + cohesion + alignment + separation;
    }
    // Clamp total force
    if (glm::length(totalForce) > BoidsParams::MAX_FORCE)
    {
        totalForce = glm::normalize(totalForce) * BoidsParams::MAX_FORCE;
    }

    // --- ACCELERATION-BASED STEERING (reduces jitter) ---
    // Instead of directly setting velocity, use acceleration to smoothly change velocity

    // Calculate desired velocity from steering force
    glm::vec2 desiredVelocity =
        glm::length(totalForce) > 0.0f ? glm::normalize(totalForce) * stats.speed : glm::vec2(0.0f);

    // Calculate steering acceleration (difference between desired and current velocity)
    glm::vec2 steeringAcceleration = desiredVelocity - motion.velocity;

    // Clamp accleration
    if (glm::length(steeringAcceleration) > BoidsParams::MAX_ACCELERATION * deltaTime)
    {
        steeringAcceleration = glm::normalize(steeringAcceleration) * BoidsParams::MAX_ACCELERATION * deltaTime;
    }

    // Apply acceleration
    glm::vec2 newVelocity = motion.velocity + steeringAcceleration;

    // Apply velocity smoothing for smoother movement
    // Lerp between old and new velocity
    glm::vec2 smoothedVelocity = glm::mix(motion.velocity, newVelocity, 1.0f - BoidsParams::VELOCITY_SMOOTHING);

    /**
    // --- PREDICTIVE HIT + SLIDE (cheap & deterministic wall collision response) ---
    // Predict tentative next position based on smoothed velocity
    glm::vec2 predictedPos = position.pos + smoothedVelocity * deltaTime;

    // Check if the predicted movement would hit a wall
    WallHit wallHit = detectWallCollision(position.pos, predictedPos);

    glm::vec2 finalVelocity = smoothedVelocity;

    if (wallHit.hit)
    {
        // DEBUG: Verify collision detection is working
        DEBUG_PRINTLN("Wall collision detected! Distance to hit: " << glm::length(wallHit.hitPoint - position.pos)
                     << " Normal: (" << wallHit.wallNormal.x << "," << wallHit.wallNormal.y << ")");

        // Hit a wall - calculate sliding response
        // IMPORTANT: Don't set position directly. Physics system will integrate velocity.
        // Instead, calculate a velocity that produces the correct position after integration.

        // Calculate how far can move before hitting the wall
        glm::vec2 toHit = wallHit.hitPoint - position.pos;
        float distanceToHit = glm::length(toHit);

        // Calculate safe position (slightly before the wall)
        const float wallOffset = BoidsParams::WALL_OFFSET; // Stay this far from wall
        float safeDistance = std::max(0.0f, distanceToHit - wallOffset);
        glm::vec2 safePosition = position.pos + (glm::length(toHit) > 0.001f ? glm::normalize(toHit) * safeDistance :
    glm::vec2(0.0f));

        // Calculate velocity component along wall normal (into wall) - this must be zeroed
        glm::vec2 normalComponent = wallHit.wallNormal * glm::dot(smoothedVelocity, wallHit.wallNormal);

        // If moving directly into wall, remove that component
        if (glm::dot(smoothedVelocity, wallHit.wallNormal) < 0.0f)
        {
            // Remove velocity component pushing into wall
            finalVelocity = smoothedVelocity - normalComponent;

            // Preserve speed by projecting onto tangent (so that speed isn't reduced)
            float originalSpeed = glm::length(smoothedVelocity);
            glm::vec2 tangentVelocity = projectVelocityOntoTangent(smoothedVelocity, wallHit.wallTangent);

            if (glm::length(tangentVelocity) > 0.001f && originalSpeed > 0.001f)
            {
                // Slide along wall with speed
                float slideSpeedFactor = 1.0f; // Retain 100% of speed when sliding
                finalVelocity = glm::normalize(tangentVelocity) * (originalSpeed * slideSpeedFactor); // TODO: IMPORTANT
    ensure that no boid ever ends up with 0 velocity
            }
        }

        // // If very close to the wall, calculate velocity to move to safe position
        // if (distanceToHit < wallOffset * 2.0f)
        // {
        //     // Calculate velocity that will move us to safe position in one frame
        //     glm::vec2 correctionVelocity = (safePosition - position.pos) / deltaTime;

        //     // Blend correction with sliding velocity
        //     float blendFactor = 1.0f - (distanceToHit / (wallOffset * 2.0f));
        //     finalVelocity = glm::mix(finalVelocity, correctionVelocity, blendFactor * 0.5f);
        // }
    }
        */

    // Update velocity with final result (either smoothed or wall-adjusted)
    // Physics system will integrate this to update position
    registry.patch<Motion>(
        entity,
        [smoothedVelocity](Motion& m)
        {
            m.velocity = smoothedVelocity;
        } // finalVelocity after uncommenting
    );

    // Update last position
    registry.patch<PathfindingAStar>(entity, [&position](PathfindingAStar& p) { p.lastPosition = position.pos; });
}

// Update movement for standard (non-swarm) enemies
// Handles both regular (non-swarm) enemies and boss enemy with different combat range thresholds
void EnemyMovementSystem::updateStandardMovement(entt::entity entity, float deltaTime)
{
    auto& pathfinding = registry.get<PathfindingAStar>(entity);
    auto& position    = registry.get<Position>(entity);
    auto& motion      = registry.get<Motion>(entity);
    auto& stats       = registry.get<EnemyStats>(entity);

    // Check if this is a boss enemy for special handling
    bool isBoss = registry.all_of<Tag<Tag_Enemy_Boss>>(entity);

    // Skip if no valid path
    if (!pathfinding.pathValid || pathfinding.waypoints.empty())
    {
        registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
        std::cout << "Enemy has no valid path; killing enemy via health system as resolution." << std::endl;

        // kill enemy through health system so mineral spawns
        Health* health = registry.try_get<Health>(entity);
        if (health)
        {
            registry.patch<Health>(entity, [](Health& h) { h.current = 0; });
            registry.emplace_or_replace<Tag<Tag_HealthModified>>(entity);
        }
        return;
    }

    // Check if reached end of "path" - transition to attacking
    if (pathfinding.currentWaypointIndex >= pathfinding.waypoints.size())
    {
        registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
        registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.hasTarget = false; });
        // Boss and regular enemies both transition to attacking when path ends
        registry.patch<EnemyStats>(entity, [](EnemyStats& s) { s.isAttacking = true; });
        return;
    }

    // Get current waypoint
    glm::vec2 targetWaypoint = pathfinding.waypoints[pathfinding.currentWaypointIndex];

    // Calculate direction (vector) to waypoint
    glm::vec2 direction = targetWaypoint - position.pos;
    float     distance  = glm::length(direction);

    // Define waypoint threshold - distance to consider waypoint "reached"
    // This is different from target arrival threshold
    float waypointThreshold = 8.0f;

    // CHECK IF WAYPOINT REACHED FIRST (before target arrival check)
    // This prevents false "stuck" reports when enemy has arrived at destination
    if (distance < waypointThreshold)
    {
        // Move to next waypoint
        int nextWaypointIndex = pathfinding.currentWaypointIndex + 1;
        registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.currentWaypointIndex++; });

        // Check if that was the last waypoint
        if (nextWaypointIndex >= pathfinding.waypoints.size())
        {
            // Reached end of path - stop and start attacking
            registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
            registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.hasTarget = false; });
            registry.patch<EnemyStats>(entity, [](EnemyStats& s) { s.isAttacking = true; });
        }
        return;
    }

    // ----------- TARGET ARRIVAL DETECTION ----------
    // CRITICAL: Check if enemy has reached target position to transition to attacking state

    // Calculate distance to final target (hive/tower)
    float distanceToFinalTarget = glm::length(position.pos - pathfinding.targetPosition);

    // Boss has larger arrival threshold (154.0f) to maintain ranged combat distance
    // Regular enemies use smaller threshold (10.0f) for melee range
    // This allows boss to stop further away and use projectile attacks
    float targetArrivalThreshold = isBoss ? 154.0f : 10.0f;

    // If within arrival threshold, mark as attacking
    // Boss will stop at 154 pixels and begin projectile attacks (handled by BossSystem)
    // Regular enemies stop at 10 pixels and begin melee attacks (handled by EnemyManager)
    if (distanceToFinalTarget < targetArrivalThreshold)
    {
        // Reached target - stop movement and transition to attacking state
        registry.patch<Motion>(entity, [](Motion& m) { m.velocity = glm::vec2(0.0f, 0.0f); });
        registry.patch<PathfindingAStar>(entity, [](PathfindingAStar& p) { p.hasTarget = false; });
        registry.patch<EnemyStats>(entity, [](EnemyStats& s) { s.isAttacking = true; });
        return;
    }

    // Update last position for next frame (used for stuck detection if needed)
    registry.patch<PathfindingAStar>(entity, [&position](PathfindingAStar& p) { p.lastPosition = position.pos; });

    // ----------------------------------------------------------------
    // MOVEMENT: Set velocity toward current waypoint
    // Boss and regular enemies use the same movement logic, only arrival distance differs
    glm::vec2 normalizedDirection = glm::normalize(direction);

    // Use the speed from EnemyStats component (set per enemy type in spawn system)
    registry.patch<Motion>(
        entity, [normalizedDirection, speed = stats.speed](Motion& m) { m.velocity = normalizedDirection * speed; }
    );
}

// ---------------------------

void EnemyMovementSystem::update(float deltaTime)
{
    // Get all enemies with position, pathfinding, motion, and enemy stats
    auto view = registry.view<Tag<Tag_Enemy>, PathfindingAStar, Position, Motion, EnemyStats>();

    for (auto entity: view)
    {
        auto& stats = view.get<EnemyStats>(entity);

        // Dispatch to appropriate movement handler based on swarm flag
        if (stats.swarm)
        {
            // Use BOIDS algorithm for swarm enemies
            updateSwarmMovement(entity, deltaTime);
        }
        else
        {
            // Use standard pathfinding for non-swarm enemies
            updateStandardMovement(entity, deltaTime);
        }
    }
}

// -- Small Note for observer pattern: use registry.patch()<Component>(entity, [](Component& c)) {... .// UPDATE c}; as
// opposed to c.elem = val, to trigger observer pattern (send signal)

/**
 -- Debugging
        std::cout << "Enemy pos: (" << position.x << ", " << position.y << ") "
                  << "waypoint no: (" << pathfinding.currentWaypointIndex << ", " << ") "
                  << "waypoints: " << pathfinding.waypoints.size()
                  << " pathValid: " << pathfinding.pathValid << std::endl;

*/
