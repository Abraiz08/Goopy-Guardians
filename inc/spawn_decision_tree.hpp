#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <memory>
#include <glm/glm.hpp>
#include <entt/entt.hpp>

// Forward declarations
class SpawnSystem;
enum class EnemyType;
enum class SpawnType;
enum class TargetFlag;

// SpawnContext: Contains all game state information for decision making (Sense)
// Used by the decision tree throughout traverasal process to make decisions (Think) and execute actions (Act)
// Reloaded dynamically during runtime for each traversal.
struct SpawnContext
{
    // Wave information
    unsigned int waveNumber = 0;

    // Health information (Hive); May be used to increase difficulty via spawning select enemies and setting their
    // target flags
    int   hiveCurrentHP = 0;
    int   hiveMaxHP     = 0;
    float hiveHPPercent = 0.0f;

    // Tower information
    int   towerCount      = 0;
    float averageTowerDPS = 0.0f; // May be redundant; Is a place holder for tower density mechanic TODO (M3)

    // Timing information
    float timeSinceLastSpawn = 0.0f;
    float timeSinceWaveStart = 0.0f;

    // Enemy information
    int enemiesAlive         = 0;
    int enemiesSpawned       = 0;
    int spawnPointsAvailable = 0; // constraint

    // Player information (optional mechanic: e.g. recalibrate spawn locs to certain edges? Unlikely for M2)
    glm::vec2 playerPosition = glm::vec2(0.0f);

    // Reference to game systems for executing actions
    SpawnSystem&    spawnSystem;
    entt::registry& registry;

    // Constructor to initialize references (for references (non-pointers))
    SpawnContext(SpawnSystem& spawn, entt::registry& reg)
        : spawnSystem(spawn)
        , registry(reg)
    {
    }

    // Action results (filled by action/leaf nodes)
    // TODO: EXTEND further to POSSIBLY multiply enemyStats
    struct SpawnAction
    {
        EnemyType  enemyType;
        SpawnType  spawnType;
        TargetFlag targetFlag;
        bool       shouldSpawn = false;
        int        spawnCost   = 1; // How many spawn points this costs; tied to spawnPointsAvailable; TODO: refactor as
                                    // necessary for game balance
    };

    SpawnAction actionResult;
};

// -----------------------------------------------------------------
// JSON STUFF FOR LOADING DECISION TREE FROM JSON FILE;
//      JSON FUNCTIONALITY NOT CURRENTLY IMPLEMENTED AS PARSER WAS DETERMINED NOT TO BE REQUIRED FOR M2
//      KEPT AS MAY BE NEEDED FOR M3/M4; IF NOT THEN DELETE AND REFACTOR CODE TO RUN WITHOUT (HIGHLY UNLIKELY AS FUTURE
//      ITERATIONS MIGHT WANT TO CHANGE LOGIC)

// JsonValue: JSON-like structure for configuration
// Was added to allow "scripting."
// TODO: add parser
class JsonValue
{
public:
    enum class Type
    {
        Null,
        String,
        Number,
        Bool,
        Object,
        Array,
    };

private:
    Type                                                        typeJSON = Type::Null;
    std::string                                                 stringValueJSON;
    double                                                      numberValueJSON = 0.0;
    bool                                                        boolValueJSON   = false;
    std::unordered_map<std::string, std::shared_ptr<JsonValue>> objectValueJSON;
    std::vector<std::shared_ptr<JsonValue>>                     arrayValueJSON;

public:
    JsonValue() = default;

    // prevent implicit forced conversions; included to prevent unexpected behavior
    explicit JsonValue(const std::string& s)
        : typeJSON(Type::String)
        , stringValueJSON(s)
    {
    }

    explicit JsonValue(double n)
        : typeJSON(Type::Number)
        , numberValueJSON(n)
    {
    }

    explicit JsonValue(int n)
        : typeJSON(Type::Number)
        , numberValueJSON(static_cast<double>(n))
    {
    }

    explicit JsonValue(bool b)
        : typeJSON(Type::Bool)
        , boolValueJSON(b)
    {
    }

    Type getType() const { return typeJSON; }

    // -----------------------------------------------------------------
    // Boilerplate Getters with default values
    std::string asString(const std::string& defaultVal = "") const
    {
        return typeJSON == Type::String ? stringValueJSON : defaultVal;
    }

    double asNumber(double defaultVal = 0.0) const { return typeJSON == Type::Number ? numberValueJSON : defaultVal; }

    int asInt(int defaultVal = 0) const
    {
        return typeJSON == Type::Number ? static_cast<int>(numberValueJSON) : defaultVal;
    }

    bool asBool(bool defaultVal = false) const { return typeJSON == Type::Bool ? boolValueJSON : defaultVal; }

    // Object access
    void set(const std::string& key, std::shared_ptr<JsonValue> value)
    {
        typeJSON             = Type::Object;
        objectValueJSON[key] = value;
    }

    std::shared_ptr<JsonValue> get(const std::string& key) const
    {
        auto it = objectValueJSON.find(key);
        return it != objectValueJSON.end() ? it->second : nullptr;
    }

    bool has(const std::string& key) const { return objectValueJSON.find(key) != objectValueJSON.end(); }

    // Convenience methods for common patterns
    std::string value(const std::string& key, const std::string& defaultVal) const
    {
        auto val = get(key);
        return val ? val->asString(defaultVal) : defaultVal;
    }

    int value(const std::string& key, int defaultVal) const
    {
        auto val = get(key);
        return val ? val->asInt(defaultVal) : defaultVal;
    }

    double value(const std::string& key, double defaultVal) const
    {
        auto val = get(key);
        return val ? val->asNumber(defaultVal) : defaultVal;
    }

    bool value(const std::string& key, bool defaultVal) const
    {
        auto val = get(key);
        return val ? val->asBool(defaultVal) : defaultVal;
    }

    // -----------------------------------------------------------------
};

// -----------------------------------------------------------------

// NOTE: FOCUS ON THE TERMINOLOGY LISTED.
// (in actuality:
//   TreeNodes = {ConditionNodes, ActionNodes} = {InternalNodes, LeafNodes}
//  )

// Node types for the decision tree:
// - conditions are internal nodes
// - actions are leaves
enum class NodeType
{
    Condition, // Evaluates a condition, branches to true/false children (internal node or leaf)
    Action,    // Executes an action, terminates traversal
    Count,     // To count the node types
};

// NOTE: don't confuse usage of registry (conditionRegistry, actionRegistry) here with entt::registry; that's for
// components this is for the decision tree TreeNode: Represents a single (condition/action) node in the decision tree
struct TreeNode
{
    std::string id;     // Unique identifier for this node
    NodeType    type;   // Condition or Action
    std::string fnName; // Name of the function to call (lookup in registry)
    JsonValue   args;   // Arguments for the function

    // For condition nodes only
    std::string trueChild;  // ID of node to visit if condition is true
    std::string falseChild; // ID of node to visit if condition is false

    TreeNode() = default;

    TreeNode(const std::string& id, NodeType type, const std::string& fn)
        : id(id)
        , type(type)
        , fnName(fn)
    {
    }
};

// -----------------------------------------------------------------
// Function type definitions for registries
// using type aliases; used for shorthand for registering functions; have a veritable proliferation which tracks given
// you define a function
//                     for EACH condition and action type (not node because the node is just a placeholder for the
//                     cond/action)
using ConditionFn = std::function<bool(const SpawnContext&, const JsonValue&)>;
using ActionFn    = std::function<void(SpawnContext&, const JsonValue&)>;

// -----------------------------------------------------------------
// DecisionTree: tree structure and evaluation
class DecisionTree
{
private:
    std::unordered_map<std::string, TreeNode> nodesJSON; // map str (id) -> node
    std::string                               rootNodeIdJSON;

    // Function registries - mapping function names to actual functions - ties with JSON stuff
    std::unordered_map<std::string, ConditionFn> conditionRegistryJSON;
    std::unordered_map<std::string, ActionFn>    actionRegistryJSON;

public:
    DecisionTree() = default; // no special considerations for construction

    // Tree building
    void setRoot(const std::string& nodeId) { rootNodeIdJSON = nodeId; }

    void addNode(const TreeNode& node) { nodesJSON[node.id] = node; }

    TreeNode* getNode(const std::string& id);

    // Registry management
    void registerCondition(const std::string& name, ConditionFn fn);
    void registerAction(const std::string& name, ActionFn fn);

    // Tree evaluation (traversal)
    void evaluate(SpawnContext& context);

    // Load tree from configuration (manual construction for now, CAN be extended to parse files TODO)
    void buildFromConfig(const std::string& configStr);

    // Debug/utility
    void printTree() const;
    bool isValid() const;

private:
    // sense think act
    void evaluateNode(SpawnContext& context, const std::string& nodeId);
};

// -----------------------------------------------------------------
// Helper functions for building common decision trees
// to see why I used namespace just peek at the cpp
namespace DecisionTreeBuilder
{
// Create a default decision tree for basic wave spawning
DecisionTree createDefaultTree();

// Create an advanced tree with more complex logic
DecisionTree createAdvancedTree();

// Create a complex tree with even more complex logic (varied enemies, varied targets, strategic/quasi-strategic
// conditions)
DecisionTree createComplexTree();

// Create a wave-based tree that uses only wave number for spawning logic
// Randomization happens inside action nodes for enemy type selection
DecisionTree createWaveBasedTree();

// Register all default conditions (wave_lt, hp_percent_lt, tower_count_gt, etc.)
void registerDefaultConditions(DecisionTree& tree);

// Register all default actions (spawn_normal, spawn_tank, spawn_blitz, etc.)
void registerDefaultActions(DecisionTree& tree);
} // namespace DecisionTreeBuilder
