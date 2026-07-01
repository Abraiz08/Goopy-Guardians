#include "wave_system.hpp"
#include <chrono>
#include <entt/entt.hpp>
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "spawn_system.hpp"
#include "items/module_item.hpp"
#include "items/enhancer_item.hpp"
#include "modules/sniper_module.hpp"
#include "modules/radial_module.hpp"
#include "tools/freeze_tool.hpp"
#include "spawn_decision_tree.hpp"
#include "audio_system.hpp"
#include "pathfinding_system.hpp"
#include "game_grid.hpp"
#include <iostream>
#include <limits>
#include <cstdlib>
#include <cmath>

// ----------------------------------------------------------------------------
// WAVE SYSTEM AND DECISION TREE INTEGRATION
// (Roughly up to date and comprehensive: point is to get the gist)
//
// The WaveSystem and DecisionTree systems work in concert to manage enemy spawning
// during combat phase(s). This integration follows Sense-Think-Act pattern:
//
// INITIALIZATION (Constructor):
// - WaveSystem creates and stores a DecisionTree instance (m_decisionTree)
// - Tree is built via DecisionTreeBuilder::createDefaultTree() or createAdvancedTree() or createComplexTree()
// - Tree contains pre-registered (+implemented) condition/action functions mapped to string names
// - Timers (for tree) are initialized: m_timeSinceLastSpawn, m_timeSinceWaveStart, m_decisionTreeTimer
//
// RUNTIME EXECUTION (updateCombat):
// Every frame during WaveState_Combat:
//   1. Update all timers by deltaTime (dt)
//   2. When m_decisionTreeTimer >= m_decisionTreeTickRate (default 0.5s):
//      a. SENSE: buildSpawnContext() gathers current game state into SpawnContext
//         - Queries (entt's) registry for hive HP, enemy counts, player position, spawn points available ...
//         - Reads wave number, spawn points available, timing data, ...
//         - Provides pointers to SpawnSystem and registry for action execution (kept pointers will update to use
//         references later)
//      b. THINK: m_decisionTree.evaluate(context) traverses tree
//         - Starts at root node
//         - Evaluates condition nodes using registered functions (conditions are internal nodes)
//         - Follows true/false branches based on context data
//         - Terminates at action node which sets context.actionResult (actions are leaves)
//      c. ACT: executeSpawnAction(context) spawns enemy if decided - currently only spawn action is available, but in
//      all honesty what else could even be needed?
//         - (Everything after the traversal NOT the entire evaluation)
//         - Checks if shouldSpawn flag is set
//         - Validates spawn points available >= spawnCost
//         - Calls SpawnSystem::spawnEnemy() with determined parameters
//         - Deducts spawn points from wave state
//         - Resets m_timeSinceLastSpawn timer
//   3. Decision tree timer resets, cycle repeats
//
// KEY COUPLING POINTS:
// - SpawnContext struct MUST match what conditions/actions expect
// - buildSpawnContext() MUST populate all fields used by registered functions
// - executeSpawnAction() interprets SpawnAction result and updates Wave component
// - Tree only runs during WaveState_Combat (checked in updateCombat)
// - Timers reset on wave transitions via updateNewRound()
//
// VARIABLE LIFECYCLE:
// - m_decisionTree: Created once in constructor, persists entire game (can change if needed)
// - m_timeSinceLastSpawn: Reset on spawn, incremented every frame
// - m_timeSinceWaveStart: Reset on wave start, incremented during combat
// - m_decisionTreeTimer: Reset after tree evaluation, incremented every frame
// - SpawnContext: Created/destroyed each evaluation
//
// NOTE: Decision tree is ONLY active during WaveState_Combat. Other states
// (Prep, Reward, NewRound) are intended to use different logic and do not invoke the tree.
// ----------------------------------------------------------------------------

WaveSystem::WaveSystem(entt::registry& r, GameGrid& gg, SpawnSystem& spawner)
    : System(r, gg)
    , m_spawner(spawner)
    , m_wave(nullptr)
{
    //  initialize wave manager component/entity
    m_entity = r.create();
    m_wave   = &r.emplace<Wave>(
        m_entity,
        Wave{
              .state          = WaveState_Inactive,
              .round          = 1,
              .spawnAvail     = kOriginalSpawnTotal,
              .enemiesSpawned = 0,
              .enemiesKilled  = 0,
              .prepTimer      = std::chrono::duration<float>::zero(),
        }
    );
    flag = 0;

    // Initialize decision tree
    std::cout << "[WaveSystem] Initializing decision tree..." << std::endl;
    // --- choose the tree you want built ---
    // m_decisionTree = DecisionTreeBuilder::createDefaultTree();
    // m_decisionTree = DecisionTreeBuilder::createAdvancedTree();
    // m_decisionTree = DecisionTreeBuilder::createComplexTree();
    m_decisionTree = DecisionTreeBuilder::createWaveBasedTree();
    // --- end ---
    std::cout << "[WaveSystem] Decision tree initialized successfully" << std::endl;
}

WaveSystem::~WaveSystem()
{
    registry.destroy(m_entity);
}

void WaveSystem::updateInactive([[maybe_unused]] float dt)
{
    /*
      if (registry.view<Tutorial>().empty())
      {
          registry.patch<Wave>(m_entity, [](Wave& w) { w.state = WaveState_Prep; });
      }
      */
}

void WaveSystem::updateNewRound(float dt)
{
    // update the round count and "spawn avail", which determines how many "points" worth of enemies we can spawn
    // Currently, the `spawnAvail` is calculated based on 2 times the round count.

    // TODO: idk if we want a different decision tree (spawn mechanism) for each round see para at top

    // Code to spawn 50 enemies at once
    // if (oneTimeSpawnFifty)
    // {
    //     for (int i = 0; i < 30; ++i)
    //     {
    //         m_spawner.spawnEnemy(EnemyType::SWARMER, SpawnType::NORMAL, TargetFlag::TOWER, true);
    //     }
    //     oneTimeSpawnFifty = false;
    // }
    // ---

    // Reset boss spawn flag for new round
    m_bossSpawnedThisWave = false;
    // DEBUG: no couts/... just spawns a bunch of volitant enemies for debugging. - TODO: remove after confirmation
    // @testing and no bugs regarding behaviour EXCLUDING THIS LOOP
    // for (int i = 0; i < 10; ++i) { m_spawner.spawnEnemy(EnemyType::VOLITANT, SpawnType::NORMAL, TargetFlag::HIVE); }

    // Do any pre-round cleanup here
    registry.patch<Wave>(
        m_entity,
        [](Wave& w)
        {
            w.state = WaveState_Prep;
            w.round++;
            w.spawnAvail      = (int)(w.round + 7);
            w.enemiesSpawned  = 0;
            w.enemiesKilled   = 0;
            w.prepTimer       = std::chrono::duration<float>::zero();
            w.TEMP_spawnTimer = std::chrono::duration<float>::zero();

            // During the dedicated boss wave (round 10), don’t want decision tree spawns
            if (w.round == 10)
            {
                w.spawnAvail = 0;
            }
        }
    );

    // restore all towers to full hp
    for (const entt::entity tower: registry.view<Tower>())
    {
        registry.patch<Health>(tower, [](Health& h) { h.current = h.max; });
    }

    // NOTE: this kinda depends on the hive locs.
    // glm::vec2    dropPos    = registry.get<Position>(registry.view<Hive>().front()).pos;
    // switch (m_wave->round)
    // {
    //     case 5:
    //         ModuleItem::spawnModuleItem(registry, &SniperModule::sSniperModule, dropPos - glm::vec2(0.0f, 60.0f));
    //         break;
    //     case 10:
    //         ModuleItem::spawnModuleItem(registry, &RadialModule::sRadialModule, dropPos - glm::vec2(0.0f, 60.0f));
    //         break;
    // }

    // Reset decision tree timers for new round (round == wave)
    m_timeSinceLastSpawn = 0.0f;
    m_timeSinceWaveStart = 0.0f;
    m_decisionTreeTimer  = 0.0f;

    // start preparation music for new round
    Audio::stopSound("combat_music");
}

void WaveSystem::updatePrep(float dt)
{
    registry.patch<Wave>(m_entity, [dt](Wave& w) { w.prepTimer += std::chrono::duration<float>(dt); });

    // if prep phase is over, we want to swap to the combat phase
    if (m_wave->prepTimer >= DefaultWavePrepTime)
    {
        registry.patch<Wave>(
            m_entity,
            [](Wave& w)
            {
                w.state           = WaveState_Combat;
                w.prepTimer       = std::chrono::duration<float>::zero();
                w.TEMP_spawnTimer = std::chrono::duration<float>::zero();
            }
        );
        // hook up the onDestroy and onSpawn sink for enemy components
        registry.on_destroy<Tag<Tag_Enemy>>().connect<&WaveSystem::onEnemyKilled>(this);
        registry.on_construct<Tag<Tag_Enemy>>().connect<&WaveSystem::onEnemySpawned>(this);

        // start combat music when entering combat phase
        Audio::playSound("combat_music", 0.2f, true);
        Audio::stopSound("alien_remarks");
    }
}

// NOTE: spawn context is highly coupled with the decision tree system. DO NOT CHANGE IT WITHOUT MODIFYING THE DECISION
// TREE SYSTEM
//       as it stands both work in concert (refer to the bottom for minutiae)
void WaveSystem::updateCombat(float dt)
{
    // Update timers
    m_timeSinceLastSpawn += dt;
    m_timeSinceWaveStart += dt;
    m_decisionTreeTimer += dt;

    // TODO: update wave number
    // Dedicated boss wave (round 10) uses boss health/death to determine completion
    bool bossWave = (m_wave->round == 10);

    // Spawn boss at the start of combat phase for wave 10 (once per wave)
    if (bossWave && !m_bossSpawnedThisWave)
    {
        // Boss targets closest structure (tower or hive) instead of circling perimeter - closest calculation is done
        // inside spawn_system
        entt::entity boss     = m_spawner.spawnEnemy(EnemyType::BOSS, SpawnType::NORMAL, TargetFlag::TOWER);
        m_bossSpawnedThisWave = true;

        // OLD (below): Immediately set boss to use boundary-hugging movement instead of going to hive
        // NEW (above): Boss now pathfinds to closest structure like other enemies
        // if (registry.valid(boss))
        // {
        //     auto& bossPos = registry.get<Position>(boss);
        //     auto& bossPathfinding = registry.get<PathfindingAStar>(boss);
        //
        //     // Calculate a boundary path from its spawn position
        //     setBossBoundaryPath(boss, bossPos, bossPathfinding);
        // }
    }

    if (bossWave)
    {
        // When no boss entities remain AND no minions remain, the wave is over
        auto bossView   = registry.view<Tag<Tag_Enemy_Boss>>();
        auto minionView = registry.view<Minion>();

        bool noBossesRemain  = (bossView.begin() == bossView.end());
        bool noMinionsRemain = (minionView.begin() == minionView.end());

        if (noBossesRemain && noMinionsRemain)
        {
            registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
            registry.on_construct<Tag<Tag_Enemy>>().disconnect(this);
            registry.patch<Wave>(m_entity, [](Wave& w) { w.state = WaveState_Reward; });

            Audio::stopSound("combat_music");
            Audio::playSound("alien_remarks", 0.7f, true);
            return;
        }
    }
    else
    {
        // Non-boss waves: check if all decision-tree spawned enemies are gone
        // WARNING: watch out for unsigned wrap-around errors!!!
        // NEVER DECREMENT SPAWN AVAIL PAST WHAT IS AVAILABLE
        if (m_wave->spawnAvail == 0 && m_wave->enemiesKilled == m_wave->enemiesSpawned)
        {
            // Updates to enemiesKilled counter is done through component's on destroy hooks
            registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
            registry.on_construct<Tag<Tag_Enemy>>().disconnect(this);
            registry.patch<Wave>(m_entity, [](Wave& w) { w.state = WaveState_Reward; });

            // stop combat music when wave ends
            Audio::stopSound("combat_music");
            Audio::playSound("alien_remarks", 0.7f, true);
            return;
        }
    }

    // Run decision tree at fixed intervals (as of M2 it was 0.5s)
    // Do NOT spawn regular enemies during the dedicated boss wave (round 10 TODO: update)
    if (!bossWave && m_decisionTreeTimer >= m_decisionTreeTickRate && m_wave->spawnAvail > 0)
    {
        m_decisionTreeTimer = 0.0f;

        // Build context from current game state; refers to state tracking
        SpawnContext context = buildSpawnContext();

        // Evaluate decision tree
        m_decisionTree.evaluate(context);

        // Execute the action IF one was decided
        executeSpawnAction(context);
    }

    // -------------------------------------------------------------------
    // LEGACY CODE (replaced by decision tree)
    // perform spawning logic
    /*
    if (m_wave->spawnAvail > 0)
    {
        // perform some heuristic to determine when to spawn more enemies
        // perhaps Muhammad would like to do this part?
        // for now, let's just wait 2s
        if (m_wave->TEMP_spawnTimer >= std::chrono::duration<float>(2s))
        {
            registry.patch<Wave>(
                m_entity,
                [dt](Wave& w)
                {
                    w.TEMP_spawnTimer = std::chrono::duration<float>::zero();
                    // basic enemy -- todo based on enemy & heuristic
                    // WARNING: when updating this, NEVER spawn an enemy worth more than available -- wrap around error
                    w.spawnAvail -= 1;
                }
            );
            // determine which enemy to spawn -- Muhammad will also probably like this?
            // for now, default enemy spawn (same position each time for now?)

            // temp TODO; MAYBE refactor to have normal (enum & tag) at the top?
            if (flag % 3 == 0)
            {
                m_spawner.spawnEnemy(EnemyType::TANK, SpawnType::NORMAL, TargetFlag::TOWER);
            }
            else if (flag % 3 == 1)
            {
                m_spawner.spawnEnemy(EnemyType::BLITZ, SpawnType::NORMAL, TargetFlag::TOWER);
            }
            else if (flag % 3 == 2)
            {
                m_spawner.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
            }
            m_spawner.spawnEnemy();
            flag++;
        }
        else
        {
            registry.patch<Wave>(m_entity, [dt](Wave& w) { w.TEMP_spawnTimer += std::chrono::duration<float>(dt); });
        }
    }
    */
    // -------------------------------------------------------------------
}

void WaveSystem::updateReward(float dt)
{
    // present a menu for the player to choose some reward(s)

    // wait for player to choose a reward

    // let's skip this part for now, until we have some rewards to give!

    /*
      // TODO -- TEMP: random drop between sniper module and freeze tool
      glm::vec2 dropPos = registry.get<Position>(registry.view<Player>().front()).pos;

      if (rand() % 2 == 0)
      {
          ModuleItem::spawnModuleItem(registry, &SniperModule::sSniperModule, dropPos);
      }
      else
      {
          FreezeToolItem::spawnFreezeToolItem(registry, dropPos);
      }

      entt::entity freezeItem = FreezeToolItem::spawnFreezeToolItem(registry, dropPos);
      */

    registry.patch<Wave>(m_entity, [](Wave& w) { w.state = WaveState_NewRound; });
}

void WaveSystem::onEnemyKilled(entt::registry& r, entt::entity e)
{
    // Ignore minions for wave progress
    if (r.any_of<Minion>(e))
    {
        return;
    }

    const auto view = r.view<Wave>();
    for (const entt::entity we: view)
    {
        r.patch<Wave>(we, [](Wave& w) { w.enemiesKilled++; });
    }
}

void WaveSystem::onEnemySpawned(entt::registry& r, entt::entity e)
{
    // Ignore minions for wave progress
    if (r.any_of<Minion>(e))
    {
        return;
    }

    const auto view = r.view<Wave>();
    for (const entt::entity we: view)
    {
        r.patch<Wave>(we, [](Wave& w) { w.enemiesSpawned++; });
    }
}

void WaveSystem::update(float dt)
{
    // surely there's a better way to do this, and I'd do it with a dispatch map
    // but that doesn't work with non-static functions -- perhaps there's some way to bypass that
    switch (m_wave->state)
    {
        case WaveState_NewRound:
            updateNewRound(dt);
            break;
        case WaveState_Prep:
            updatePrep(dt);
            break;
        case WaveState_Combat:
            updateCombat(dt);
            break;
        case WaveState_Reward:
            updateReward(dt);
            break;
        case WaveState_Inactive:
            [[fallthrough]];
        default:
            updateInactive(dt);
            break;
    };
}

// NOTE: [DUPLICATE NOTE IK BUT IMPORTANT] spawn context is highly coupled with the decision tree system. DO NOT CHANGE
// IT WITHOUT MODIFYING THE DECISION TREE SYSTEM
SpawnContext WaveSystem::buildSpawnContext()
{
    // Initialize context with system references
    SpawnContext ctx(m_spawner, registry);

    // Wave information
    ctx.waveNumber = m_wave->round;

    // Hive health information
    auto hiveView = registry.view<Hive, Health>();
    if (!(hiveView.begin() == hiveView.end()))
    {
        auto        hiveEntity = hiveView.front();
        const auto& health     = hiveView.get<Health>(hiveEntity);
        ctx.hiveCurrentHP      = health.current;
        ctx.hiveMaxHP          = health.max;
        ctx.hiveHPPercent = health.max > 0 ? static_cast<float>(health.current) / static_cast<float>(health.max) : 1.0f;
    }

    // Tower count and DPS calculation
    auto towerView = registry.view<Tag<Tag_Tower>, Tower>();
    // ctx.towerCount = static_cast<int>(towerView.size());

    // Calculate tower count and average tower
    // Note: was having error with entt::view  .size() - had to iterate to count - i think multiple tag views don't have
    // size?
    int   towerCount = 0;
    float totalDPS   = 0.0f;
    for (auto tower: towerView)
    {
        towerCount++;
        if (Module::getFireCooldown(registry, tower) > 0.0f)
        {
            totalDPS += Module::getProjectileDamage(registry, tower) / Module::getFireCooldown(registry, tower);
        }
    }
    ctx.towerCount      = towerCount;
    ctx.averageTowerDPS = ctx.towerCount > 0 ? totalDPS / ctx.towerCount : 0.0f;

    // Timing information
    ctx.timeSinceLastSpawn = m_timeSinceLastSpawn;
    ctx.timeSinceWaveStart = m_timeSinceWaveStart;

    // Enemy information
    auto enemyView           = registry.view<Tag<Tag_Enemy>>();
    ctx.enemiesAlive         = static_cast<int>(enemyView.size()); // Single-component views have .size()
    ctx.enemiesSpawned       = m_wave->enemiesSpawned;
    ctx.spawnPointsAvailable = m_wave->spawnAvail;

    // Player position
    auto playerView = registry.view<Player, Position>();
    if (!(playerView.begin() == playerView.end()))
    {
        auto        playerEntity = playerView.front();
        const auto& pos          = playerView.get<Position>(playerEntity);
        ctx.playerPosition       = pos.pos;
    }

    return ctx;
}

void WaveSystem::executeSpawnAction(const SpawnContext& context)
{
    if (!context.actionResult.shouldSpawn)
    {
        return;
    }

    // Check if enough spawn points
    if (m_wave->spawnAvail < static_cast<unsigned int>(context.actionResult.spawnCost))
    {
        std::cout
            << "[WaveSystem] Not enough spawn points for action (need "
            << context.actionResult.spawnCost
            << ", have "
            << m_wave->spawnAvail
            << ")"
            << std::endl;
        return;
    }

    // Execute the spawn
    std::cout << "[WaveSystem] Executing spawn action via decision tree" << std::endl;
    m_spawner.spawnEnemy(
        context.actionResult.enemyType, context.actionResult.spawnType, context.actionResult.targetFlag
    );

    // Deduct spawn points
    registry.patch<Wave>(m_entity, [&context](Wave& w) { w.spawnAvail -= context.actionResult.spawnCost; });

    // Reset spawn timer
    m_timeSinceLastSpawn = 0.0f;
}

// boundary hugging behaviour
void WaveSystem::setBossBoundaryPath(entt::entity boss, Position& position, PathfindingAStar& pathfinding)
{
    // Get boss decision tree to initialize circling state
    auto* bossTree = registry.try_get<BossDecisionTree>(boss);
    if (!bossTree)
    {
        return; // Not a boss, shouldn't happen
    }

    // Determine map bounds in world space
    int cols = gameGrid.getNumCols();
    int rows = gameGrid.getNumRows();

    // Initialize based on spawn position to start closest side
    glm::vec2 center(cols * gameGrid.getCellWidth() / 2.0f, rows * gameGrid.getCellHeight() / 2.0f);

    glm::vec2 fromCenter = position.pos - center;

    // Set initial side based on spawn position, then will circle clockwise from there
    if (std::abs(fromCenter.y) > std::abs(fromCenter.x))
    {
        bossTree->currentBoundarySide = (fromCenter.y >= 0.0f) ? 2 : 0; // South or North
    }
    else
    {
        bossTree->currentBoundarySide = (fromCenter.x >= 0.0f) ? 1 : 3; // East or West
    }

    int minCol = 0;
    int maxCol = cols - 1;
    int minRow = 0;
    int maxRow = rows - 1;

    int targetRow = 0;
    int targetCol = 0;

    // Pick target based on current side - uses center and boundary
    switch (bossTree->currentBoundarySide)
    {
        case 0: // North
            targetRow = minRow;
            targetCol = cols / 2;
            break;
        case 1: // East
            targetRow = rows / 2;
            targetCol = maxCol;
            break;
        case 2: // South
            targetRow = maxRow;
            targetCol = cols / 2;
            break;
        case 3: // West
            targetRow = rows / 2;
            targetCol = minCol;
            break;
    }

    glm::ivec2 boundaryIndex(targetCol, targetRow);
    glm::vec2  boundaryPos = gameGrid.getCellCenter(boundaryIndex);

    // Just set the target position and INVALIDATE the path (to the hive)
    // The EnemyMovementSystem will handle pathfinding on the next frame
    registry.patch<PathfindingAStar>(
        boss,
        [&boundaryPos](PathfindingAStar& p)
        {
            p.waypoints.clear();
            p.currentWaypointIndex = 0;
            p.pathValid            = false;
            p.hasTarget            = true;
            p.targetPosition       = boundaryPos;
            p.stuckTimer           = 0.0f;
        }
    );
}
