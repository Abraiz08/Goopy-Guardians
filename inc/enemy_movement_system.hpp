#pragma once
#include <entt/entt.hpp>
#include <vector>
#include "system.hpp"
#include "components.hpp"

// Forward declarations
class PathfindingSystem;
class SpawnSystem;
struct Position;
struct PathfindingAStar;

// System that makes enemies follow their calculated paths; not responsible for updating coordinates but rather motion
class EnemyMovementSystem : System
{
public:
    EnemyMovementSystem(entt::registry& r, GameGrid& g, PathfindingSystem& pfs, SpawnSystem& ss);

    // Update enemy movement based on pathfinding nodes (ref components.hpp)
    void update(float dt) override;

private:
    PathfindingSystem& pathfindingSystem;
    SpawnSystem&       spawnSystem;

    // default value jic
    float enemySpeed = 100.0f; // Units per second

    // Reassign a boss enemy to a new path that circles along the map boundary instead of wayfinding towards the hive.
    void setBossBoundaryPath(entt::entity enemy, const Position& position, PathfindingAStar& pathfinding);

    // BOIDS algorithm helper functions for swarm behavior
    glm::vec2 calculateCohesion(entt::entity entity, const Position& pos, const std::vector<entt::entity>& neighbors);
    glm::vec2 calculateAlignment(entt::entity entity, const Motion& motion, const std::vector<entt::entity>& neighbors);
    glm::vec2 calculateSeparation(entt::entity entity, const Position& pos, const std::vector<entt::entity>& neighbors);
    std::vector<entt::entity> findSwarmNeighbors(entt::entity entity, const Position& pos, float radius);

    // Obstacle avoidance using feelers/raycasts
    glm::vec2 calculateFeelerAvoidance(const Position& pos, const Motion& motion);

    // Predictive hit detection and sliding response
    struct WallHit
    {
        bool      hit;
        glm::vec2 hitPoint;
        glm::vec2 wallNormal;
        glm::vec2 wallTangent;
    };

    WallHit   detectWallCollision(const glm::vec2& currentPos, const glm::vec2& predictedPos);
    glm::vec2 projectVelocityOntoTangent(const glm::vec2& velocity, const glm::vec2& wallTangent);

    // Movement handlers
    void updateSwarmMovement(entt::entity entity, float deltaTime);
    void updateStandardMovement(entt::entity entity, float deltaTime);
};
