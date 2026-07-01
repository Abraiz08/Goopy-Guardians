#pragma once

#include "alert_system.hpp"
#include "particle_system.hpp"
#include "runtime.hpp"
#include <vector>
#include <stdexcept>
#include <entt/entt.hpp>
#include "entt/entity/fwd.hpp"
#include "game_grid.hpp"
#include "imgui/imgui_system.hpp"
#include "render_system.hpp"
#include "input_system.hpp"
#include "player_movement_system.hpp"
#include "physics_system.hpp"
#include "collision_system.hpp"
#include "projectile_system.hpp"
#include "tower_system.hpp"
#include "enhancer_system.hpp"
#include "build_system.hpp"
#include "spawn_system.hpp"
#include "coordinate_system.hpp"
#include "pathfinding_system.hpp"
#include "enemy_movement_system.hpp"
#include "enemy_cleanup_system.hpp"
#include "player_interaction_system.hpp"
#include "hive_system.hpp"
#include "mineral_system.hpp"
#include "holding_system.hpp"
#include "camera_system.hpp"
#include "ui_system.hpp"
#include "wave_system.hpp"
#include "item_system.hpp"
#include "enemy_manager.hpp"
#include "animation_system.hpp"
#include "freeze_system.hpp"
#include "drop_system.hpp"
#include "audio_system.hpp"
#include "boss_system.hpp"
#include "portal_system.hpp"

class Game : public Runtime
{
public:
    Game(GLFWwindow* window, std::string mapName = "default_map");
    ~Game() = default;
    virtual void tick(double dt) override;
    virtual void render() override;
    virtual void init() override;

    entt::registry registry;
    entt::entity   m_game = entt::null;
    GameGrid       gameGrid;
    AnimationBank  animationBank;
    // Systems
    RenderSystem            renderer;
    ImGuiSystem             imgui;
    InputSystem             inputSystem;
    PlayerMovementSystem    playerMovementSystem;
    PhysicsSystem           physicsSystem;
    TowerSystem             towerSystem;
    EnhancerSystem          enhancerSystem;
    BuildSystem             buildSystem;
    ProjectileSystem        projectileSystem;
    PathfindingSystem       pathfindingSystem;
    SpawnSystem             spawnSystem;
    EnemyMovementSystem     enemyMovementSystem;
    EnemyCleanupSystem      enemyCleanupSystem;
    PlayerInteractionSystem playerInteractionSystem;
    HiveSystem              hiveSystem;
    GoopSystem              goopSystem;
    MineralSystem           mineralSystem;
    HoldingSystem           holdingSystem;
    CameraSystem            cameraSystem;
    UISystem                uiSystem;
    WaveSystem              waveSystem;
    ItemSystem              itemSystem;
    EnemyManager            enemyManager;
    AnimationSystem         animationSystem;
    FreezeSystem            freezeSystem;
    DropSystem              dropSystem;
    AudioSystem             audioSystem;
    ParticleSystem          particleSystem;
    BossSystem              bossSystem;
    PortalSystem            portalSystem;
    AlertSystem             alertSystem;

    inline void enableNonTutorialSystems()
    {
        waveSystem.startWaves();
        dropSystem.startDropSystem();
    }

private:
    bool   m_gameEndWaitingForInput = false;
    double m_gameEndTimer           = 0.0;
};
