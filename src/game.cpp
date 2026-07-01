#include <chrono>
#include <iostream>
#include <string>

#include "enemy_cleanup_system.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "item_system.hpp"
#include "particle_system.hpp"
#include "project_path.hpp"
#include "game.hpp"
#include "components.hpp"
#include "game_grid.hpp"

#include <GLFW/glfw3.h>

#include "stb_image.h"
// systems
#include "render_system.hpp"
#include "imgui/imgui_system.hpp"
#include "input_system.hpp"
#include "player_movement_system.hpp"
#include "physics_system.hpp"
#include "tools/wrench_tool.hpp"
#include "tower_system.hpp"
#include "build_system.hpp"
#include "holding_system.hpp"
#include "tools/freeze_tool.hpp"
#include "tools/magnet_tool.hpp"
#include "tools/portal_gun_tool.hpp"
#include "drop_system.hpp"

// for hashed string user-defined literals
using namespace entt::literals;

// collision map has 16 pixels per grid square

Game::Game(GLFWwindow* w, std::string mapName)
    : Runtime(w)
    , registry()
    , animationBank()
    , renderer(registry, animationBank, w)
    , imgui(w, registry)
    , gameGrid(mapName, 16, 16, registry)
    , towerSystem(registry, gameGrid, goopSystem)
    , enhancerSystem(registry, gameGrid)
    , buildSystem(registry, gameGrid, towerSystem, enhancerSystem)
    , inputSystem(registry, gameGrid, w, towerSystem, uiSystem)
    , playerMovementSystem(registry, gameGrid)
    , physicsSystem(registry, gameGrid)
    , projectileSystem(registry, gameGrid)
    , pathfindingSystem(registry, gameGrid)
    , spawnSystem(registry, gameGrid)
    , enemyMovementSystem(registry, gameGrid, pathfindingSystem, spawnSystem)
    , enemyCleanupSystem(registry, gameGrid)
    , playerInteractionSystem(registry, gameGrid)
    , hiveSystem(registry, gameGrid, goopSystem)
    , goopSystem(registry, gameGrid)
    , mineralSystem(registry, gameGrid)
    , holdingSystem(registry, gameGrid)
    , cameraSystem(registry)
    , uiSystem(registry, gameGrid, window)
    , dropSystem(registry, gameGrid)
    , waveSystem(registry, gameGrid, spawnSystem)
    , itemSystem(registry, gameGrid)
    , enemyManager(registry, gameGrid, pathfindingSystem, spawnSystem)
    , animationSystem(registry, gameGrid, animationBank)
    , freezeSystem(registry, gameGrid)
    , particleSystem(registry, gameGrid)
    , bossSystem(registry, gameGrid, spawnSystem)
    , portalSystem(registry, gameGrid)
    , alertSystem(registry, gameGrid, renderer)
{
    // TODO: update functionality to allow for necromancer.
    // EnemyManager now handles path recalculation when towers are added OR removed (tracks tower count). TODO: Still
    // don't have the ability to remove towers so can't check that part yet. Calculate valid spawn coordinates from
    // collision map and save it. Is for random spawns.

    // coordSystem.calculateValidSpawnCoordinates(collisionMap);

    // Print all valid spawn coordinates (debug/verification)
    // const auto& validCoords = coordSystem.getValidSpawnCoordinates();
    // std::cout << "Valid spawn coordinates: " << std::endl;
    // for (size_t i = 0; i < validCoords.size(); ++i)
    // {
    // 	std::cout << "  [" << i << "] col=" << validCoords[i].x << ", row=" << validCoords[i].y << std::endl;
    // }

    // Connect pathfinding system to spawn system
    spawnSystem.setPathfindingSystem(&pathfindingSystem);

    // Connect mineral system to enemy cleanup system
    enemyCleanupSystem.setMineralSystem(&mineralSystem);
}

void Game::tick(double dt)
{
    // GAME INFO PHASE
    registry.patch<GameInfo>(m_game, [dt](GameInfo& gi) { gi.tickTime = dt; });

    // INPUT PHASE
    inputSystem.update(dt);

    // GAME OVER
    [[unlikely]]
    if (registry.any_of<GameEnd>(m_game))
    {
        uiSystem.displayGameEnd();

        // if we just entered game over state, set the waiting flag and reset timer
        if (!m_gameEndWaitingForInput)
        {
            m_gameEndWaitingForInput = true;
            m_gameEndTimer           = 0.0;
        }
        else
        {
            // accumulate time
            m_gameEndTimer += dt;

            // only check for input after 1 second has passed to prevent misinputs
            if (m_gameEndTimer >= 1.0)
            {
                // check if any key is pressed to exit game over screen
                bool anyKeyPressed = false;
                for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; key++)
                {
                    if (glfwGetKey(window, key) == GLFW_PRESS)
                    {
                        anyKeyPressed = true;
                        break;
                    }
                }

                if (anyKeyPressed)
                {
                    isDone = true;
                }
            }
        }

        return;
    }

    // UI UPDATE
    uiSystem.update(dt);

    [[unlikely]]
    if (registry.ctx().contains<GamePaused>())
    {
        uiSystem.displayPauseMenu();
        return;
    }
    [[unlikely]]
    if (registry.ctx().contains<ReturnToMenu>())
    {
        isDone = true;
    }

    // EARLY COMPUTE PARTICLES
    particleSystem.update(dt);

    // recompute goop from previous frame updates
    goopSystem.update(dt);

    // SPAWN PHASE
    // perform wave updates
    waveSystem.update(dt);

    // BUILD SYSTEM PHASE
    buildSystem.update(dt);

    // ITEM INPUT PHASE
    itemSystem.update(dt);

    // ENEMY MANAGEMENT PHASE - recalculate paths if collision map changed (happens after build system (creates/destroys
    // towers) and before enemy movement (sets velocities) + spawning)
    enemyManager.update(dt);

    // AI DECISION PHASE
    enemyMovementSystem.update(dt); // Update enemy velocities based on paths
    bossSystem.update(dt);          // Update boss decision tree
    towerSystem.update(dt);

    // MOVEMENT PHASE
    playerMovementSystem.update(dt);
    physicsSystem.update(dt);

    // PORTAL SYSTEM PHASE - handle player teleportation through portals
    portalSystem.update(dt);

    // FREEZE SYSTEM PHASE - update frozen entities and freeze cones
    freezeSystem.update(dt);

    // CAMERA PHASE - update camera after player movement
    cameraSystem.update(dt);
    // set camera offset and zoom for rendering
    renderer.setCamera(cameraSystem.getCameraPosition(), cameraSystem.getCameraZoom());

    // INTERACTION PHASE
    playerInteractionSystem.update(dt); // update player's lookingAt field

    // HELD ITEMS INTERACTIONS
    holdingSystem.update(dt);

    // COLLISION PHASE

    // UPDATE PROJECTILES
    projectileSystem.update(dt);

    // MINERAL PICKUP
    mineralSystem.update(dt);

    animationSystem.update(dt);

    // HIVE LEVEL
    hiveSystem.update(dt);

    // AFTER ALL OTHER PROCESSING IS DONE, WE WANT TO CLEAN THINGS UP
    enemyCleanupSystem.update(dt);

    // ALERT SYSTEM
    alertSystem.update(dt);

    // UPDATE AUDIO LISTENER POSITION
    auto playerView = registry.view<Player, Position>();
    for (auto entity: playerView)
    {
        const Position& playerPos = registry.get<Position>(entity);
        audioSystem.updateListenerPosition(playerPos.pos);
        break; // only need the first player
    }
    // TODO: EVENT RESOLUTION PHASE
}

void Game::render()
{
    // imgui new frame
#if DEBUG_BUILD
    imgui.onNewFrame();
#endif

    // render game
    renderer.render();

    // imgui render frame
#if DEBUG_BUILD
    imgui.render();
    /* ==== IMGUI VIEWPORTS ==== */
    #if IMGUI_VIEWPORTS_ENABLED
    imgui.renderViewports();
    glfwMakeContextCurrent(window);
    #endif
#endif
    /* ==== IMGUI VIEWPORTS ==== */

    glfwSwapBuffers(window);
}

void Game::init()
{
    // TODO-LENA: GET RID OF THESE MAGIC NUMBERS AND USE THE PROPER RES
    // TODO: Idk the best way to do this as we have different maps now and the position of the hive is relative?
    // glm::vec2 TEMP_CENTER = {512.0f, 512.0f};
    glm::vec2 hiveCenter = gameGrid.getEggCenter();

    // initialize portal gun's game grid reference
    PortalGunToolItem::sGameGrid = &gameGrid;

    // Create game entity
    m_game = registry.create();
    registry.emplace<DebugInfo>(m_game, "Game");
    registry.emplace<GameInfo>(
        m_game,
        GameInfo{
            .tickTime     = 0.f,
            .mineralCount = 60,
            .goopCapacity = 100,
            .goopActive   = 0,
        }
    );
    registry.emplace<InfiniteLight>(
        m_game,
        InfiniteLight{
            .direction = glm::vec3(1.0f, 1.0f, 1.0f), .color = glm::vec3(0.2f, 0.2f, 0.1f), .rayLength = 16.0f
        }
    );
    registry.emplace<AmbientLight>(m_game, AmbientLight{.color = glm::vec3(0.1f, 0.1f, 0.2f)});

    // Create player entity
    auto player = registry.create();
    registry.emplace<Player>(player);
    registry.emplace<Position>(player, hiveCenter.x, hiveCenter.y - 80);
    registry.emplace<Motion>(player, glm::vec2(0.0f, 0.0f), glm::vec2(.0f, 1.0f), 0.0f);
    registry.emplace<SpriteRenderer>(player, "player_large", true, glm::vec3(0.7f, 0.7f, 1.0f));
    registry.emplace<RenderLayer<RenderLayer_World>>(player);
    registry.emplace<AnimationPlayer>(player, AnimationPlayer{0.0, false, true});
    registry.emplace<PointLight>(player, 16.0f, glm::vec3(0.25, 0.5, 0.25), 0.0f, 100.0f);
    registry.emplace<CastShadow>(player);
    registry.emplace<SimpleColoredParticleEmitter>(
        player,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {                                                         0.f,                              0.f},
                .emitDir           = {                                                        -1.f,                              0.f},
                .randomDirStrength = 5.f,
                .shape             = ParticleEmitterShape::Circle,
                .wh                = {                                                        10.f,                              5.f},
                .color =
                    {.start = {153.f / 255.f, 229.f / 255.f, 80.f / 255.f, 255.f}, .end = {1.0f, 1.0f, 1.0f, 100.f}},
                .totalLifetime = {                                                        0.1f,                            0.25f},
                .scaleMinMax   = {                                                        0.1f,                              5.f},
                .stopEmitting  = false,
                .waitToDestroy = std::chrono::duration<float>(0.1f),
                .maxParticles  = 3,
    }
        )
    );

    // Set camera to follow player
    cameraSystem.setCameraZoom(1.2);
    cameraSystem.setTarget(player);

    // Create hive entity
    auto hive = hiveSystem.spawnHive(hiveCenter.x, hiveCenter.y);
    //
    uiSystem.createUI();

    // If not tutorial mode
    if (registry.view<Tutorial>().empty())
    {
        // spawn in wrench
        glm::vec2    dropPos    = registry.get<Position>(registry.view<Player>().front()).pos;
        entt::entity wrenchTool = WrenchToolItem::spawnWrenchToolItem(registry, dropPos);
        // --- Not Spawned in ---
        // spawn in modules; added because is best to showcase functionality - open to suggestion.
        // ModuleItem::spawnModuleItem(registry, &SniperModule::sSniperModule, dropPos + glm::vec2(16.0f, 0.0f));
        // ModuleItem::spawnModuleItem(registry, &RadialModule::sRadialModule, dropPos - glm::vec2(16.0f, 0.0f));
        // ----------------------
        enableNonTutorialSystems();
    }

    if (!audioSystem.init())
    {
        std::cerr << "warning: audio system failed to initialize" << std::endl;
    }

    // load audio files (set is3D = true for positioned sounds)

    // projectiles
    audioSystem.loadSound(
        "base_projectile_fire", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/base_projectile_fire.wav"), true
    );
    audioSystem.loadSound(
        "sniper_projectile_fire", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/sniper_projectile_fire.wav"), true
    );

    // towers/hive
    audioSystem.loadSound("tower_place", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/tower_place.wav"), true);
    audioSystem.loadSound(
        "tower_power_on", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/tower_power_on.wav"), true
    );
    audioSystem.loadSound(
        "tower_power_down", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/tower_power_down.wav"), true
    );
    audioSystem.loadSound(
        "module_upgrade", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/module_upgrade.wav"), true
    );
    audioSystem.loadSound(
        "enhancer_place", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/enhancer_place.wav"), true
    );
    audioSystem.loadSound("deposit", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/deposit.wav"), true);

    // player
    audioSystem.loadSound("player_walk", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/player_walk.wav"), true);
    audioSystem.loadSound("pickup", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/pickup.wav"), true);
    audioSystem.loadSound("drop", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/drop.wav"), true);
    audioSystem.loadSound(
        "structure_damage", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/structure_damage.wav"), true
    );
    audioSystem.loadSound("dash", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/dash.wav"), true);

    // audioSystem.loadSound("structure_destroy", PROJECT_SOURCE_DIR +
    // std::string("assets/audio/sfx/structure_destroy.wav"), true); // TODO: implement
    audioSystem.loadSound(
        "mineral_pickup", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/mineral_pickup.wav"), true
    );

    // tools
    audioSystem.loadSound("freeze_gun", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/freeze_gun.wav"), true);
    audioSystem.loadSound("repair", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/repair.wav"), true);
    audioSystem.loadSound(
        "portal_teleport", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/portal_teleport.wav"), true
    );
    audioSystem.loadSound("portal_place", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/portal_place.wav"), true);
    audioSystem.loadSound("portal_reset", PROJECT_SOURCE_DIR + std::string("assets/audio/sfx/portal_reset.wav"), true);

    // music (2D, looping background music)
    audioSystem.loadSound(
        "preparation_music", PROJECT_SOURCE_DIR + std::string("assets/audio/music/preparation_music.mp3"), false
    );
    audioSystem.loadSound(
        "combat_music", PROJECT_SOURCE_DIR + std::string("assets/audio/music/combat_music.mp3"), false
    );
    audioSystem.loadSound(
        "alien_remarks", PROJECT_SOURCE_DIR + std::string("assets/audio/music/alien_remarks.mp3"), false
    );

    // play as soon as audio system is initialized (start of the game)
    audioSystem.playSound("alien_remarks", 0.7f, true);
    // =========================
    // TODO: load audio files here
    // example:
    // audioSystem.loadSound("shoot", "assets/audio/sfx/shoot.wav", false);
    // audioSystem.loadSound("explosion", "assets/audio/sfx/explosion.wav", true);
    // audioSystem.loadSound("enemy_hit", "assets/audio/sfx/enemy_hit.wav", true);
    //
    // then play sounds anywhere using:
    // Audio::playSound("shoot", 0.8f);
    // Audio::playSoundAt("explosion", position, 1.0f);
    // =========================

    // example alert
    // alertSystem.addAlert(glm::vec2(875.f, 125.f), (5s).count(), 0.75f, "enemy_placeholder", glm::vec4(1.f, 0.f,
    // 0.f, 1.f));
}
