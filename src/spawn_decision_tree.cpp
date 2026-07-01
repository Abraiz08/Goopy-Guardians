#include "spawn_decision_tree.hpp"
#include "spawn_system.hpp"
#include "components.hpp"
#include <iostream>
#include <sstream>
#include "macros.hpp"

// TODO: DEBUG_PRINTLN("[DecisionTree] Registered condition: " << name);

TreeNode* DecisionTree::getNode(const std::string& id)
{
    auto it = nodesJSON.find(id);
    return it != nodesJSON.end() ? &it->second : nullptr;
}

// ---
// set functions for registries
void DecisionTree::registerCondition(const std::string& name, ConditionFn fn)
{
    conditionRegistryJSON[name] = fn;
    DEBUG_PRINTLN("[DecisionTree] Registered condition: " << name);
}

void DecisionTree::registerAction(const std::string& name, ActionFn fn)
{
    actionRegistryJSON[name] = fn;
    std::cout << "[DecisionTree] Registered action: " << name << std::endl;
}

// ---
// invoke traversal
void DecisionTree::evaluate(SpawnContext& context)
{
    if (rootNodeIdJSON.empty())
    {
        std::cerr << "[DecisionTree] Error: No root node set. REVISIT BUILD" << std::endl;
        return;
    }

    // Reset action result (action is taken once at the end)
    context.actionResult.shouldSpawn = false;

    // Start evaluation from root
    evaluateNode(context, rootNodeIdJSON);
}

// ---
// evaluate node contingent on type.
// uses recursion (just trust)
void DecisionTree::evaluateNode(SpawnContext& context, const std::string& nodeId)
{
    TreeNode* node = getNode(nodeId);
    if (!node)
    {
        std::cerr << "[DecisionTree] Error: Node not found: " << nodeId << std::endl;
        return;
    }

    if (node->type == NodeType::Condition)
    {
        // Look up condition function
        auto it = conditionRegistryJSON.find(node->fnName);
        if (it == conditionRegistryJSON.end())
        {
            std::cerr
                << "[DecisionTree] Error: Condition not registered (REVISIT BUILD): "
                << node->fnName
                << std::endl;
            return;
        }

        // Evaluate condition via registered (condition) fn
        bool result = it->second(context, node->args);

        // Follow appropriate branch
        std::string nextNodeId = result ? node->trueChild : node->falseChild;
        if (nextNodeId.empty())
        {
            std::cerr
                << "[DecisionTree] Warning: No "
                << (result ? "true" : "false")
                << " child for condition node: "
                << nodeId
                << std::endl;
            return; // SHOULD NOT HAPPEN FOR CONDITION NODES. IF IT DOES, IT MEANS THE TREE WAS BUILT INCORRECTLY
        }

        // recurse
        evaluateNode(context, nextNodeId);
    }
    else // NodeType::Action (termination of traversal)
    {
        // Look up (registered) action function
        auto it = actionRegistryJSON.find(node->fnName);
        if (it == actionRegistryJSON.end())
        {
            std::cerr << "[DecisionTree] Error: Action not registered (REVISIT BUILD): " << node->fnName << std::endl;
            return;
        }

        // Execute action (modifies context.actionResult struct - THIS determines spawn behavior)
        it->second(context, node->args);
    }
}

bool DecisionTree::isValid() const
{
    if (rootNodeIdJSON.empty())
        return false;
    if (nodesJSON.find(rootNodeIdJSON) == nodesJSON.end())
        return false;

    // Could add more validation here (e.g., check all referenced nodes exist) - probably needless
    return true;
}

// util/debug
void DecisionTree::printTree() const
{
    std::cout << "[DecisionTree] Tree structure:" << std::endl;
    std::cout << "  Root: " << rootNodeIdJSON << std::endl;
    std::cout << "  Nodes: " << nodesJSON.size() << std::endl;
    for (const auto& pair: nodesJSON)
    {
        const TreeNode& node = pair.second;
        std::cout
            << "    - "
            << node.id
            << " ("
            << (node.type == NodeType::Condition ? "Condition" : "Action")
            << "): "
            << node.fnName;
        if (node.type == NodeType::Condition)
        {
            std::cout << " -> [T:" << node.trueChild << ", F:" << node.falseChild << "]";
        }
        std::cout << std::endl;
    }
}

// -----------------------------------------------------------------------------------------
namespace DecisionTreeBuilder
{
// register and define (implement fns) (default) conditions
void registerDefaultConditions(DecisionTree& tree)
{
    // --- Default conditions ---
    // Wave number comparisons <, >, ==
    tree.registerCondition(
        "wave_lt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 5);
            return ctx.waveNumber < static_cast<unsigned int>(threshold);
        }
    );

    tree.registerCondition(
        "wave_gt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 5);
            return ctx.waveNumber > static_cast<unsigned int>(threshold);
        }
    );

    tree.registerCondition(
        "wave_eq",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int value = args.value("value", 1);
            return ctx.waveNumber == static_cast<unsigned int>(value);
        }
    );

    // (HIVE) HP percentage checks
    tree.registerCondition(
        "hive_hp_percent_lt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            float threshold = static_cast<float>(args.value("value", 0.5));
            return ctx.hiveHPPercent < threshold;
        }
    );

    tree.registerCondition(
        "hive_hp_percent_gt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            float threshold = static_cast<float>(args.value("value", 0.5));
            return ctx.hiveHPPercent > threshold;
        }
    );

    // Tower count checks <, >, ==
    tree.registerCondition(
        "tower_count_gt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 0);
            return ctx.towerCount > threshold;
        }
    );

    tree.registerCondition(
        "tower_count_lt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 5);
            return ctx.towerCount < threshold;
        }
    );

    tree.registerCondition(
        "tower_count_eq",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int value = args.value("value", 0);
            return ctx.towerCount == value;
        }
    );

    // Timing checks <, >
    tree.registerCondition(
        "time_since_spawn_gt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            float threshold = static_cast<float>(args.value("value", 2.0));
            return ctx.timeSinceLastSpawn > threshold;
        }
    );

    tree.registerCondition(
        "time_since_wave_start_gt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            float threshold = static_cast<float>(args.value("value", 5.0));
            return ctx.timeSinceWaveStart > threshold;
        }
    );

    // Enemy count checks <, >
    tree.registerCondition(
        "enemies_alive_lt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 5);
            return ctx.enemiesAlive < threshold;
        }
    );

    tree.registerCondition(
        "enemies_alive_gt",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 0);
            return ctx.enemiesAlive > threshold;
        }
    );

    // Spawn points check >=
    tree.registerCondition(
        "spawn_points_gte",
        [](const SpawnContext& ctx, const JsonValue& args)
        {
            int threshold = args.value("value", 1);
            return ctx.spawnPointsAvailable >= threshold;
        }
    );

    // Combined conditions i.e. is within a range
    // (Decision trees DO support ranges (I think: if they don't then we can just use multiple conditions but think
    // about computational cost... and more boilerplate...))
    tree.registerCondition(
        "early_game", [](const SpawnContext& ctx, const JsonValue& args) { return ctx.waveNumber <= 3; }
    );

    tree.registerCondition(
        "mid_game",
        [](const SpawnContext& ctx, const JsonValue& args) { return ctx.waveNumber > 3 && ctx.waveNumber <= 7; }
    );

    tree.registerCondition(
        "late_game", [](const SpawnContext& ctx, const JsonValue& args) { return ctx.waveNumber > 7; }
    );

    // Random condition (for variety); "Randomness" was listed on the M2 rubric page.
    tree.registerCondition(
        "random_50", [](const SpawnContext& ctx, const JsonValue& args) { return (rand() % 100) < 50; }
    );
}

// register and define (implement fns) (default) actions
// --- Default actions ---
// AN ACTION IS A SPAWN INVOCATION (FOR NOW TODO: EXTEND)
void registerDefaultActions(DecisionTree& tree)
{
    // --- CORRESPOND TO COMMENTED OUT CODE IN WAVE SYSTEM (with additions ofc) ---
    // Spawn normal enemy targeting hive
    tree.registerAction(
        "spawn_normal_hive",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::NORMAL;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::HIVE;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 1; // TODO: BALANCE
            std::cout << "[Action] Spawn normal enemy targeting hive" << std::endl;
        }
    );

    // Spawn normal enemy targeting towers
    tree.registerAction(
        "spawn_normal_tower",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::NORMAL;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::TOWER;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 1;
            std::cout << "[Action] Spawn normal enemy targeting tower" << std::endl;
        }
    );

    // Spawn blitz (fast)
    tree.registerAction(
        "spawn_blitz_tower",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::BLITZ;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::TOWER;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 1;
            std::cout << "[Action] Spawn blitz enemy targeting tower" << std::endl;
        }
    );

    tree.registerAction(
        "spawn_blitz_hive",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::BLITZ;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::HIVE;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 1;
            std::cout << "[Action] Spawn blitz enemy targeting hive" << std::endl;
        }
    );

    // Spawn tank (slow but tough)
    tree.registerAction(
        "spawn_tank_tower",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::TANK;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::TOWER;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 2; // Tanks cost more
            std::cout << "[Action] Spawn tank enemy targeting tower" << std::endl;
        }
    );

    tree.registerAction(
        "spawn_tank_hive",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::TANK;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::HIVE;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 2;
            std::cout << "[Action] Spawn tank enemy targeting hive" << std::endl;
        }
    );

    tree.registerAction(
        "spawn_volitant_hive",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::VOLITANT;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.targetFlag  = TargetFlag::HIVE;
            ctx.actionResult.shouldSpawn = true;
            ctx.actionResult.spawnCost   = 2;
            std::cout << "[Action] Spawn volitant enemy targeting hive" << std::endl;
        }
    );

    // No spawn action
    tree.registerAction(
        "no_spawn",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.shouldSpawn = false;
            std::cout << "[Action] No spawn" << std::endl;
        }
    );
}

// -------------------------------------------------------------------------------------------------------
// Pre-built decision trees
// REQUIRED FOR NOW AS NO PARSER FOR JSON (TODO)
// there are three:
// - default (implemented when I was tryna make sure this was working)
// - advanced (implemented when I was tryna make sure the added stuff was working)
// - complex (implmented after I was sure that all stuff was working (^) and could therefore afford to build an
// integrated tree) TODO

DecisionTree createDefaultTree()
{
    DecisionTree tree;

    // Register all conditions and actions (SAME NAMESPACE)
    registerDefaultConditions(tree);
    registerDefaultActions(tree);

    // Build a simple tree:
    // - Check if enough spawn points
    // - If wave < 3: spawn normal enemies
    // - If wave >= 3 and < 7: mix of normal and blitz
    // - If wave >= 7: mix of all types with more tanks
    // Depth: 4; checks per traversal: 2; action (always, by defintion): 1

    // ---
    // QUITE LITERALLY DOES WHAT YOU EXPECT IT TO (see above para).
    // POINTS OF NOTE:
    // - manual creation of nodes then adding to tree
    // - manual setting of children (trueChild and falseChild)
    // - manual setting of args (threshold values; "magic numbers" here)

    TreeNode root("root", NodeType::Condition, "spawn_points_gte");
    // ON std::make_shared (notes for M)
    // JsonValue::set() expects std::shared_ptr<JsonValue> because the JsonValue class is designed
    // to support a tree-like structure (JSON objects/arrays) where values are shared/referenced.
    // make_shared creates a shared_ptr thereby ensuring and allowinf that same argument values are shared b/w nodes if
    // needed has reference counting in built finally, is extensible i.e., can be shared (as stated above) and is
    // accounting for a scenario I envisioned with multiple nodes sharing same config (fps considerations)
    root.args.set("value", std::make_shared<JsonValue>(1));
    root.trueChild  = "check_wave_early";
    root.falseChild = "no_spawn_action";

    TreeNode noSpawn("no_spawn_action", NodeType::Action, "no_spawn");

    TreeNode checkEarly("check_wave_early", NodeType::Condition, "wave_lt");
    checkEarly.args.set("value", std::make_shared<JsonValue>(3));
    checkEarly.trueChild  = "check_tower_count_early";
    checkEarly.falseChild = "check_wave_mid";

    TreeNode checkTowerEarly("check_tower_count_early", NodeType::Condition, "tower_count_gt");
    checkTowerEarly.args.set("value", std::make_shared<JsonValue>(0));
    checkTowerEarly.trueChild  = "spawn_normal_tower_action";
    checkTowerEarly.falseChild = "spawn_normal_hive_action";

    TreeNode checkMid("check_wave_mid", NodeType::Condition, "wave_lt");
    checkMid.args.set("value", std::make_shared<JsonValue>(7));
    checkMid.trueChild  = "check_random_mid";
    checkMid.falseChild = "check_random_late";

    // threshold values are self-contained iirc
    TreeNode checkRandomMid("check_random_mid", NodeType::Condition, "random_50");
    checkRandomMid.trueChild  = "spawn_blitz_tower_action";
    checkRandomMid.falseChild = "spawn_normal_tower_action";

    TreeNode checkRandomLate("check_random_late", NodeType::Condition, "random_50");
    checkRandomLate.trueChild  = "spawn_tank_tower_action";
    checkRandomLate.falseChild = "check_random_late2";

    TreeNode checkRandomLate2("check_random_late2", NodeType::Condition, "random_50");
    checkRandomLate2.trueChild  = "spawn_blitz_tower_action";
    checkRandomLate2.falseChild = "spawn_normal_tower_action";

    // Action nodes
    // action (leaf) nodes have no children
    TreeNode spawnNormalTower("spawn_normal_tower_action", NodeType::Action, "spawn_normal_tower");
    TreeNode spawnNormalHive("spawn_normal_hive_action", NodeType::Action, "spawn_normal_hive");
    TreeNode spawnBlitzTower("spawn_blitz_tower_action", NodeType::Action, "spawn_blitz_tower");
    TreeNode spawnTankTower("spawn_tank_tower_action", NodeType::Action, "spawn_tank_tower");

    // Add all nodes to tree
    tree.setRoot("root");
    tree.addNode(root);
    tree.addNode(noSpawn);
    tree.addNode(checkEarly);
    tree.addNode(checkTowerEarly);
    tree.addNode(checkMid);
    tree.addNode(checkRandomMid);
    tree.addNode(checkRandomLate);
    tree.addNode(checkRandomLate2);
    tree.addNode(spawnNormalTower);
    tree.addNode(spawnNormalHive);
    tree.addNode(spawnBlitzTower);
    tree.addNode(spawnTankTower);
    // ---

    std::cout << "[DecisionTree] Default tree created with " << 12 << " nodes" << std::endl;
    tree.printTree();

    return tree;
}

// extend above comments to understand this (if you can't)
DecisionTree createAdvancedTree()
{
    DecisionTree tree;

    registerDefaultConditions(tree);
    registerDefaultActions(tree);

    // More complex tree that considers hive HP and enemy count

    TreeNode root("root", NodeType::Condition, "spawn_points_gte");
    root.args.set("value", std::make_shared<JsonValue>(1));
    root.trueChild  = "check_hive_hp";
    root.falseChild = "no_spawn_action";

    TreeNode noSpawn("no_spawn_action", NodeType::Action, "no_spawn");

    TreeNode checkHiveHP("check_hive_hp", NodeType::Condition, "hive_hp_percent_lt");
    checkHiveHP.args.set("value", std::make_shared<JsonValue>(0.5));
    checkHiveHP.trueChild  = "check_enemies_alive_panic";
    checkHiveHP.falseChild = "check_wave_stage";

    TreeNode checkEnemiesPanic("check_enemies_alive_panic", NodeType::Condition, "enemies_alive_lt");
    checkEnemiesPanic.args.set("value", std::make_shared<JsonValue>(3));
    checkEnemiesPanic.trueChild  = "spawn_blitz_hive_action"; // Rush hive
    checkEnemiesPanic.falseChild = "no_spawn_action";         // Too many already; don't spawn

    TreeNode checkWaveStage("check_wave_stage", NodeType::Condition, "early_game");
    checkWaveStage.trueChild  = "spawn_normal_tower_action";
    checkWaveStage.falseChild = "check_late_game";

    TreeNode checkLateGame("check_late_game", NodeType::Condition, "late_game");
    checkLateGame.trueChild  = "spawn_tank_tower_action";
    checkLateGame.falseChild = "spawn_blitz_tower_action";

    // Action nodes
    TreeNode spawnNormalTower("spawn_normal_tower_action", NodeType::Action, "spawn_normal_tower");
    TreeNode spawnBlitzTower("spawn_blitz_tower_action", NodeType::Action, "spawn_blitz_tower");
    TreeNode spawnBlitzHive("spawn_blitz_hive_action", NodeType::Action, "spawn_blitz_hive");
    TreeNode spawnTankTower("spawn_tank_tower_action", NodeType::Action, "spawn_tank_tower");

    tree.setRoot("root");
    tree.addNode(root);
    tree.addNode(noSpawn);
    tree.addNode(checkHiveHP);
    tree.addNode(checkEnemiesPanic);
    tree.addNode(checkWaveStage);
    tree.addNode(checkLateGame);
    tree.addNode(spawnNormalTower);
    tree.addNode(spawnBlitzTower);
    tree.addNode(spawnBlitzHive);
    tree.addNode(spawnTankTower);

    std::cout << "[DecisionTree] Advanced tree created" << std::endl;
    tree.printTree();

    return tree;
}

// extend above comments to understand this (if you can't)
DecisionTree createComplexTree()
{
    DecisionTree tree;

    // Register all conditions and actions
    registerDefaultConditions(tree);
    registerDefaultActions(tree);

    // COMPLEX TREE WITH STRATEGIC DEPTH
    // Max depth: 7 nodes from root to leaf
    // Wave thresholds: 2, 4, 6
    // Varied enemies: normal, blitz, tank
    // Varied targets: hive, tower
    // Multiple strategic conditions

    // DEPTH 1: Root - check spawn points
    TreeNode root("root", NodeType::Condition, "spawn_points_gte");
    root.args.set("value", std::make_shared<JsonValue>(1));
    root.trueChild  = "check_wave_2";
    root.falseChild = "no_spawn_action";

    TreeNode noSpawn("no_spawn_action", NodeType::Action, "no_spawn");

    // DEPTH 2: Wave stage branching (waves 2, 4, 6)
    TreeNode checkWave2("check_wave_2", NodeType::Condition, "wave_lt");
    checkWave2.args.set("value", std::make_shared<JsonValue>(2));
    checkWave2.trueChild  = "very_early_tower_check"; // Wave 0-1
    checkWave2.falseChild = "check_wave_4";

    TreeNode checkWave4("check_wave_4", NodeType::Condition, "wave_lt");
    checkWave4.args.set("value", std::make_shared<JsonValue>(4));
    checkWave4.trueChild  = "early_hive_hp_check"; // Wave 2-3
    checkWave4.falseChild = "check_wave_6";

    TreeNode checkWave6("check_wave_6", NodeType::Condition, "wave_lt");
    checkWave6.args.set("value", std::make_shared<JsonValue>(6));
    checkWave6.trueChild  = "mid_game_tower_density"; // Wave 4-5
    checkWave6.falseChild = "late_game_aggressive";   // Wave 6+

    // // DEPTH 3: Very early game (wave 0-1) - cautious approach
    // TreeNode veryEarlyTowerCheck("very_early_tower_check", NodeType::Condition, "tower_count_gt");
    // veryEarlyTowerCheck.args.set("value", std::make_shared<JsonValue>(1));
    // veryEarlyTowerCheck.trueChild  = "very_early_random";
    // veryEarlyTowerCheck.falseChild = "spawn_normal_hive_action"; // No towers, go for hive

    // the above just swapped with volitant for testing TODO: update when finally balancing
    TreeNode veryEarlyTowerCheck("very_early_tower_check", NodeType::Condition, "tower_count_gt");
    veryEarlyTowerCheck.args.set("value", std::make_shared<JsonValue>(1));
    veryEarlyTowerCheck.trueChild  = "spawn_volitant_hive_action";
    veryEarlyTowerCheck.falseChild = "spawn_volitant_hive_action"; // No towers, go for hive

    // DEPTH 4: Very early random split
    TreeNode veryEarlyRandom("very_early_random", NodeType::Condition, "random_50");
    veryEarlyRandom.trueChild  = "spawn_normal_tower_action";
    veryEarlyRandom.falseChild = "spawn_blitz_tower_action";

    // DEPTH 3: Early game (wave 2-3) - check hive HP for strategy
    TreeNode earlyHiveHPCheck("early_hive_hp_check", NodeType::Condition, "hive_hp_percent_lt");
    earlyHiveHPCheck.args.set("value", std::make_shared<JsonValue>(0.7));
    earlyHiveHPCheck.trueChild  = "early_aggressive_time_check"; // Hive weak, press advantage
    earlyHiveHPCheck.falseChild = "early_defensive_tower_check"; // Hive healthy, slow pressure

    // DEPTH 4: Early aggressive path - check time since last spawn
    TreeNode earlyAggressiveTimeCheck("early_aggressive_time_check", NodeType::Condition, "time_since_spawn_gt");
    earlyAggressiveTimeCheck.args.set("value", std::make_shared<JsonValue>(1.0));
    earlyAggressiveTimeCheck.trueChild  = "early_aggressive_random";
    earlyAggressiveTimeCheck.falseChild = "no_spawn_action"; // Too soon, wait

    // DEPTH 5: Early aggressive random
    TreeNode earlyAggressiveRandom("early_aggressive_random", NodeType::Condition, "random_50");
    earlyAggressiveRandom.trueChild  = "spawn_blitz_hive_action"; // Rush weak hive
    earlyAggressiveRandom.falseChild = "spawn_normal_hive_action";

    // DEPTH 4: Early defensive path - check tower count
    TreeNode earlyDefensiveTowerCheck("early_defensive_tower_check", NodeType::Condition, "tower_count_gt");
    earlyDefensiveTowerCheck.args.set("value", std::make_shared<JsonValue>(2));
    earlyDefensiveTowerCheck.trueChild  = "early_tower_pressure";
    earlyDefensiveTowerCheck.falseChild = "spawn_normal_hive_action";

    // DEPTH 5: Early tower pressure
    TreeNode earlyTowerPressure("early_tower_pressure", NodeType::Condition, "random_50");
    earlyTowerPressure.trueChild  = "spawn_normal_tower_action";
    earlyTowerPressure.falseChild = "spawn_blitz_tower_action";

    // DEPTH 3: Mid game (wave 4-5) - tower density strategy
    TreeNode midGameTowerDensity("mid_game_tower_density", NodeType::Condition, "tower_count_gt");
    midGameTowerDensity.args.set("value", std::make_shared<JsonValue>(3));
    midGameTowerDensity.trueChild  = "mid_high_tower_enemy_check"; // Many towers
    midGameTowerDensity.falseChild = "mid_low_tower_hive_check";   // Few towers

    // DEPTH 4: Mid game with many towers - check enemy count
    TreeNode midHighTowerEnemyCheck("mid_high_tower_enemy_check", NodeType::Condition, "enemies_alive_lt");
    midHighTowerEnemyCheck.args.set("value", std::make_shared<JsonValue>(4));
    midHighTowerEnemyCheck.trueChild  = "mid_tank_spawn_check"; // Few enemies, can spawn tanks
    midHighTowerEnemyCheck.falseChild = "no_spawn_action";      // Too many enemies

    // DEPTH 5: Mid game tank spawn decision
    TreeNode midTankSpawnCheck("mid_tank_spawn_check", NodeType::Condition, "spawn_points_gte");
    midTankSpawnCheck.args.set("value", std::make_shared<JsonValue>(2));
    midTankSpawnCheck.trueChild  = "mid_tank_random";
    midTankSpawnCheck.falseChild = "spawn_blitz_tower_action"; // Not enough for tank

    // DEPTH 6: Mid tank random
    TreeNode midTankRandom("mid_tank_random", NodeType::Condition, "random_50");
    midTankRandom.trueChild  = "spawn_tank_tower_action";
    midTankRandom.falseChild = "spawn_tank_hive_action";

    // DEPTH 4: Mid game with few towers - check hive HP
    TreeNode midLowTowerHiveCheck("mid_low_tower_hive_check", NodeType::Condition, "hive_hp_percent_lt");
    midLowTowerHiveCheck.args.set("value", std::make_shared<JsonValue>(0.5));
    midLowTowerHiveCheck.trueChild  = "mid_rush_time_check";
    midLowTowerHiveCheck.falseChild = "mid_balanced_random";

    // DEPTH 5: Mid rush timing check
    TreeNode midRushTimeCheck("mid_rush_time_check", NodeType::Condition, "time_since_wave_start_gt");
    midRushTimeCheck.args.set("value", std::make_shared<JsonValue>(3.0));
    midRushTimeCheck.trueChild  = "mid_all_out_rush";
    midRushTimeCheck.falseChild = "mid_rush_variety"; // Changed from direct blitz spawn

    // DEPTH 6: All out rush - mix everything
    TreeNode midAllOutRush("mid_all_out_rush", NodeType::Condition, "random_50");
    midAllOutRush.trueChild  = "spawn_tank_hive_action"; // Changed to tank for variety
    midAllOutRush.falseChild = "spawn_normal_hive_action";

    // DEPTH 6: Mid rush variety (new node for early rush timing)
    TreeNode midRushVariety("mid_rush_variety", NodeType::Condition, "random_50");
    midRushVariety.trueChild  = "spawn_blitz_hive_action";
    midRushVariety.falseChild = "spawn_normal_hive_action";

    // DEPTH 5: Mid balanced random
    TreeNode midBalancedRandom("mid_balanced_random", NodeType::Condition, "random_50");
    midBalancedRandom.trueChild  = "spawn_normal_tower_action";
    midBalancedRandom.falseChild = "spawn_normal_hive_action";

    // DEPTH 3: Late game (wave 6+) - aggressive multi-layered strategy
    TreeNode lateGameAggressive("late_game_aggressive", NodeType::Condition, "hive_hp_percent_lt");
    lateGameAggressive.args.set("value", std::make_shared<JsonValue>(0.4));
    lateGameAggressive.trueChild  = "late_finish_enemy_check"; // Hive critical
    lateGameAggressive.falseChild = "late_grind_tower_check";  // Hive still strong

    // DEPTH 4: Late game finish - check enemy count for final push
    TreeNode lateFinishEnemyCheck("late_finish_enemy_check", NodeType::Condition, "enemies_alive_lt");
    lateFinishEnemyCheck.args.set("value", std::make_shared<JsonValue>(3));
    lateFinishEnemyCheck.trueChild  = "late_final_push_spawn_check";
    lateFinishEnemyCheck.falseChild = "no_spawn_action"; // Wait for enemies to clear

    // DEPTH 5: Final push spawn check
    TreeNode lateFinalPushSpawnCheck("late_final_push_spawn_check", NodeType::Condition, "spawn_points_gte");
    lateFinalPushSpawnCheck.args.set("value", std::make_shared<JsonValue>(2));
    lateFinalPushSpawnCheck.trueChild  = "late_final_push_random";
    lateFinalPushSpawnCheck.falseChild = "late_final_push_variety"; // Changed for variety

    // DEPTH 6: Final push random - all hive focus with variety
    TreeNode lateFinalPushRandom("late_final_push_random", NodeType::Condition, "random_50");
    lateFinalPushRandom.trueChild  = "spawn_tank_hive_action";
    lateFinalPushRandom.falseChild = "late_final_push_choice"; // Changed to add normal option

    // DEPTH 7: Final push choice between blitz and normal
    TreeNode lateFinalPushChoice("late_final_push_choice", NodeType::Condition, "random_50");
    lateFinalPushChoice.trueChild  = "spawn_blitz_hive_action";
    lateFinalPushChoice.falseChild = "spawn_normal_hive_action";

    // DEPTH 6: Final push variety for low spawn points
    TreeNode lateFinalPushVariety("late_final_push_variety", NodeType::Condition, "random_50");
    lateFinalPushVariety.trueChild  = "spawn_blitz_hive_action";
    lateFinalPushVariety.falseChild = "spawn_normal_hive_action";

    // DEPTH 4: Late game grind - check tower count
    TreeNode lateGrindTowerCheck("late_grind_tower_check", NodeType::Condition, "tower_count_gt");
    lateGrindTowerCheck.args.set("value", std::make_shared<JsonValue>(4));
    lateGrindTowerCheck.trueChild  = "late_heavy_pressure_time";  // Many towers, heavy units
    lateGrindTowerCheck.falseChild = "late_mixed_assault_random"; // Balanced approach

    // DEPTH 5: Late heavy pressure timing
    TreeNode lateHeavyPressureTime("late_heavy_pressure_time", NodeType::Condition, "time_since_spawn_gt");
    lateHeavyPressureTime.args.set("value", std::make_shared<JsonValue>(1.5));
    lateHeavyPressureTime.trueChild  = "late_heavy_spawn_check";
    lateHeavyPressureTime.falseChild = "no_spawn_action";

    // DEPTH 6: Late heavy spawn cost check
    TreeNode lateHeavySpawnCheck("late_heavy_spawn_check", NodeType::Condition, "spawn_points_gte");
    lateHeavySpawnCheck.args.set("value", std::make_shared<JsonValue>(2));
    lateHeavySpawnCheck.trueChild  = "spawn_tank_tower_action"; // Tanks against towers
    lateHeavySpawnCheck.falseChild = "spawn_normal_tower_action";

    // DEPTH 5: Late mixed assault - first split
    TreeNode lateMixedAssaultRandom("late_mixed_assault_random", NodeType::Condition, "random_50");
    lateMixedAssaultRandom.trueChild  = "late_mixed_choice";
    lateMixedAssaultRandom.falseChild = "late_mixed_alternate"; // Changed for more variety

    // DEPTH 6: Late mixed choice - tanks and normal
    TreeNode lateMixedChoice("late_mixed_choice", NodeType::Condition, "random_50");
    lateMixedChoice.trueChild  = "spawn_tank_tower_action";
    lateMixedChoice.falseChild = "spawn_normal_hive_action";

    // DEPTH 6: Late mixed alternate - blitz and normal
    TreeNode lateMixedAlternate("late_mixed_alternate", NodeType::Condition, "random_50");
    lateMixedAlternate.trueChild  = "spawn_blitz_tower_action";
    lateMixedAlternate.falseChild = "spawn_normal_tower_action";

    // ACTION (leaf) NODES (all at depth 7 or less)
    TreeNode spawnNormalTower("spawn_normal_tower_action", NodeType::Action, "spawn_normal_tower");
    TreeNode spawnNormalHive("spawn_normal_hive_action", NodeType::Action, "spawn_normal_hive");
    TreeNode spawnBlitzTower("spawn_blitz_tower_action", NodeType::Action, "spawn_blitz_tower");
    TreeNode spawnBlitzHive("spawn_blitz_hive_action", NodeType::Action, "spawn_blitz_hive");
    TreeNode spawnTankTower("spawn_tank_tower_action", NodeType::Action, "spawn_tank_tower");
    TreeNode spawnTankHive("spawn_tank_hive_action", NodeType::Action, "spawn_tank_hive");
    TreeNode spawnVolitantHive("spawn_volitant_hive_action", NodeType::Action, "spawn_volitant_hive");

    // Add all nodes to tree
    tree.setRoot("root");
    tree.addNode(root);
    tree.addNode(noSpawn);

    // Wave branching
    tree.addNode(checkWave2);
    tree.addNode(checkWave4);
    tree.addNode(checkWave6);

    // Very early game branch
    tree.addNode(veryEarlyTowerCheck);
    tree.addNode(veryEarlyRandom);

    // Early game branch
    tree.addNode(earlyHiveHPCheck);
    tree.addNode(earlyAggressiveTimeCheck);
    tree.addNode(earlyAggressiveRandom);
    tree.addNode(earlyDefensiveTowerCheck);
    tree.addNode(earlyTowerPressure);

    // Mid game branch
    tree.addNode(midGameTowerDensity);
    tree.addNode(midHighTowerEnemyCheck);
    tree.addNode(midTankSpawnCheck);
    tree.addNode(midTankRandom);
    tree.addNode(midLowTowerHiveCheck);
    tree.addNode(midRushTimeCheck);
    tree.addNode(midAllOutRush);
    tree.addNode(midRushVariety); // NEW: variety node
    tree.addNode(midBalancedRandom);

    // Late game branch
    tree.addNode(lateGameAggressive);
    tree.addNode(lateFinishEnemyCheck);
    tree.addNode(lateFinalPushSpawnCheck);
    tree.addNode(lateFinalPushRandom);
    tree.addNode(lateFinalPushChoice);  // NEW: final push choice
    tree.addNode(lateFinalPushVariety); // NEW: final push variety
    tree.addNode(lateGrindTowerCheck);
    tree.addNode(lateHeavyPressureTime);
    tree.addNode(lateHeavySpawnCheck);
    tree.addNode(lateMixedAssaultRandom);
    tree.addNode(lateMixedChoice);
    tree.addNode(lateMixedAlternate); // NEW: mixed alternate

    // Action nodes
    tree.addNode(spawnNormalTower);
    tree.addNode(spawnNormalHive);
    tree.addNode(spawnBlitzTower);
    tree.addNode(spawnBlitzHive);
    tree.addNode(spawnTankTower);
    tree.addNode(spawnTankHive);
    tree.addNode(spawnVolitantHive);

    return tree;
}

// -------------------------------------------------------------------------------------------------------
// Wave-based decision tree with randomized spawning inside action nodes
// This tree uses ONLY wave number to determine spawning logic
// Randomization happens INSIDE the action nodes
// Spawning Logic by Round:
// Rounds <=2: Spawns only NORMAL enemies
// Rounds >2 & <=3: Spawns NORMAL or TANK (50% each)
// Rounds >3 & <=5: Spawns NORMAL, TANK, or BLITZ (33.3% each)
// Rounds >5: Spawns NORMAL, TANK, BLITZ, or VOLITANT (25% each)
// All enemies have spawn cost = 1
// Target (HIVE or TOWER) is randomized with 50% probability for each
DecisionTree createWaveBasedTree()
{
    DecisionTree tree;

    // Register default conditions
    registerDefaultConditions(tree);

    // Register new randomized action functions
    // These actions select enemy type randomly based on probabilities

    // Action for rounds <=2: spawn only NORMAL
    tree.registerAction(
        "spawn_wave_early",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.enemyType   = EnemyType::NORMAL;
            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.spawnCost   = 1;
            ctx.actionResult.shouldSpawn = true;

            // Randomize target: 50% HIVE, 50% TOWER
            ctx.actionResult.targetFlag = ((rand() % 100) < 50) ? TargetFlag::HIVE : TargetFlag::TOWER;

            // std::cout << "[Action] Wave-based spawn: NORMAL (rounds <=2) targeting "
            //          << (ctx.actionResult.targetFlag == TargetFlag::HIVE ? "HIVE" : "TOWER") << std::endl;
        }
    );

    // Action for rounds >2 & <=3: spawn NORMAL or Tank with 0.5 probability each
    tree.registerAction(
        "spawn_wave_early_mid",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            float randValue = (rand() % 100) / 100.0f;

            if (randValue < 0.5f)
            {
                ctx.actionResult.enemyType = EnemyType::NORMAL;
                // std::cout << "[Action] Wave-based spawn: NORMAL (rounds 2-3)";
            }
            else
            {
                ctx.actionResult.enemyType = EnemyType::TANK;
                // std::cout << "[Action] Wave-based spawn: TANK (rounds 2-3)";
            }

            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.spawnCost   = 1;
            ctx.actionResult.shouldSpawn = true;

            // Randomize target: 50% HIVE, 50% TOWER
            ctx.actionResult.targetFlag = ((rand() % 100) < 50) ? TargetFlag::HIVE : TargetFlag::TOWER;

            // std::cout << " targeting " << (ctx.actionResult.targetFlag == TargetFlag::HIVE ? "HIVE" : "TOWER") <<
            // std::endl;
        }
    );

    // Action for rounds >3 & <=5: spawn NORMAL, Tank, or Blitz with 0.33 probability each
    tree.registerAction(
        "spawn_wave_mid",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            float randValue = (rand() % 100) / 100.0f;

            if (randValue < 0.33f)
            {
                ctx.actionResult.enemyType = EnemyType::NORMAL;
                // std::cout << "[Action] Wave-based spawn: NORMAL (rounds 3-5)";
            }
            else if (randValue < 0.66f)
            {
                ctx.actionResult.enemyType = EnemyType::TANK;
                // std::cout << "[Action] Wave-based spawn: TANK (rounds 3-5)";
            }
            else
            {
                ctx.actionResult.enemyType = EnemyType::BLITZ;
                // std::cout << "[Action] Wave-based spawn: BLITZ (rounds 3-5)";
            }

            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.spawnCost   = 1;
            ctx.actionResult.shouldSpawn = true;

            // Randomize target: 50% HIVE, 50% TOWER
            ctx.actionResult.targetFlag = ((rand() % 100) < 50) ? TargetFlag::HIVE : TargetFlag::TOWER;

            // std::cout << " targeting " << (ctx.actionResult.targetFlag == TargetFlag::HIVE ? "HIVE" : "TOWER") <<
            // std::endl;
        }
    );

    // Action for rounds >5: spawn NORMAL, Tank, Blitz, or Volitant with 0.25 probability each
    tree.registerAction(
        "spawn_wave_late",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            float randValue = (rand() % 100) / 100.0f;

            if (randValue < 0.25f)
            {
                ctx.actionResult.enemyType = EnemyType::NORMAL;
                // std::cout << "[Action] Wave-based spawn: NORMAL (rounds >5)";
            }
            else if (randValue < 0.50f)
            {
                ctx.actionResult.enemyType = EnemyType::TANK;
                // std::cout << "[Action] Wave-based spawn: TANK (rounds >5)";
            }
            else if (randValue < 0.75f)
            {
                ctx.actionResult.enemyType = EnemyType::BLITZ;
                // std::cout << "[Action] Wave-based spawn: BLITZ (rounds >5)";
            }
            else
            {
                ctx.actionResult.enemyType = EnemyType::VOLITANT;
                // std::cout << "[Action] Wave-based spawn: VOLITANT (rounds >5)";
            }

            ctx.actionResult.spawnType   = SpawnType::NORMAL;
            ctx.actionResult.spawnCost   = 1;
            ctx.actionResult.shouldSpawn = true;

            // Randomize target: 50% HIVE, 50% TOWER
            ctx.actionResult.targetFlag = ((rand() % 100) < 50) ? TargetFlag::HIVE : TargetFlag::TOWER;

            // std::cout << " targeting " << (ctx.actionResult.targetFlag == TargetFlag::HIVE ? "HIVE" : "TOWER") <<
            // std::endl;
        }
    );

    // Re-register the no_spawn action (already defined in registerDefaultAction, however)
    tree.registerAction(
        "no_spawn",
        [](SpawnContext& ctx, const JsonValue& args)
        {
            ctx.actionResult.shouldSpawn = false;
            std::cout << "[Action] No spawn" << std::endl;
        }
    );

    // Build the tree structure
    // Root: check if spawn points available
    TreeNode root("root", NodeType::Condition, "spawn_points_gte");
    root.args.set("value", std::make_shared<JsonValue>(1));
    root.trueChild  = "check_wave_2";
    root.falseChild = "no_spawn_action";

    TreeNode noSpawn("no_spawn_action", NodeType::Action, "no_spawn");

    // Check if wave <= 2
    TreeNode checkWave2("check_wave_2", NodeType::Condition, "wave_lt");
    checkWave2.args.set("value", std::make_shared<JsonValue>(3)); // wave < 3 means wave <= 2
    checkWave2.trueChild  = "spawn_early_action";
    checkWave2.falseChild = "check_wave_3";

    // Check if wave <= 3
    TreeNode checkWave3("check_wave_3", NodeType::Condition, "wave_lt");
    checkWave3.args.set("value", std::make_shared<JsonValue>(4)); // wave < 4 means wave <= 3
    checkWave3.trueChild  = "spawn_early_mid_action";
    checkWave3.falseChild = "check_wave_5";

    // Check if wave <= 5
    TreeNode checkWave5("check_wave_5", NodeType::Condition, "wave_lt");
    checkWave5.args.set("value", std::make_shared<JsonValue>(6)); // wave < 6 means wave <= 5
    checkWave5.trueChild  = "spawn_mid_action";
    checkWave5.falseChild = "spawn_late_action";

    // Action nodes
    TreeNode spawnEarly("spawn_early_action", NodeType::Action, "spawn_wave_early");
    TreeNode spawnEarlyMid("spawn_early_mid_action", NodeType::Action, "spawn_wave_early_mid");
    TreeNode spawnMid("spawn_mid_action", NodeType::Action, "spawn_wave_mid");
    TreeNode spawnLate("spawn_late_action", NodeType::Action, "spawn_wave_late");

    // Add all nodes to tree
    tree.setRoot("root");
    tree.addNode(root);
    tree.addNode(noSpawn);
    tree.addNode(checkWave2);
    tree.addNode(checkWave3);
    tree.addNode(checkWave5);
    tree.addNode(spawnEarly);
    tree.addNode(spawnEarlyMid);
    tree.addNode(spawnMid);
    tree.addNode(spawnLate);

    // std::cout << "[DecisionTree] Wave-based tree created with 9 nodes" << std::endl;
    tree.printTree();

    return tree;
}
} // namespace DecisionTreeBuilder
