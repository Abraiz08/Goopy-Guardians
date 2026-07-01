#include "spawn_system.hpp"
#include "components.hpp"
#include "pathfinding_system.hpp"
#include "game_grid.hpp"
#include <chrono>
#include <iostream>
#include <limits>
#include <random>

const float BASE_SPEED  = 50.0f;
const float BASE_DAMAGE = 1.0f;
const int   BASE_HEALTH = 3;

const float BAKE_STRENGTH = 0.3f;

SpawnSystem::SpawnSystem(entt::registry& r, GameGrid& g, int validSpawnGridTileThreshold)
    : registry(r)
    , gameGrid(g)
    , pathfindingSystem(nullptr)
    , hasSpawned(false)
    , defaultRow(11)
    , defaultColumn(3)
    , swt(false)
    , validSpawnGridTileThreshold(validSpawnGridTileThreshold) // default a = 4 (within 4 grid tiles of border)
{
    std::cout
        << "SpawnSystem initialized with grid: "
        << gameGrid.getNumCols()
        << "x"
        << gameGrid.getNumRows()
        << std::endl;

    // Set defaultRow to middle of grid (safe calculation after coordSystem is fully initialized)
    defaultRow = gameGrid.getNumCols() / 2;
    std::cout << "Default spawn position: row (y)=" << defaultRow << ", col (x)=" << defaultColumn << std::endl;

    // Verify opposite assignment. TODO: fix game grid and all occurences.
    std::cout << "GameGrid Cols: " << gameGrid.getNumCols() << std::endl;
    std::cout << "GameGrid Rows: " << gameGrid.getNumRows() << std::endl;

    // Calculate valid spawn coordinates
    calculateValidSpawnCoordinates();
}

entt::entity SpawnSystem::createEnemyTank(entt::entity enemy, entt::entity target)
{
    // Add the specific enemy tag
    registry.emplace<Tag<Tag_Enemy_Tank>>(enemy);
    // Add specific debug info
    registry.emplace<DebugInfo>(enemy, "Tank enemy.");
    // Add health (dies when health reaches 0); curr, max.
    registry.emplace<Health>(enemy, 5 * BASE_HEALTH, 5 * BASE_HEALTH);
    // Add enemy stats: speed, isAttacking, target, damage, attackCooldownPeriod, attackCooldownTimer
    // Tank: 50% speed, 200% damage, 1.0s attack cooldown, SWARM ENABLED
    EnemyStats tankStats;
    tankStats.speed                = 0.5f * BASE_SPEED;
    tankStats.isAttacking          = false;
    tankStats.target               = target;
    tankStats.damage               = 2.0f * BASE_DAMAGE;
    tankStats.attackCooldownPeriod = 1.0f;
    tankStats.attackCooldownTimer  = 0.0f;
    tankStats.swarm                = true;
    registry.emplace<EnemyStats>(enemy, tankStats);
    auto& sr        = registry.emplace<SpriteRenderer>(enemy, "tank_enemy_walking", true);
    sr.bakeStrength = BAKE_STRENGTH;
    registry.emplace<AnimationPlayer>(enemy, 0.0f, true, true);

    return enemy;
}

entt::entity SpawnSystem::createEnemyBlitz(entt::entity enemy, entt::entity target)
{
    registry.emplace<Tag<Tag_Enemy_Blitz>>(enemy);
    registry.emplace<DebugInfo>(enemy, "Blitz enemy.");
    registry.emplace<Health>(enemy, BASE_HEALTH, BASE_HEALTH);
    // Add enemy stats: speed, isAttacking, target, damage, attackCooldownPeriod, attackCooldownTimer

    // Blitz: 200% speed, 100% damage, 0.5s attack cooldown (fast attacks), NO SWARM
    EnemyStats blitzStats;
    blitzStats.speed                = 2.0f * BASE_SPEED;
    blitzStats.isAttacking          = false;
    blitzStats.target               = target;
    blitzStats.damage               = BASE_DAMAGE;
    blitzStats.attackCooldownPeriod = 0.5f;
    blitzStats.attackCooldownTimer  = 0.0f;
    blitzStats.swarm                = false; // Disable BOIDS behavior for blitz (fast solo attacker)
    registry.emplace<EnemyStats>(enemy, blitzStats);
    // Update after D gives new sprite
    auto& sr        = registry.emplace<SpriteRenderer>(enemy, "blitz_enemy_walking", true);
    sr.bakeStrength = BAKE_STRENGTH;
    registry.emplace<AnimationPlayer>(enemy, 0.0f, true, true);

    return enemy;
}

entt::entity SpawnSystem::createEnemyNormal(entt::entity enemy, entt::entity target)
{
    registry.emplace<Tag<Tag_Enemy_Normal>>(enemy);
    registry.emplace<DebugInfo>(enemy, "Basic enemy.");
    registry.emplace<Health>(enemy, BASE_HEALTH, BASE_HEALTH);

    // Normal: 100% speed, 100% damage, 0.75s attack cooldown (balanced), SWARM ENABLED
    EnemyStats normalStats;
    normalStats.speed                = BASE_SPEED;
    normalStats.isAttacking          = false;
    normalStats.target               = target;
    normalStats.damage               = BASE_DAMAGE;
    normalStats.attackCooldownPeriod = 0.75f;
    normalStats.attackCooldownTimer  = 0.0f;
    normalStats.swarm                = true;
    registry.emplace<EnemyStats>(enemy, normalStats);
    auto& sr        = registry.emplace<SpriteRenderer>(enemy, "basic_enemy_walking", true);
    sr.bakeStrength = BAKE_STRENGTH;
    registry.emplace<AnimationPlayer>(enemy, 0.0f, true, true);

    return enemy;
}

// Boss does NOT swarm - uses standard pathfinding with ranged combat distance
entt::entity SpawnSystem::createEnemyBoss(entt::entity enemy, entt::entity target)
{
    registry.emplace<Tag<Tag_Enemy_Boss>>(enemy);
    registry.emplace<DebugInfo>(enemy, "Boss enemy with projectile attacks and minion spawning.");

    // Boss: High health (15x base), fast speed (200%), moderate damage
    registry.emplace<Health>(enemy, 15 * BASE_HEALTH, 15 * BASE_HEALTH);

    // Boss: 200% speed, 150% damage, 1.0s attack cooldown
    EnemyStats bossStats;
    bossStats.speed                = 2.0f * BASE_SPEED; // 100 pixels/sec (fast movement)
    bossStats.isAttacking          = false;             // Starts in pathfinding mode
    bossStats.target               = target;            // Initial target (tower or hive)
    bossStats.damage               = 1.5f * BASE_DAMAGE;
    bossStats.attackCooldownPeriod = 1.0f;
    bossStats.attackCooldownTimer  = 0.0f;
    bossStats.swarm                = false; // CRITICAL: Boss uses standard movement, not BOIDS

    registry.emplace<EnemyStats>(enemy, bossStats);

    // Add boss-specific decision tree component for projectile shooting and minion spawning
    // Projectile Logic (BossSystem):
    //   - Health > 50%: shoots 1 projectile every 4 seconds
    //   - Health <= 50%: shoots 2 projectiles every 4 seconds (staggered 0.5s apart)
    //   - Projectile damage: 2 HP, speed: 200 pixels/sec
    // Minion Spawning (BossSystem):
    //   - HP >= 75%: 1 NORMAL for towers (every 5 seconds)
    //   - HP >= 50%: 1 TANK + 1 NORMAL for towers
    //   - HP < 50%: 2 BLITZ for hive + 1 TANK for tower
    registry.emplace<BossDecisionTree>(enemy);

    // Use tank sprite for now (can be updated when boss sprite is available)
    registry.emplace<SpriteRenderer>(enemy, "tank_enemy_walking", true);
    registry.emplace<AnimationPlayer>(enemy, 0.0f, true, true);

    return enemy;
}

entt::entity SpawnSystem::createEnemySwarmer(entt::entity enemy, entt::entity target)
{
    registry.emplace<Tag<Tag_Enemy_Swarmer>>(enemy);
    registry.emplace<DebugInfo>(enemy, "Swarmer enemy with BOIDS behavior.");
    registry.emplace<Health>(enemy, BASE_HEALTH - 1, BASE_HEALTH - 1); // Slightly weaker (2 HP)

    // Swarmer: 125% speed, 10% damage, 0.6s attack cooldown (fast and swarms)
    // IMPORTANT: Set swarm flag to true
    EnemyStats stats;
    stats.speed                = 1.0 * BASE_SPEED; // 0.8 or 2.5; latter for chaos
    stats.isAttacking          = false;
    stats.target               = target;
    stats.damage               = 0.10f * BASE_DAMAGE; // Damage is in whole numbers...
    stats.attackCooldownPeriod = 0.6f;
    stats.attackCooldownTimer  = 0.0f;
    stats.swarm                = true; // Enable BOIDS behavior
    registry.emplace<EnemyStats>(enemy, stats);

    // Use enemy_placeholder sprite TODO: update for real sprite
    registry.emplace<SpriteRenderer>(enemy, "blitz_enemy_walking", true);
    registry.emplace<AnimationPlayer>(enemy, 0.0f, true, true);

    return enemy;
}

entt::entity SpawnSystem::createEnemyVolitant(entt::entity enemy, entt::entity target)
{
    registry.emplace<Tag<Tag_Enemy_Volitant>>(enemy);
    registry.emplace<DebugInfo>(enemy, "Volitant enemy (flying, ignores terrain).");
    registry.emplace<Health>(enemy, BASE_HEALTH * 5, BASE_HEALTH);

    // Volitant: 150% speed (fast but not as fast as Blitz), 100% damage, 0.6s attack cooldown
    // Slightly faster than normal to compensate for straight-line movement making it easier to target TODO: fine-tune
    // when balancing
    EnemyStats stats;
    stats.speed                = 1.5 * BASE_SPEED;
    stats.isAttacking          = false;
    stats.target               = target;
    stats.damage               = BASE_DAMAGE;
    stats.attackCooldownPeriod = 0.6f;
    stats.attackCooldownTimer  = 0.0f;
    stats.swarm                = false; // Enable BOIDS behavior
    registry.emplace<EnemyStats>(enemy, stats);

    // Use Blitz sprite as requested
    auto& sr        = registry.emplace<SpriteRenderer>(enemy, "air_enemy_walking", true);
    sr.bakeStrength = BAKE_STRENGTH;
    registry.emplace<AnimationPlayer>(enemy, 0.0f, true, true);

    return enemy;
}

// Calculate and store valid spawn coordinates from game grid
// Valid coordinates are walkable tiles within a=4 tiles of any border (default)
void SpawnSystem::calculateValidSpawnCoordinates()
{
    validSpawnCoordinates.clear();

    const int bd = validSpawnGridTileThreshold; // Maximum distance from border in grid tiles; default a = 4
    // NOTE: GameGrid has numRows/numCols swapped... numRows=width, numCols=height TODO: FIX THE GAMEGRID. VERY VERY
    // VERY VERY VERY IMPORTANT: THIS IS TEMPORARY FIX
    int gridWidth  = gameGrid.getNumRows(); // Actually the width (numRows is swapped)
    int gridHeight = gameGrid.getNumCols(); // Actually the height (numCols is swapped)

    std::cout
        << "Calculating valid spawn coordinates for grid: "
        << gridWidth
        << "x"
        << gridHeight
        << " (border distance: "
        << bd
        << " tiles)"
        << std::endl;

    // Iterate through all grid positions
    for (int row = 0; row < gridHeight; ++row)
    {
        for (int col = 0; col < gridWidth; ++col)
        {
            glm::ivec2 gridPos(col, row);

            // Check if this position is valid for the grid
            if (!gameGrid.isIndexValid(gridPos))
                continue;

            // Check if the cell is walkable (only walkable matters); Tie: remember that this vector needs to be updated
            // when the grid changes consider using a component so that you can use built-in observer method.
            TerrainType terrain = gameGrid.getCell(gridPos).terrain;
            if (terrain != WALKABLE)
                continue;

            // Check if within a=4 tiles of any border
            bool nearBorder = (col < bd)
                              || // Near left border
                              (col >= gridWidth - bd)
                              || // Near right border
                              (row < bd)
                              ||                        // Near top border
                              (row >= gridHeight - bd); // Near bottom border

            if (nearBorder)
            {
                // Store as valid spawn coordinate (col=x, row=y)
                validSpawnCoordinates.push_back(gridPos);
            }
        }
    }

    std::cout
        << "Found "
        << validSpawnCoordinates.size()
        << " valid spawn coordinates (walkable cells within "
        << bd
        << " tiles of border)."
        << std::endl;

    /** Border zones for a=4, grid is 40 (width) x 23 (height):
    Cols 0-3:    Left border zone
    Cols 4-35:   Interior (not valid)
    Cols 36-39:  Right border zone

    Rows 0-3:    Top border zone
    Rows 4-18:   Interior (not valid)
    Rows 19-22:  Bottom border zone
    */

    // Debug: Show distribution of valid spawns NOTE: the bottom edge is going to have less spawn cooridnates due to
    // game map (M2)
    int leftCount = 0, rightCount = 0, topCount = 0, bottomCount = 0;
    for (const auto& coord: validSpawnCoordinates)
    {
        if (coord.x < bd)
            leftCount++;
        if (coord.x >= gridWidth - bd)
            rightCount++;
        if (coord.y < bd)
            topCount++;
        if (coord.y >= gridHeight - bd)
            bottomCount++;
    }
    std::cout
        << "  Left edge: "
        << leftCount
        << ", Right edge: "
        << rightCount
        << ", Top edge: "
        << topCount
        << ", Bottom edge: "
        << bottomCount
        << std::endl;
}

glm::ivec2 SpawnSystem::getRandomSpawnCoordinate()
{
    if (validSpawnCoordinates.empty())
    {
        std::cerr << "WARNING: No valid spawn coordinates available. Using default position." << std::endl;
        return glm::ivec2(defaultColumn, defaultRow);
    }

    // Use static random engine to avoid reseeding every call
    static std::random_device rd;
    static std::mt19937       gen(rd()); // Mersenne Twister
    // works with MT engine; facilitates uniform INT distribution
    std::uniform_int_distribution<size_t> dist(0, validSpawnCoordinates.size() - 1);

    size_t randomIndex = dist(gen);
    return validSpawnCoordinates[randomIndex];
}

// Find the closest hive/tower cell to the spawn position so enemies don't all converge on center
// Assumes 3x3 hive/tower and 8x8 grid cell
// "Dimensions" is in grid cell not pixel i.e. {3, 3}
// world is float, grid is integer
// REQUIREMENT: assumes that every target given has a way to reach it AND waypoints are a grid cell ('s center)
glm::vec2 SpawnSystem::spriteCollisionFix(
    glm::vec2 spawnWorldPos, glm::vec2& targetWorldPos, entt::entity hiveOrTowerEntity
)
{
    // Get hive's/tower's grid position and dimensions
    const Position&   htPos = registry.get<Position>(hiveOrTowerEntity);
    const Dimensions& htDim = registry.get<Dimensions>(hiveOrTowerEntity);

    glm::ivec2 hiveGridPos = gameGrid.worldToGrid(htPos.pos);
    glm::ivec2 size        = htDim.size; // in grid cells

    // confirmed for 3x3 only.
    // Calculate the top-left corner (grid coords) of the hive's/tower's occupied area
    int startRow = hiveGridPos.y - size.y / 2;
    int startCol = hiveGridPos.x - size.x / 2;

    // Find the closest cell among all cells occupied by the hive/tower
    // A cell is reachable if at least one of its 8 surrounding cells is not SOLID
    float      minDistance = std::numeric_limits<float>::max();
    glm::ivec2 closestCell = hiveGridPos; // Default to center

    for (int row = 0; row < size.y; ++row)
    {
        for (int col = 0; col < size.x; ++col)
        {
            glm::ivec2 currentCell(startCol + col, startRow + row);

            if (!gameGrid.isIndexValid(currentCell))
                continue;

            // Calculate distance from spawn position to this cell's center
            glm::vec2 cellCenter = gameGrid.getCellCenter(currentCell);
            float     distance   = glm::distance(spawnWorldPos, cellCenter);

            if (distance < minDistance)
            {
                minDistance = distance;
                closestCell = currentCell;
            }
        }
    }

    // Return closest cell's center
    return gameGrid.getCellCenter(closestCell);
}

entt::entity SpawnSystem::findNearestTower(const glm::vec2& fromPos, glm::vec2& outTargetPos)
{
    auto towerView = registry.view<Tag<Tag_Tower>, Position>();

    // If no towers exist, return null; this will cause default behaviour: if (hive available) ? hive : map center;
    if (towerView.begin() == towerView.end())
    {
        return entt::null;
    }

    entt::entity nearestTower = entt::null;
    float        minDistance  = std::numeric_limits<float>::max();

    // Iterate through all towers to find the nearest
    for (auto towerEntity: towerView)
    {
        const auto& towerPos = towerView.get<Position>(towerEntity);
        float       distance = glm::distance(fromPos, towerPos.pos); // euclidean

        if (distance < minDistance)
        {
            minDistance  = distance;
            nearestTower = towerEntity;
            outTargetPos = towerPos.pos;
        }
    }

    return nearestTower;
}

entt::entity SpawnSystem::spawnEnemy(EnemyType type, SpawnType spawnFlag, TargetFlag targetFlag, bool swarm)
{
    int          spawnCol;
    int          spawnRow;
    glm::ivec2   spawnGridPos;
    glm::vec2    targetWorldPos;
    entt::entity targetEntity = entt::null; // Track the target entity

    // >>> CHOOSE SPAWNING MECHANISM
    switch (spawnFlag)
    {
        case SpawnType::NORMAL:
            // Get a random valid spawn coordinate from pre-calculated list
            // Note: ivec2(x, y) = ivec2(col, row) because x=col, y=row
            spawnGridPos = getRandomSpawnCoordinate();
            spawnCol     = spawnGridPos.x;
            spawnRow     = spawnGridPos.y;
            break;
        case SpawnType::ARBITRARY:
            // TODO: implement arbitrary spawning --has considerations (is for later enemies like necromancer)
            spawnGridPos = getRandomSpawnCoordinate();
            spawnCol     = spawnGridPos.x;
            spawnRow     = spawnGridPos.y;
            break;
        default: // FALLBACK; this SHOULD NOT HAPPEN
            spawnCol = defaultColumn;
            spawnRow = defaultRow;
            break;
    }

    // Convert grid position to world coordinates (centered in the tile)
    glm::vec2 spawnWorldPos = gameGrid.getCellCenter(spawnGridPos);

    // >>> SET TARGET based on targetFlag
    // default is: (hive available) ? hive : map center
    switch (targetFlag)
    {
        case TargetFlag::HIVE:
        {
            // Get the hive's ACTUAL position (the enemy's target)
            auto hiveView = registry.view<Hive, Position>();
            if (!(hiveView.begin() == hiveView.end())) // check for empty view i.e., hive exists
            {
                targetEntity   = hiveView.front();
                targetWorldPos = hiveView.get<Position>(targetEntity).pos;
                // use euclidean distance to calculate the grid cell closest to the spawn location to fix sprite overlap
                // minimally; prevents convergence
                targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
                std::cout
                    << "Using hive position as target: ("
                    << targetWorldPos.x
                    << ", "
                    << targetWorldPos.y
                    << ")"
                    << std::endl;
            }
            else
            {
                // Fallback: use grid center; IMPORTANT: THIS DOES NOT FIX THE SPRITE COLLISION ISSUE SO IS UNDESIRABLE
                int targetCol  = gameGrid.getNumCols() / 2;
                int targetRow  = gameGrid.getNumRows() / 2;
                targetWorldPos = gameGrid.getCellCenter(glm::ivec2(targetCol, targetRow));
                targetEntity   = entt::null;
                std::cerr << "WARNING: No hive found, using fallback as target; revisit if happens" << std::endl;
            }
            break;
        }
        case TargetFlag::TOWER:
        {
            // Find the nearest tower to the spawn position
            targetEntity = findNearestTower(spawnWorldPos, targetWorldPos);

            if (targetEntity != entt::null)
            {
                // Apply sprite collision fix for tower target
                targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
                std::cout
                    << "Using nearest tower as target: ("
                    << targetWorldPos.x
                    << ", "
                    << targetWorldPos.y
                    << ")"
                    << std::endl;
            }
            else
            {
                // No towers exist - fallback to hive
                std::cout << "No towers found, falling back to hive as target" << std::endl;
                auto hiveView = registry.view<Hive, Position>();
                if (!(hiveView.begin() == hiveView.end()))
                {
                    targetEntity   = hiveView.front();
                    targetWorldPos = hiveView.get<Position>(targetEntity).pos;
                    targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
                    std::cout
                        << "Using hive position as fallback target: ("
                        << targetWorldPos.x
                        << ", "
                        << targetWorldPos.y
                        << ")"
                        << std::endl;
                }
                else
                {
                    // fallback to fallback: use grid center (Assumes is valid loc)
                    int targetCol  = gameGrid.getNumCols() / 2;
                    int targetRow  = gameGrid.getNumRows() / 2;
                    targetWorldPos = gameGrid.getCellCenter(glm::ivec2(targetCol, targetRow));
                    targetEntity   = entt::null;
                    std::cerr << "WARNING: No hive or towers found, using grid center as target" << std::endl;
                }
            }
            break;
        }
        default: // just the hive or the default coordinates (grid center) IMPORTANT: grid center must be a "valid"
                 // target
        {
            // Default to hive
            auto hiveView = registry.view<Hive, Position>();
            if (!(hiveView.begin() == hiveView.end()))
            {
                targetEntity   = hiveView.front();
                targetWorldPos = hiveView.get<Position>(targetEntity).pos;
                targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
            }
            else // defualt to center
            {
                int targetCol  = gameGrid.getNumCols() / 2;
                int targetRow  = gameGrid.getNumRows() / 2;
                targetWorldPos = gameGrid.getCellCenter(glm::ivec2(targetCol, targetRow));
                targetEntity   = entt::null;
            }
            break;
        }
    }

    std::cout
        << "Spawning enemy "
        << enemyTypeToString(type)
        << " at grid position: ("
        << spawnCol
        << ", "
        << spawnRow
        << ")"
        << std::endl;

    // >>> SET COMPONENTS
    // Set components common to all enemies
    auto enemy = registry.create();
    registry.emplace<Tag<Tag_Enemy>>(enemy);
    registry.emplace<Position>(enemy, spawnWorldPos.x, spawnWorldPos.y); // determined by spawnFlag
    registry.emplace<Collider>(enemy); // all have it; its usage varies (though idk if I even need to include this)

    // all have it; use varies
    // Add motion (start with zero velocity + scaled down to fit tile + no rotation)
    // the specific speed (not velocity) is determined inside enemy movement system using switch
    // NOTE: the 0.5 transformation is because of collision
    // NOTE: the transformation does not work owing to render_system not using the scale transform component TODO: check
    // TODO: update after D completes animation
    registry.emplace<Motion>(enemy, glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.5f), 0.0f);
    registry.emplace<RenderLayer<RenderLayer_World>>(enemy);

    // Damage Particle Emitter
    registry.emplace<SimpleColoredParticleEmitter>(
        enemy,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {                                   0.f,                         0.f},
                .emitDir           = {                                   0.f,                        -5.f},
                .randomDirStrength = 5.f,
                .shape             = ParticleEmitterShape::Rect,
                .wh                = {                                  16.f,                        16.f},
                .color             = {.start = {0.471f, 0.024f, 0.024f, 1.f}, .end = {0.f, 0.f, 0.f, 0.f}},
                .totalLifetime     = {                                  0.5f,                         1.f},
                .scaleMinMax       = {                                   1.f,                         5.f},
                .stopEmitting      = true,
                .destroyOnStop     = false,
                .waitToDestroy     = std::chrono::duration<float>(0.1f),
                .maxParticles      = 10,
    }
        )
    );

    // >>> SET PATHFINDING AND COMPONENTS
    // Calculate path using A* pathfinding; pathfinder remains the same - only vary the target
    // VOLITANT enemies ignore terrain and beeline directly to target
    std::vector<glm::vec2> path;
    bool                   pathValid = false;

    std::cout << "Spawn pos: (" << spawnWorldPos.x << ", " << spawnWorldPos.y << ")" << std::endl;
    std::cout << "Target pos: (" << targetWorldPos.x << ", " << targetWorldPos.y << ")" << std::endl;

    if (type == EnemyType::VOLITANT)
    {
        // For vols, no A* need be called. Path is one waypoint. A* component is trivially set w one wp. For
        // enemy_movement_system, no stuck detection, and just keeps proceeding towards waypoint unimpeded. [There is
        // extensibility regarding recalculating paths for if the target isn't the hive, but that is irrelevant, at
        // present].

        // VOLITANT enemies beeline directly to target, ignoring terrain
        // std::cout << "Creating direct beeline path for VOLITANT enemy..." << std::endl;
        path.push_back(targetWorldPos);
        pathValid = true; // default
        // std::cout << "Direct path created with 1 waypoint (target)" << std::endl;
    }
    else if (pathfindingSystem != nullptr)
    {
        // Normal enemies use A* pathfinding to avoid terrain
        std::cout << "Calling pathfinding..." << std::endl;
        path      = pathfindingSystem->calculatePath(spawnWorldPos, targetWorldPos);
        pathValid = !path.empty();

        if (pathValid)
        {
            std::cout << "Path calculated with " << path.size() << " waypoints" << std::endl;
        }
        else
        {
            std::cerr << "Failed to calculate path!" << std::endl;
        }
    }
    else
    {
        std::cerr << "PathfindingSystem is nullptr!" << std::endl;
    }

    // Add pathfinding component with calculated path
    // NOTE: does NOT need patch as a new component is being created, not modified/patched
    PathfindingAStar pathfinding;
    pathfinding.waypoints            = path;
    pathfinding.targetPosition       = targetWorldPos;
    pathfinding.currentWaypointIndex = 0;
    pathfinding.hasTarget            = true;
    pathfinding.pathValid            = pathValid;
    registry.emplace<PathfindingAStar>(enemy, pathfinding);

    // CREATE ENEMY TYPE-SPECIFIC COMPONENTS
    switch (type)
    {
        case EnemyType::TANK:
            createEnemyTank(enemy, targetEntity);
            break;
        case EnemyType::BLITZ:
            createEnemyBlitz(enemy, targetEntity);
            break;
        case EnemyType::NORMAL:
            createEnemyNormal(enemy, targetEntity);
            break;
        case EnemyType::BOSS:
            createEnemyBoss(enemy, targetEntity);
            break;
        case EnemyType::SWARMER: // SUPERANNUATED WON'T BE IN FINAL
            createEnemySwarmer(enemy, targetEntity);
            break;
        case EnemyType::VOLITANT:
            createEnemyVolitant(enemy, targetEntity);
            registry.emplace<RenderLayer<RenderLayer_Projectiles>>(enemy);
            break;
        default: // NORMAL
            std::cout << "WARNING: Invalid enemy type specified. Defaulting to BASIC" << std::endl;
            createEnemyNormal(enemy, targetEntity);
            break;
    }
    return enemy;
}

// Made a separate method for testing considerations - can be integrated into normal method.
entt::entity SpawnSystem::spawnEnemyAtWorldPosition(EnemyType type, glm::vec2 spawnWorldPos, TargetFlag targetFlag)
{
    // Derive grid position from provided world position (clamped by GameGrid)
    glm::ivec2 spawnGridPos = gameGrid.worldToGrid(spawnWorldPos);

    // -------- SHOULD ALMOST NEVER TRIGGER AS THE BOSS WILL ALWAYS BE IN A WALKABLE TILE & IT IS ALWAYS ON THE
    // PERIMETER (also game works fine w/o this) Check if the tile is walkable; if not, find a nearby walkable tile
    GridCell& cell = gameGrid.getCell(spawnGridPos);
    if (cell.terrain != TerrainType::WALKABLE)
    {
        // Search in expanding squares for a walkable tile
        bool found = false;
        for (int radius = 1; radius <= 5 && !found; ++radius)
        {
            for (int dx = -radius; dx <= radius && !found; ++dx)
            {
                for (int dy = -radius; dy <= radius && !found; ++dy)
                {
                    // Only check perimeter of current square (not interior)
                    if (std::abs(dx) != radius && std::abs(dy) != radius)
                        continue;

                    glm::ivec2 candidatePos(spawnGridPos.x + dx, spawnGridPos.y + dy);
                    if (gameGrid.isIndexValid(candidatePos))
                    {
                        GridCell& candidateCell = gameGrid.getCell(candidatePos);
                        if (candidateCell.terrain == TerrainType::WALKABLE)
                        {
                            spawnGridPos = candidatePos;
                            found        = true;
                        }
                    }
                }
            }
        }

        // If no walkable tile found within 5 tiles, use original (edge case)
        if (!found)
        {
            std::cout << "[SpawnSystem] Warning: Could not find walkable tile near minion spawn position" << std::endl;
        }
    }
    // ---------

    // Snap to cell center for consistency with other spawns
    spawnWorldPos = gameGrid.getCellCenter(spawnGridPos);

    glm::vec2    targetWorldPos;
    entt::entity targetEntity = entt::null;

    switch (targetFlag)
    {
        case TargetFlag::HIVE:
        {
            auto hiveView = registry.view<Hive, Position>();
            if (!(hiveView.begin() == hiveView.end()))
            {
                targetEntity   = hiveView.front();
                targetWorldPos = hiveView.get<Position>(targetEntity).pos;
                targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
            }
            else
            {
                int targetCol  = gameGrid.getNumCols() / 2;
                int targetRow  = gameGrid.getNumRows() / 2;
                targetWorldPos = gameGrid.getCellCenter(glm::ivec2(targetCol, targetRow));
                targetEntity   = entt::null;
            }
            break;
        }
        case TargetFlag::TOWER:
        {
            targetEntity = findNearestTower(spawnWorldPos, targetWorldPos);

            if (targetEntity != entt::null)
            {
                targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
            }
            else
            {
                auto hiveView = registry.view<Hive, Position>();
                if (!(hiveView.begin() == hiveView.end()))
                {
                    targetEntity   = hiveView.front();
                    targetWorldPos = hiveView.get<Position>(targetEntity).pos;
                    targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
                }
                else
                {
                    int targetCol  = gameGrid.getNumCols() / 2;
                    int targetRow  = gameGrid.getNumRows() / 2;
                    targetWorldPos = gameGrid.getCellCenter(glm::ivec2(targetCol, targetRow));
                    targetEntity   = entt::null;
                }
            }
            break;
        }
        default:
        {
            auto hiveView = registry.view<Hive, Position>();
            if (!(hiveView.begin() == hiveView.end()))
            {
                targetEntity   = hiveView.front();
                targetWorldPos = hiveView.get<Position>(targetEntity).pos;
                targetWorldPos = spriteCollisionFix(spawnWorldPos, targetWorldPos, targetEntity);
            }
            else
            {
                int targetCol  = gameGrid.getNumCols() / 2;
                int targetRow  = gameGrid.getNumRows() / 2;
                targetWorldPos = gameGrid.getCellCenter(glm::ivec2(targetCol, targetRow));
                targetEntity   = entt::null;
            }
            break;
        }
    }

    auto enemy = registry.create();
    registry.emplace<Tag<Tag_Enemy>>(enemy);
    registry.emplace<Position>(enemy, spawnWorldPos.x, spawnWorldPos.y);
    registry.emplace<Collider>(enemy);
    registry.emplace<Motion>(enemy, glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.5f), 0.0f);
    registry.emplace<RenderLayer<RenderLayer_World>>(enemy);

    registry.emplace<SimpleColoredParticleEmitter>(
        enemy,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {                                   0.f,                         0.f},
                .emitDir           = {                                   0.f,                        -5.f},
                .randomDirStrength = 5.f,
                .shape             = ParticleEmitterShape::Rect,
                .wh                = {                                  16.f,                        16.f},
                .color             = {.start = {0.471f, 0.024f, 0.024f, 1.f}, .end = {0.f, 0.f, 0.f, 0.f}},
                .totalLifetime     = {                                  0.5f,                         1.f},
                .scaleMinMax       = {                                   1.f,                         5.f},
                .stopEmitting      = true,
                .destroyOnStop     = false,
                .waitToDestroy     = std::chrono::duration<float>(0.1f),
                .maxParticles      = 10,
    }
        )
    );

    // Calculate path from boss/minion origin to chosen target
    std::vector<glm::vec2> path;
    bool                   pathValid = false;

    if (pathfindingSystem != nullptr)
    {
        path      = pathfindingSystem->calculatePath(spawnWorldPos, targetWorldPos);
        pathValid = !path.empty();
    }

    PathfindingAStar pathfinding;
    pathfinding.waypoints            = path;
    pathfinding.targetPosition       = targetWorldPos;
    pathfinding.currentWaypointIndex = 0;
    pathfinding.hasTarget            = true;
    pathfinding.pathValid            = pathValid;
    registry.emplace<PathfindingAStar>(enemy, pathfinding);

    switch (type)
    {
        case EnemyType::TANK:
            createEnemyTank(enemy, targetEntity);
            break;
        case EnemyType::BLITZ:
            createEnemyBlitz(enemy, targetEntity);
            break;
        case EnemyType::NORMAL:
            createEnemyNormal(enemy, targetEntity);
            break;
        case EnemyType::BOSS: // redundant
            createEnemyBoss(enemy, targetEntity);
            break;
        default:
            createEnemyNormal(enemy, targetEntity);
            break;
    }

    return enemy;
}

/**
Ignore this:

    /*
    // Check if there are any active enemies
    auto enemyView = registry.view<Tag<Tag_Enemy>>();
    if (!enemyView.empty())
=======
    // Add Tag_Swarm to enemies that have swarm behavior enabled - optimisation
    // This allows efficient filtering of swarm enemies without checking EnemyStats
    const EnemyStats& enemyStats = registry.get<EnemyStats>(enemy);
    if (enemyStats.swarm)
    {
        registry.emplace<Tag<Tag_Swarm>>(enemy);
        // std::cout << "Added Swarm tag to " << enemyTypeToString(type) << " enemy" << std::endl;
    }

    /* --- Previous swarm override logic ---
    // Set swarm to true. - could move to the related factory method.
    if (swarm)
    {
        registry.patch<EnemyStats>(enemy, [](EnemyStats& s) { s.swarm = true; });
    }

    // Apply swarm flag to any enemy type if explicitly requested
    // (though typically only SWARMER should use this)
    if (swarm && type != EnemyType::SWARMER)
    {
        registry.patch<EnemyStats>(enemy, [](EnemyStats& s) { s.swarm = true; });
    }
    */

//     return;
// }
