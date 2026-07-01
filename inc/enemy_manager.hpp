#pragma once
#include <entt/entt.hpp>
#include "system.hpp"
#include "components.hpp"
#include "pathfinding_system.hpp"
#include "game_grid.hpp"

// Forward declarations
class SpawnSystem;

// EnemyManager system that monitors collision map changes (tower placement/removal)
// and recalculates all enemy paths when the map changes

// Notes:
// - Manages the dynamic pathfinding (for now when towers are added/removed)
// - CAVEAT: does NOT handle when towers are destroyed by enemies or more specifically what happens when the TARGET
// disappears, in fact it doesn't even know
//           who the target is after its done with pathfinding

// Doesn't use entt's observer as after research it was determined that it is deprecated.

class EnemyManager : public System
{
public:
    EnemyManager(entt::registry& r, GameGrid& g, PathfindingSystem& pfs, SpawnSystem& ss);
    ~EnemyManager() = default; // default destruction

    void update(float dt);

    // Manually trigger path recalculation for all enemies
    // Called when collision map changes (tower added/removed)
    // Can NOT be called when target is destroyed, as does not allow you to specify target.
    void recalculateAllEnemyPaths();

    // Update attacking enemies - handle attack cooldowns and damage dealing
    void updateAttacking(float dt);

    // Reassign target for enemy when current target is destroyed
    // Returns true if new target was found, false if no valid targets exist; latter condition is a FAILURE state
    bool reassignEnemyTarget(entt::entity enemy);

    // NOTE: possibly a bit of redundnacy as spawn system uses a similar method. To fix, maybe put enemy preferences
    // INSIDE enemyStats? TODO Find the closest target (tower or hive) to a given position Returns entt::null if no
    // targets exist
    entt::entity findClosestTarget(const glm::vec2& fromPos, glm::vec2& outTargetPos);

private:
    PathfindingSystem& pathfindingSystem;
    SpawnSystem&       spawnSystem; // For sprite collision fix

    // Track tower count to detect additions/removals
    size_t previousTowerCount;

    // Spam prevention for error messages
    float       errorLogTimer;
    const float errorLogInterval = 2.0f; // Log errors at most once per 2 seconds
};
