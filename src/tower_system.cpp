#include <iostream>
#include <cmath>
#include <GL/gl3w.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "tower_system.hpp"
#include "collision_mesh.hpp"
#include "tower_particle_emitter_manager.hpp"
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "game_grid.hpp"
#include "audio_system.hpp"
#include "macros.hpp"
#include "goop_system.hpp"
#include "modules/module.hpp"
#include "modules/base_module.hpp"
#include "modules/sniper_module.hpp"
#include "items/module_item.hpp"
#include <project_path.hpp>

CollisionMesh* TowerSystem::sRangeMesh = nullptr;

inline std::string getHealthStage(const Health& hp)
{
    const float ratio = static_cast<float>(hp.current) / static_cast<float>(hp.max);
    if (ratio >= 0.95f)
        return "high";
    if (ratio >= 0.50f)
        return "medium";
    return "low";
}

inline std::string makeTowerSpriteName(const Tower& t, const Health& hp)
{
    const std::string base = t.currentModule->getTowerTextureName();
    std::string       name = "";
    if (!t.isOn)
    {
        name = "deactivated_" + base;
    }
    else
    {
        std::string stage = getHealthStage(hp);
        name              = base + "_" + stage;
    }
    return name;
}

void TowerSystem::update(float dt)
{
    auto towerView = registry.view<Tower, Position>();

    // Handle the destruction of towers
    handleTowerDestruction(dt);

    // Not enough goop to keep towers active, skip firing
    if (goopSystem.overGoopCapacity())
    {
        if (!isOverGooped)
        {
            deactivateTowersOverGooped();
            isOverGooped = true;
        }
        return;
    }

    // Reactivate previously overgooped towers
    if (isOverGooped)
    {
        isOverGooped = false;
        reactivateTowersOverGooped();
    }

    std::vector<entt::entity> toDestroy;
    for (auto tower: towerView)
    {
        // check tower health to see if needs to be destroyed
        Health const& hp = registry.get<Health>(tower);
        if (hp.current <= 0)
        {
            toDestroy.push_back(tower);
            continue;
        }

        // Change tower sprite based on health
        const Tower&      tData   = towerView.get<Tower>(tower);
        const std::string desired = makeTowerSpriteName(tData, hp);
        SpriteRenderer&   sr      = registry.get<SpriteRenderer>(tower);
        if (sr.spriteName != desired)
            sr.spriteName = desired;

        // Skip inactive towers
        Tower& towerData = towerView.get<Tower>(tower);
        if (!towerData.isOn)
        {
            continue;
        }

        registry.patch<Tower>(tower, [dt](Tower& t) { t.sinceLastFired += dt; });

        // Fire if cooldown is over
        if (towerData.sinceLastFired > Module::getFireCooldown(registry, tower))
        {
            // Target the closest enemy within range
            entt::entity closestEnemy = towerData.currentModule->target(registry, tower);
            if (closestEnemy != entt::null)
            {
                towerData.currentModule->fireAt(registry, tower, closestEnemy);
            }
        }
    }

    // clean up
    for (entt::entity t: toDestroy) registry.destroy(t);

    // Update eldritch color effects for towers
    updateEldritchEffects(dt);
    bool inBuildMode = false;
    for (auto player: registry.view<Player>())
    {
        if (registry.get<Player>(player).inBuildMode)
        {
            inBuildMode = true;
            break;
        }
    }
    if (!inBuildMode)
    {
        updateHighlightedTowerRangePreview();
    }
}

entt::entity TowerSystem::createTower(float xpos, float ypos, bool isOn)
{
    entt::entity tower = registry.create();
    registry.emplace<Tag<Tag_Tower>>(tower);

    // Create the tower component with initialized stats
    Tower towerComponent{
        .isOn           = isOn,
        .goopCost       = isOn ? BaseModule::sBaseStats.goopCost : 0,
        .sinceLastFired = 0.f,
        .currentModule  = (Module*)&BaseModule::sBaseModule,
    };

    registry.emplace<Tower>(tower, towerComponent);
    TowerStats const& stats = registry.emplace<TowerStats>(
        tower,
        TowerStats{
            .baseStats = BaseModule::sBaseStats,
            .modifiers = {},
            .manager   = TowerParticleEmitterManager(registry, tower, {}),
        }
    );
    registry.emplace<Health>(
        tower, Health{.current = Module::getHealth(registry, tower), .max = Module::getHealth(registry, tower)}
    );

    // snap tower to grid center
    glm::vec2 snappedPos = gameGrid.roundToCellCenter(glm::vec2(xpos, ypos));

    registry.emplace<Position>(tower, snappedPos.x, snappedPos.y);
    registry.emplace<Dimensions>(tower, glm::ivec2{3, 3});

    const Health&     hp = registry.get<Health>(tower);
    const std::string sn = makeTowerSpriteName(towerComponent, hp);
    registry.emplace<SpriteRenderer>(tower, sn, true);

    registry.emplace<RenderLayer<RenderLayer_World>>(tower);
    registry.emplace<Interactable>(tower, InteractablePriority_Tower);
    addTowerToCollisionMap(tower);

    registry.emplace<DebugInfo>(tower, "Tower");
    registry.emplace<HighlightBox>(tower, 3.0f, false);
    registry.emplace<TextRenderer>(
        tower,
        TextRenderer{
            .text      = "",
            .fontScale = 30.0f,
            .color     = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f},
            .startPos  = glm::vec2{-8.0f, -60.0f},
            .visible   = false
    }
    );
    registry.emplace<PointLight>(tower, 16.0f, glm::vec3(0.5, 1.0, 0.5), 0.f, 100.0f);

    entt::entity barBackground = registry.create();
    registry.emplace<SpriteRenderer>(barBackground, "progress_bar", false);
    registry.emplace<Position>(
        barBackground, snappedPos.x + PROGRESS_BAR_OFFSET.x, snappedPos.y + PROGRESS_BAR_OFFSET.y
    );
    registry.emplace<RenderLayer<RenderLayer_WorldUIText>>(barBackground);
    entt::entity bar = registry.create();
    registry.emplace<SpriteRenderer>(bar, "green_pixel", false, glm::vec3(24.0f, 2.0f, 1.0f));
    registry.emplace<Position>(bar, snappedPos.x + PROGRESS_BAR_OFFSET.x - 12.0f, snappedPos.y + PROGRESS_BAR_OFFSET.y);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(bar);

    registry.emplace<ProgressBar>(tower, barBackground, bar);

    DEBUG_PRINTLN("Created tower at (" << xpos << ", " << ypos << ")");
    return tower;
}

void TowerSystem::switchTowerState(entt::entity& tower)
{
    registry.patch<Tower>(
        tower,
        [this, &tower](Tower& t)
        {
            t.isOn     = !t.isOn;
            t.goopCost = t.isOn ? Module::getGoopCostOn(registry, tower) : 0;
        }
    );
    Tower&            towerComponent = registry.get<Tower>(tower);
    const Health&     hp             = registry.get<Health>(tower);
    const std::string sn             = makeTowerSpriteName(towerComponent, hp);

    registry.patch<SpriteRenderer>(
        tower,
        [&towerComponent, &sn](SpriteRenderer& sprite)
        {
            sprite.spriteName = sn;
            sprite.tint = towerComponent.isOn ? glm::vec4(0.0f, 0.0f, 0.0f, 0.0f) : glm::vec4(0.0f, 0.0f, 0.0f, 0.4f);
        }
    );
    registry.patch<PointLight>(tower, [&](PointLight& pointLight) { pointLight.lightOn = towerComponent.isOn; });
    // registry.patch<SimpleColoredParticleEmitter>(
    //     tower, [&](SimpleColoredParticleEmitter& pe) { pe.stopEmitting = true; }
    // );

    // play power on/off sound
    Position const& towerPos = registry.get<Position>(tower);
    if (towerComponent.isOn)
    {
        Audio::playSoundAt("tower_power_on", towerPos.pos, 0.4f);
    }
    else
    {
        Audio::playSoundAt("tower_power_down", towerPos.pos, 0.3f);
    }
}

void TowerSystem::addTowerToCollisionMap(entt::entity& tower)
{
    glm::ivec2 towerSize = glm::ivec2(3, 3); // Example tower size in grid cells

    const auto& position   = registry.get<Position>(tower);
    glm::ivec2  gridCoords = gameGrid.worldToGrid(position.pos);

    // Calculate the top-left corner of the 3x3 area centered at gridCoords
    int startRow = gridCoords.y - towerSize.y / 2;
    int startCol = gridCoords.x - towerSize.x / 2;

    // Mark the 3x3 area as SOLID
    for (int row = 0; row < towerSize.y; ++row)
    {
        for (int col = 0; col < towerSize.x; ++col)
        {
            int currentRow = startRow + row;
            int currentCol = startCol + col;

            glm::ivec2 index(currentCol, currentRow);

            // Check if the cell is within bounds
            if (gameGrid.isIndexValid(index))
            {
                gameGrid.getCell(index).terrain   = SOLID;
                gameGrid.getCell(index).structure = tower;
            }
        }
    }
}

void TowerSystem::updateEldritchEffects(float dt)
{
    auto towerView = registry.view<Tower, SpriteRenderer>();

    for (auto tower: towerView)
    {
        auto [towerData, sprite] = towerView.get<Tower, SpriteRenderer>(tower);

        // Add eldritch component if not present
        if (!registry.all_of<EldritchEffect>(tower))
        {
            EldritchEffect effect;
            effect.originalTint = sprite.tint;
            effect.cachedTint   = sprite.tint; // init cache
            effect.elapsedTime  = 0.0f;
            effect.frameCounter = 0;
            registry.emplace<EldritchEffect>(tower, effect);
        }

        if (!towerData.isOn)
        {
            // sprite.tint = registry.get<EldritchEffect>(tower)
            //                   .originalTint; // always keep original so can visually indicate disabled
            continue;
        };

        // Update eldritch effect
        auto& effect = registry.get<EldritchEffect>(tower);
        effect.elapsedTime += dt;
        effect.frameCounter++;

        // Optimization: Only recalculate trig functions every 3rd frame
        // Reduces expensive sin/cos calls while maintaining smooth visual effect
        if (effect.frameCounter % 3 == 0)
        {
            // Shared eldritch color function using trigonometry - 7 is for speed
            float time = effect.elapsedTime * 7.0f;

            // ---
            // Check if this is a sniper tower
            bool isSniperTower = (towerData.currentModule == &SniperModule::sSniperModule);

            if (isSniperTower)
            {
                // Sniper towers: GREEN ONLY variant with same speed and magnitude/intensity
                float g = 0.5f + 0.35f * std::sin(time * 0.9f + 2.0f) + 0.15f * std::cos(time * 1.7f);
                g       = glm::clamp(g, 0.0f, 1.0f);

                // Keep red and blue the same (and diminished), only vary green
                float r = 0.1f;
                float b = 0.1f;

                // Pulsing intensity - see identical code snippet below
                float intensity = 0.0f + 0.2f * std::abs(std::sin(time * 0.4f));

                effect.cachedTint = glm::vec4(r, g, b, intensity);
            } // ---
            else
            {
                // Base towers and radial towers
                // Can use different sine/cosine waves with various frequencies for RGB channels
                glm::vec3 color = {0.7, 1.0, 0.7};

                // Pulsing intensity - with baseline to ensure always visible
                float intensity = 0.0f + 0.3f * std::abs(std::sin(time * 0.15f));

                // Apply tint with calculated intensity
                effect.cachedTint = glm::vec4(color, intensity);
            }
        }

        // Apply cached tint every frame (optimised assignment)
        sprite.tint = effect.cachedTint;
    }
}

void TowerSystem::removeTowerFromCollisionMap(entt::entity& tower)
{
    glm::ivec2 towerSize = glm::ivec2(3, 3);

    const auto& position   = registry.get<Position>(tower);
    glm::ivec2  gridCoords = gameGrid.worldToGrid(position.pos);

    int startRow = gridCoords.y - towerSize.y / 2;
    int startCol = gridCoords.x - towerSize.x / 2;

    for (int row = 0; row < towerSize.y; ++row)
    {
        for (int col = 0; col < towerSize.x; ++col)
        {
            int currentRow = startRow + row;
            int currentCol = startCol + col;

            glm::ivec2 index(currentCol, currentRow);
            if (!gameGrid.isIndexValid(index))
            {
                continue;
            }

            auto& cell = gameGrid.getCell(index);

            // If this cell belonged to the destroyed tower, clear it
            if (cell.structure == tower)
            {
                cell.structure = entt::null;

                if (cell.terrain == SOLID)
                {
                    cell.terrain = WALKABLE;
                }
            }
        }
    }
}

bool TowerSystem::handleTowerDestruction(float dt)
{
    auto playerView = registry.view<Player, Position>();
    for (auto playerEntity: playerView)
    {
        auto& player    = playerView.get<Player>(playerEntity);
        auto& playerPos = playerView.get<Position>(playerEntity);

        // If player isn't deconstructing, reset timer and skip
        if (!player.deconstructingTower)
        {
            if (pbToHide != nullptr)
            {
                registry.patch<SpriteRenderer>(pbToHide->bar, [](SpriteRenderer& sr) { sr.visible = false; });
                registry.patch<SpriteRenderer>(pbToHide->barBackground, [](SpriteRenderer& sr) { sr.visible = false; });
                pbToHide = nullptr;
            }
            towerDestructionTimer = 0.0f;
            continue;
        }
        if (player.lookingAt != entt::null && registry.all_of<Tower>(player.lookingAt))
        {
            entt::entity tower          = player.lookingAt;
            Tower&       towerComponent = registry.get<Tower>(tower);
            ProgressBar& progressBar    = registry.get<ProgressBar>(tower);
            pbToHide                    = &progressBar;

            towerDestructionTimer += dt;
            DEBUG_PRINTLN("Tower destruction timer:" << towerDestructionTimer);

            // destruction progress bar
            float scale = MAX_PROGRESS_BAR_LENGTH * (towerDestructionTimer / TOWER_DESTRUCTION_TIME);
            registry.patch<SpriteRenderer>(
                progressBar.bar,
                [scale](SpriteRenderer& sr)
                {
                    sr.scale   = glm::vec3(scale, 2.0f, 1.0f);
                    sr.visible = true;
                }
            );
            registry.patch<SpriteRenderer>(progressBar.barBackground, [](SpriteRenderer& sr) { sr.visible = true; });

            if (towerDestructionTimer >= TOWER_DESTRUCTION_TIME)
            {
                towerDestructionTimer = 0.0f;
                pbToHide              = nullptr;
                registry.destroy(progressBar.bar);
                registry.destroy(progressBar.barBackground);
                registry.destroy(tower);
                DEBUG_PRINTLN("Destroyed tower");
                return true;
            }
        }
        else
        {
            if (pbToHide != nullptr)
            {
                registry.patch<SpriteRenderer>(pbToHide->bar, [](SpriteRenderer& sr) { sr.visible = false; });
                registry.patch<SpriteRenderer>(pbToHide->barBackground, [](SpriteRenderer& sr) { sr.visible = false; });
                pbToHide = nullptr;
            }

            // Not looking at a tower, reset the timer
            towerDestructionTimer = 0.0f;
        }
    }
    return false;
}

void TowerSystem::deactivateTowersOverGooped()
{
    auto towerView = registry.view<Tower, SpriteRenderer, Position>();
    for (auto tower: towerView)
    {
        registry.patch<SpriteRenderer>(
            tower, [this](SpriteRenderer& sprite) { sprite.tint = glm::vec4(1.0f, 0.0f, 0.0f, 0.33f); }
        );

        // play tower power off sound
        Position const& towerPos = registry.get<Position>(tower);
        Audio::playSoundAt("tower_power_down", towerPos.pos, 0.3f);
    }
}

void TowerSystem::reactivateTowersOverGooped()
{
    auto towerView = registry.view<Tower, SpriteRenderer, Position>();

    for (auto tower: towerView)
    {
        registry.patch<SpriteRenderer>(
            tower, [this](SpriteRenderer& sprite) { sprite.tint = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f); }
        );

        // play tower power on sound
        Position const& towerPos = registry.get<Position>(tower);
        Audio::playSoundAt("tower_power_on", towerPos.pos, 0.4f);
    }
}

void TowerSystem::dropTowerModule(entt::entity& tower)
{
    Tower&          towerComponent = registry.get<Tower>(tower);
    const Position& pos            = registry.get<Position>(tower);
    if (towerComponent.currentModule != nullptr)
    {
        if (towerComponent.currentModule != &BaseModule::sBaseModule)
        {
            ModuleItem::spawnModuleItem(registry, towerComponent.currentModule, pos.pos);
        }
    }
}

void TowerSystem::towerDestructionCleanup(entt::registry& registry, entt::entity tower)
{
    dropTowerModule(tower);
    removeTowerFromCollisionMap(tower);
}

void TowerSystem::towerStatsDestructionCleanup(entt::registry& r, entt::entity tower) {}

void TowerSystem::onTowerStatsUpdate(entt::registry& r, entt::entity tower)
{
    Health& health = r.get<Health>(tower);

    int newMax = Module::getHealth(r, tower);
    if (health.current == health.max)
    {
        health.current = newMax;
    }
    health.max = newMax;
}

void TowerSystem::initRangePreview()
{
    if (sRangeMesh == nullptr)
    {
        sRangeMesh                = new CollisionMesh();
        const std::string objPath = PROJECT_SOURCE_DIR + std::string("assets/meshes/tower_range.obj");
        if (!sRangeMesh->loadFromOBJ(objPath))
        {
            printf("Warning: Failed to load tower_range.obj\n");
        }
    }

    if (rangePreviewEntity == entt::null || !registry.valid(rangePreviewEntity))
    {
        rangePreviewEntity = registry.create();
        registry.emplace<Position>(rangePreviewEntity, 0.0f, 0.0f);
        registry.emplace<Motion>(rangePreviewEntity, glm::vec2(0.0f), glm::vec2(1.0f, 1.0f), 0.0f);
        registry.emplace<MeshRenderer>(
            rangePreviewEntity,
            MeshRenderer{
                .mesh    = sRangeMesh,
                .visible = true,
                .scale   = glm::vec3(1.0f, 1.0f, 1.0f),
                .color   = glm::vec4(0.2f, 1.0f, 0.2f, 0.05f),
            }
        );
        registry.emplace<RenderLayer<RenderLayer_WorldUI>>(rangePreviewEntity);
    }
}

void TowerSystem::showRangePreviewAt(glm::vec2 center, float range)
{
    const glm::vec2 s = glm::vec2(range * 2.0f);
    registry.patch<Position>(rangePreviewEntity, [center](Position& rp) { rp.pos = center; });
    registry.patch<Motion>(rangePreviewEntity, [](Motion& m) { m.rotation = 0.0f; });
    registry.patch<MeshRenderer>(
        rangePreviewEntity,
        [s](MeshRenderer& mr)
        {
            mr.scale   = glm::vec3(s.x, s.y, 1.0f);
            mr.visible = true;
        }
    );
}

void TowerSystem::hideRangePreview()
{
    if (rangePreviewEntity != entt::null && registry.valid(rangePreviewEntity))
    {
        registry.patch<MeshRenderer>(rangePreviewEntity, [](MeshRenderer& mr) { mr.visible = false; });
    }
}

void TowerSystem::updateHighlightedTowerRangePreview()
{
    // Find a highlighted tower (has HighlightBox visible). Restrict to towers.
    entt::entity highlighted = entt::null;
    auto         view        = registry.view<HighlightBox, Position, TowerStats>();
    for (auto e: view)
    {
        const auto& hb = registry.get<HighlightBox>(e);
        if (hb.visible)
        {
            highlighted = e;
            break;
        }
    }

    bool inBuildMode = false;
    for (auto player: registry.view<Player>())
    {
        if (registry.get<Player>(player).inBuildMode)
        {
            inBuildMode = true;
            break;
        }
    }

    if (highlighted == entt::null)
    {
        if (!inBuildMode)
            hideRangePreview();
        return;
    }

    const float range = Module::getAttackRange(registry, highlighted);
    const auto& pos   = registry.get<Position>(highlighted);
    showRangePreviewAt(pos.pos, range);
}
