#pragma once
#include <chrono>
#include <entt/entt.hpp>
#include "entt/entity/fwd.hpp"
#include "components.hpp"
#include "system.hpp"
#include "spawn_decision_tree.hpp"

class SpawnSystem;

class WaveSystem : System
{
private:
    entt::entity m_entity;
    Wave const*  m_wave;
    SpawnSystem& m_spawner;

    int flag; // temp flag for enemy toggling.

    const unsigned int kOriginalSpawnTotal = 2;

    // Decision tree for spawn logic
    DecisionTree m_decisionTree;
    float        m_timeSinceLastSpawn = 0.0f;
    float        m_timeSinceWaveStart = 0.0f;
    float m_decisionTreeTickRate = 0.5f; // Run tree every 0.5 seconds (arbitrary value chosen for fps considerations)
    float m_decisionTreeTimer    = 0.0f; // keep track of time since last tree evaluation

    void updateInactive(float dt);
    void updateNewRound(float dt);
    void updatePrep(float dt);
    void updateCombat(float dt);
    void updateReward(float dt);

    void onEnemyKilled(entt::registry& r, entt::entity e);
    void onEnemySpawned(entt::registry& r, entt::entity e);

    // Build spawn context from current game state (so data is ALWAYS current; please ask me (M) if you're confused
    // about this part)
    SpawnContext buildSpawnContext();

    // Execute spawn action from decision tree result
    void executeSpawnAction(const SpawnContext& context);

    // Set boss to use boundary-hugging movement
    void setBossBoundaryPath(entt::entity boss, Position& position, PathfindingAStar& pathfinding);

    // one time spawn fifty enemy flag
    bool oneTimeSpawnFifty = true;

    // Track if boss has been spawned this wave (for wave 2 TODO: update when finalising)
    bool m_bossSpawnedThisWave = false;

public:
    void update(float dt);
    WaveSystem(entt::registry& r, GameGrid& gg, SpawnSystem& spawner);
    ~WaveSystem();

    // call this before we start our waves
    // Should be called after the tutorial, if tutorial is run -- otherwise start of game
    inline void startWaves()
    {
        registry.patch<Wave>(
            m_entity,
            [](Wave& w)
            {
                w.state     = WaveState_Prep;
                w.prepTimer = std::chrono::duration<float>::zero();
            }
        );
    };
};
