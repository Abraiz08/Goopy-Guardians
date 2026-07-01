#include "enemy_manager.hpp"
#include "spawn_system.hpp"
#include "components.hpp"
#include "audio_system.hpp"
#include <iostream>

EnemyManager::EnemyManager(entt::registry& r, GameGrid& g, PathfindingSystem& pfs, SpawnSystem& ss)
    : System(r, g)
    , pathfindingSystem(pfs)
    , spawnSystem(ss)
    , previousTowerCount(0) // ASSUMPTION: start with 0 towers.
    , errorLogTimer(0.0f)   // prevent spam
{
    std::cout << "EnemyManager initialized with tower count tracking" << std::endl;
}

void EnemyManager::update(float dt)
{
    if (registry.view<Tag<Tag_Enemy>>().begin() == registry.view<Tag<Tag_Enemy>>().end())
    {
        return;
    }

    // Decrement error log timer
    if (errorLogTimer > 0.0f)
    {
        errorLogTimer -= dt;
    }

    // Check all enemies (both pathfinding and attacking) for destroyed targets (hive + towers)
    // This handles all cases:
    // - Tower destroyed while enemy pathfinding
    // - Tower destroyed while enemy attacking
    // - Hive destroyed TODO: COMPLETE THIS CASE (requires closing game loop logic)
    auto enemyView = registry.view<Tag<Tag_Enemy>, EnemyStats>();
    for (auto enemy: enemyView)
    {
        auto& stats = enemyView.get<EnemyStats>(enemy);

        // Check if target is valid
        if (stats.target != entt::null && !registry.valid(stats.target))
        {
            // Target (tower) was destroyed - reassign regardless of isAttacking state
            if (errorLogTimer <= 0.0f)
            {
                std::cout << "Enemy's target entity destroyed - reassigning to new target" << std::endl;
                errorLogTimer = errorLogInterval;
            }

            if (!reassignEnemyTarget(enemy))
            {
                // No valid targets - stop enemy (will be cleaned up elsewhere) STOPGAP TODO: see above
                registry.patch<EnemyStats>(
                    enemy,
                    [](EnemyStats& s)
                    {
                        s.isAttacking = false;
                        s.target      = entt::null;
                    }
                );

                // Stop pathfinding
                PathfindingAStar* pathfinding = registry.try_get<PathfindingAStar>(enemy);
                if (pathfinding)
                {
                    registry.patch<PathfindingAStar>(
                        enemy,
                        [](PathfindingAStar& p)
                        {
                            p.hasTarget = false;
                            p.pathValid = false;
                        }
                    );
                }
            }
        }
    }

    // Update attacking enemies (cooldowns, damage dealing)
    updateAttacking(dt);

    // Count current number of towers
    auto   towerView         = registry.view<Tag<Tag_Tower>>();
    size_t currentTowerCount = towerView.size();

    // Check if tower count has changed (tower added or removed)
    if (currentTowerCount != previousTowerCount)
    {
        std::cout
            << "Tower count changed: "
            << previousTowerCount
            << " -> "
            << currentTowerCount
            << " - recalculating all enemy paths"
            << std::endl;

        // TODO: add fix for when you insert a tower over an enemy
        recalculateAllEnemyPaths();
        previousTowerCount = currentTowerCount;
    }
}

// If a target is destroyed, expected behaviour is that its target is set to the hive.
void EnemyManager::recalculateAllEnemyPaths()
{
    std::cout << "Recalculating paths for all enemies..." << std::endl;

    auto enemyView = registry.view<Tag<Tag_Enemy>, PathfindingAStar, Position, EnemyStats>();

    int recalculatedCount = 0;
    for (auto enemyEntity: enemyView)
    {
        // Safety check: ensure entity is still valid
        if (!registry.valid(enemyEntity))
        {
            std::cerr << "Invalid enemy entity found in recalculateAllEnemyPaths" << std::endl;
            continue;
        }

        auto& pathfinding = enemyView.get<PathfindingAStar>(enemyEntity);
        auto& position    = enemyView.get<Position>(enemyEntity);
        auto& stats       = enemyView.get<EnemyStats>(enemyEntity);

        // Verify target is still valid
        if (stats.target == entt::null || !registry.valid(stats.target))
        {
            std::cout << "Enemy has invalid target during path recalculation - resetting to hive" << std::endl;

            // Set target to hive as fallback
            auto hiveView = registry.view<Hive, Position>();
            if (hiveView.begin() == hiveView.end())
            {
                std::cerr << "WARNING: No hive found for enemy target reset - skipping enemy" << std::endl;
                continue; // TODO: set to destroy
            }

            // Set the hive as the new target
            stats.target = hiveView.front();
            std::cout << "Reset enemy target to hive" << std::endl;
        }

        glm::vec2 currentPos = position.pos;
        glm::vec2 targetPos  = registry.get<Position>(stats.target).pos; // should work even if target is destroyed now.

        // Apply sprite collision fix to get closest cell of target structure
        targetPos = spawnSystem.spriteCollisionFix(currentPos, targetPos, stats.target);

        // Calculate new path from current position to adjusted target
        // VOLITANT enemies beeline directly to target, ignoring terrain -- redundant as rn vols just target hive
        std::vector<glm::vec2> newPath;
        if (registry.all_of<Tag<Tag_Enemy_Volitant>>(enemyEntity))
        {
            // VOLITANT enemies just beeline directly to target
            newPath.push_back(targetPos);
        }
        else
        {
            // Normal enemies use A* pathfinding
            newPath = pathfindingSystem.calculatePath(currentPos, targetPos);
        }

        // Update the pathfinding component with the new path
        registry.patch<PathfindingAStar>(
            enemyEntity,
            [&newPath, &targetPos](PathfindingAStar& pf)
            {
                pf.waypoints            = newPath;
                pf.currentWaypointIndex = 0; // Reset to start of new path
                pf.pathValid            = !newPath.empty();
                pf.targetPosition       = targetPos; // Update with offsetted position
                pf.stuckTimer           = 0.0f;
            }
        );

        // Reset attacking state - enemy needs to path to target again
        registry.patch<EnemyStats>(enemyEntity, [](EnemyStats& s) { s.isAttacking = false; });

        recalculatedCount++;
    }

    std::cout << "Recalculated paths for " << recalculatedCount << " enemies" << std::endl;
}

// FOR ATTACKING ENEMIES
void EnemyManager::updateAttacking(float dt)
{
    // Get all enemies that are attacking
    // NOTE: Target validity is checked in main update loop, so can assume valid targets here
    auto attackingView = registry.view<Tag<Tag_Enemy>, EnemyStats>();

    for (auto enemy: attackingView)
    {
        auto& stats = attackingView.get<EnemyStats>(enemy);

        // Skip if not attacking or frozen
        if (!stats.isAttacking || registry.all_of<Frozen>(enemy))
            continue;

        // Skip boss enemies - they use ranged attacks via BossSystem, not melee - sound also skipped
        bool isBoss = registry.all_of<Tag<Tag_Enemy_Boss>>(enemy);
        if (isBoss)
            continue;

        // Target validity already checked in main update - safe to proceed

        // Update cooldown timer
        stats.attackCooldownTimer -= dt;

        // DOES NOT ACCOUNT FOR DAMAGE TO TOWERS ON ACCOUNT OF MODIFIERS. TODO
        // Attack when cooldown reaches 0
        if (stats.attackCooldownTimer <= 0.0f)
        {
            // Deal damage to target
            Health* targetHealth = registry.try_get<Health>(stats.target);

            if (targetHealth)
            {
                // Apply damage
                registry.patch<Health>(stats.target, [&stats](Health& h) { h.current -= stats.damage; });

                // Mark target as health modified for cleanup/processing TODO update cleanup module or implement
                // alternate mechanism
                registry.emplace_or_replace<Tag<Tag_HealthModified>>(stats.target);

                // play structure damage sound at target position
                Position const& targetPos = registry.get<Position>(stats.target);
                Audio::playSoundAt("structure_damage", targetPos.pos, 0.7f);

                std::cout
                    << "Enemy dealt "
                    << stats.damage
                    << " damage to target. Target health: "
                    << targetHealth->current
                    << "/"
                    << targetHealth->max
                    << std::endl;

                std::string attackSpriteName;
                if (registry.all_of<Tag<Tag_Enemy_Normal>>(enemy)) // TODO: update to incoportate BOSS enemy + flying.
                {
                    attackSpriteName = "basic_enemy_attack";
                }
                else if (registry.all_of<Tag<Tag_Enemy_Tank>>(enemy))
                {
                    attackSpriteName = "tank_enemy_attack";
                }
                else if (registry.all_of<Tag<Tag_Enemy_Swarmer>>(enemy)) // --- SUPERANNUATED
                {
                    attackSpriteName = "blitz_enemy_attack"; // Using blitz attack animation for swarmer (placeholder)
                }
                else if (registry.all_of<Tag<Tag_Enemy_Volitant>>(enemy))
                {
                    attackSpriteName = "air_enemy_attack";
                }
                else
                {
                    attackSpriteName = "blitz_enemy_attack";
                }

                SpriteRenderer& sr = registry.get<SpriteRenderer>(enemy);
                sr.spriteName      = attackSpriteName;

                if (registry.all_of<AnimationPlayer>(enemy))
                {
                    auto& ap        = registry.get<AnimationPlayer>(enemy);
                    ap.progressTime = 0.0f;
                    ap.playing      = true;
                    ap.loop         = false;
                }
            }
            else
            {
                // Log only if timer allows (spam prevention)
                if (errorLogTimer <= 0.0f)
                {
                    std::cout << "Enemy's target has no Health component - stopping attack" << std::endl;
                    errorLogTimer = errorLogInterval;
                }
                registry.patch<EnemyStats>(enemy, [](EnemyStats& s) { s.isAttacking = false; });
                continue;
            }

            // Reset cooldown for next attack
            registry.patch<EnemyStats>(
                enemy, [&stats](EnemyStats& s) { s.attackCooldownTimer = s.attackCooldownPeriod; }
            );
        }
    }
}

// (dist hive < dist any tower) ? hive : tower
entt::entity EnemyManager::findClosestTarget(const glm::vec2& fromPos, glm::vec2& outTargetPos)
{
    entt::entity closestTarget = entt::null;
    float        minDistance   = std::numeric_limits<float>::max();

    // Check all towers
    auto towerView = registry.view<Tag<Tag_Tower>, Position>();
    for (auto towerEntity: towerView)
    {
        const auto& towerPos = towerView.get<Position>(towerEntity);
        float       distance = glm::distance(fromPos, towerPos.pos);

        if (distance < minDistance)
        {
            minDistance   = distance;
            closestTarget = towerEntity;
            outTargetPos  = towerPos.pos;
        }
    }

    // Check hive
    auto hiveView = registry.view<Hive, Position>();
    if (hiveView.begin() != hiveView.end())
    {
        entt::entity hiveEntity = hiveView.front();
        const auto&  hivePos    = hiveView.get<Position>(hiveEntity);
        float        distance   = glm::distance(fromPos, hivePos.pos);

        if (distance < minDistance)
        {
            minDistance   = distance;
            closestTarget = hiveEntity;
            outTargetPos  = hivePos.pos;
        }
    }

    return closestTarget;
}

bool EnemyManager::reassignEnemyTarget(entt::entity enemy)
{
    // Get enemy's position and stats
    Position*   enemyPos = registry.try_get<Position>(enemy);
    EnemyStats* stats    = registry.try_get<EnemyStats>(enemy);

    if (!enemyPos || !stats)
    {
        std::cerr
            << "Cannot reassign target: enemy missing Position or EnemyStats; THIS IS A FAILURE STATE: REVISIT SPAWNING"
            << std::endl;
        return false;
    }

    glm::vec2    newTargetPos;
    entt::entity newTarget = findClosestTarget(enemyPos->pos, newTargetPos); // hive or tower

    if (newTarget == entt::null)
    {
        std::cerr << "No valid targets found (no towers or hive)" << std::endl; // FAILURE STATE
        return false;
    }

    // Apply sprite collision fix to get reachable target position
    newTargetPos = spawnSystem.spriteCollisionFix(enemyPos->pos, newTargetPos, newTarget);
    std::cout << "Applied sprite collision fix to target position" << std::endl;

    // Log which type of target was chosen --debugging
    if (registry.all_of<Tag<Tag_Tower>>(newTarget))
    {
        std::cout << "Reassigned enemy to closest tower" << std::endl;
    }
    else if (registry.all_of<Hive>(newTarget))
    {
        std::cout << "Reassigned enemy to hive" << std::endl;
    }

    // Update enemy's target and recalculate path
    registry.patch<EnemyStats>(
        enemy,
        [newTarget](EnemyStats& s)
        {
            s.target      = newTarget;
            s.isAttacking = false; // Stop attacking, need to path to new target
        }
    );

    // Calculate new path
    // VOLITANT enemies beeline directly to target, ignoring terrain
    std::vector<glm::vec2> newPath;
    if (registry.all_of<Tag<Tag_Enemy_Volitant>>(enemy))
    {
        // VOLITANT enemies just beeline directly to target -- kind of redundant as volitants just want the tower rn.
        newPath.push_back(newTargetPos);
    }
    else
    {
        // Normal enemies use A* pathfinding
        newPath = pathfindingSystem.calculatePath(enemyPos->pos, newTargetPos);
    }

    if (newPath.empty())
    {
        std::cerr << "Failed to calculate path to new target (inside enemy manager: reassignEnemyTarget)" << std::endl;
        return false;
    }

    // Haven't decided yet if component should be removed
    // Update pathfinding component with new path
    PathfindingAStar* pathfinding = registry.try_get<PathfindingAStar>(enemy);
    if (pathfinding)
    {
        std::cout << "Enemy HAD pathfinding component - (inside enemy manager: reassignEnemyTarget)" << std::endl;
        registry.patch<PathfindingAStar>(
            enemy,
            [&newPath, &newTargetPos](PathfindingAStar& pf)
            {
                pf.waypoints            = newPath;
                pf.currentWaypointIndex = 0;
                pf.pathValid            = true;
                pf.hasTarget            = true;
                pf.targetPosition       = newTargetPos;
                pf.stuckTimer           = 0.0f; // Reset stuck detection
            }
        );
    }
    else
    { // if I decide to remove the component when a target is reached, this will be the case
        std::cout
            << "Enemy doesn't have pathfinding component - creating one (inside enemy manager: reassignEnemyTarget)"
            << std::endl;
        // Enemy doesn't have pathfinding component - create one
        PathfindingAStar newPathfinding;
        newPathfinding.waypoints            = newPath;
        newPathfinding.currentWaypointIndex = 0;
        newPathfinding.pathValid            = true;
        newPathfinding.hasTarget            = true;
        newPathfinding.targetPosition       = newTargetPos;
        newPathfinding.stuckTimer           = 0.0f;
        newPathfinding.stuckThreshold       = 1.0f; // Default threshold
        newPathfinding.lastPosition         = enemyPos->pos;

        registry.emplace<PathfindingAStar>(enemy, newPathfinding);
    }

    std::cout
        << "Successfully reassigned enemy target and recalculated path ("
        << newPath.size()
        << " waypoints)"
        << std::endl;

    return true;
}
