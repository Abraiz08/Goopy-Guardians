#pragma once
#include <entt/entt.hpp>
#include <vector>
#include "coordinate_system.hpp"
#include "game_grid.hpp"

// Types of enemies that can be spawned - correspond to appropriate tags inside components
enum class EnemyType
{
    TANK,     // Slow but high health and damage
    BLITZ,    // Fast but low health and damage
    NORMAL,   // Normal speed, health, and damage
    SWARMER,  // Small fast enemies with BOIDS flocking behavior
    VOLITANT, // Flying enemy that ignores terrain and beelines to target
    BOSS,     // Boss enemy with special decision tree and projectile shooting
    // Add more enemy types as needed
    COUNT, // Keep this last to get the number of enemy types
};

// Helper function to convert EnemyType to string
inline const char* enemyTypeToString(EnemyType type)
{
    switch (type)
    {
        case EnemyType::TANK:
            return "TANK";
        case EnemyType::BLITZ:
            return "BLITZ";
        case EnemyType::NORMAL:
            return "NORMAL";
        case EnemyType::BOSS:
            return "BOSS";
        case EnemyType::SWARMER:
            return "SWARMER";
        case EnemyType::VOLITANT:
            return "VOLITANT";
        default:
            return "UNKNOWN";
    }
}

// This is to allow you to change the manner wherein you spawn enemies
enum class SpawnType
{
    NORMAL,    // spawn enemies using the default randomised spawn coordinate system
    ARBITRARY, // spawn enemies but ignore the default system: this is to allow for spawning at arbitrary locations e.g.
               // enemy dies and spawns a new one in its proximity (if possible --has considerations)
    COUNT,     // Keep this last to get the number of spawn types
};

enum class TargetFlag
{
    HIVE,  // Target the hive ignoring everying; Default
    TOWER, // Target towers; if there are no towers then you should target the hive (default)
    COUNT, // Keep this last to get the number of target flags
};

// NOTE: world coordinates treat the center as 0,0
//       grid coordinates treat the top left as 0,0
// the grid (collision) is 23 x 40 pixels (22.5 x 40) with rounding up; a pixel is 16x16
// the world is 360 x 640
// refer to the coordiante_system file for more info

class PathfindingSystem; // Forward declaration

class SpawnSystem
{
private:
    entt::registry&    registry;
    GameGrid&          gameGrid;
    PathfindingSystem* pathfindingSystem;  // Will be set after construction
    bool               hasSpawned = false; // Track if enemy already spawned
    // Default values to keep the game running. HUGE CAVEAT: THESE BASIC VALUES MUST BE VALID AT ALL TIMES.
    // IDEALLY THERE SHOULD BE A CHECK IN THE INVOKING FUNCTION TO ENSURE THIS IS THE CASE; FOR NOW IT IS FINE
    unsigned int defaultRow;
    unsigned int defaultColumn;

    // for very trivial implementation of rnd; not random at all
    bool swt; // initially false

    // Store valid spawn coordinates (walkable cells within a grid tiles of border). Default a is 4.
    std::vector<glm::ivec2> validSpawnCoordinates;
    int                     validSpawnGridTileThreshold;

    // factory methods for enemy types
    entt::entity createEnemyNormal(entt::entity enemy, entt::entity target);
    entt::entity createEnemyBlitz(entt::entity enemy, entt::entity target);
    entt::entity createEnemyTank(entt::entity enemy, entt::entity target);
    entt::entity createEnemyBoss(entt::entity enemy, entt::entity target);
    entt::entity createEnemySwarmer(entt::entity enemy, entt::entity target);
    entt::entity createEnemyVolitant(entt::entity enemy, entt::entity target);

public:
    SpawnSystem(entt::registry& r, GameGrid& g, int validSpawnGridTileThreshold = 4);

    // Set pathfinding system (called after both are constructed); there is coupling here
    void setPathfindingSystem(PathfindingSystem* pf) { pathfindingSystem = pf; }

    // For now spawning logic doesn't depend on deltaTime; it is hardcoded [DEPRECATED?]
    // void update(float deltaTime);

    // Calculate and store valid spawn coordinates from game grid
    // Valid coordinates are walkable tiles within a=4 tiles of any border (default)
    // POINT OF FAILURE: no coords left
    void calculateValidSpawnCoordinates();

    // Get list of valid spawn coordinates
    const std::vector<glm::ivec2>& getValidSpawnCoordinates() const { return validSpawnCoordinates; }

    // Get random valid spawn loc (in grid coordinates)
    // Returns default spawn position if no valid coordinates available (robustness)
    glm::ivec2 getRandomSpawnCoordinate();

    // Helper function to find closest hive/tower cell to spawn position
    // Returns the world position of the closest hive/tower cell
    glm::vec2 spriteCollisionFix(glm::vec2 spawnWorldPos, glm::vec2& targetWorldPos, entt::entity hiveOrTowerEntity);

    // Find the nearest tower to a given (enemy world) position
    // Returns the tower entity and sets outTargetPos to the tower's position
    // Returns entt::null if no towers exist
    entt::entity findNearestTower(const glm::vec2& fromPos, glm::vec2& outTargetPos);

    // Factory
    // spawns a select enemy with varying characteristics given some spawn instruction
    // TODO: update the spawn logic for later iterations like so (should be implemented in wave sys):
    // the wave system should know where the player, tower locations etc. are  to set spawn instructions (spawnFlag
    // needs to be extended:
    //    if there is a high concentration of towers on one side, instruct that more enemies are spawned on that side
    //    Possible implementation: update the valid spawn coordinates to have a non-uniform distribution based on some
    //    heuristic)
    entt::entity spawnEnemy(
        EnemyType  type       = EnemyType::NORMAL,
        SpawnType  spawnFlag  = SpawnType::NORMAL,
        TargetFlag targetFlag = TargetFlag::HIVE,
        bool       swarm      = false
    );

    // Spawn an enemy at an EXPLICIT world position instead of a random spawn coordinate
    // This reuses the same targeting and pathfinding logic but starts from the provided position.
    // For boss spawns
    entt::entity spawnEnemyAtWorldPosition(
        EnemyType type, glm::vec2 spawnWorldPos, TargetFlag targetFlag = TargetFlag::HIVE
    );
};
