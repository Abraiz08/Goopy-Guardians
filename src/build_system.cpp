#include "build_system.hpp"
#include "macros.hpp"
#include "game.hpp"
#include "game_grid.hpp"
#include "components.hpp"
#include "render_system.hpp"
#include <audio_system.hpp>

#include "project_path.hpp"
#include "modules/base_module.hpp"

BuildSystem::BuildSystem(entt::registry& r, GameGrid& g, TowerSystem& ts, EnhancerSystem& es)
    : System(r, g)
    , towerSystem(ts)
    , enhancerSystem(es)
{
    // Create the preview entity blueprints
    // Tower
    blueprints.towerBlueprint = registry.create();
    registry.emplace<SpriteRenderer>(blueprints.towerBlueprint, "tower", false);
    registry.emplace<Position>(blueprints.towerBlueprint, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(blueprints.towerBlueprint);
    registry.emplace<HighlightBox>(
        blueprints.towerBlueprint, HighlightBox{.size = static_cast<float>(TOTAL_TOWER_FOOTPRINT), .visible = false}
    );

    // Overlay entities that float above the tower preview
    // 1. Minerals icon
    towerOverlay.mineralsIconEntity = registry.create();
    auto& mineralSr        = registry.emplace<SpriteRenderer>(towerOverlay.mineralsIconEntity, "mineral", false);
    mineralSr.bakeStrength = 1.0;
    registry.emplace<Position>(towerOverlay.mineralsIconEntity, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(towerOverlay.mineralsIconEntity);
    registry.patch<SpriteRenderer>(
        towerOverlay.mineralsIconEntity,
        [](SpriteRenderer& s)
        {
            s.opacity = 0.85f;
            s.visible = false;
            s.scale   = {0.75f, 0.75f, 1.0f};
        }
    );

    // 2. Minerals cost text
    towerOverlay.mineralsTextEntity = registry.create();
    registry.emplace<TextRenderer>(
        towerOverlay.mineralsTextEntity,
        TextRenderer{
            .text      = "20",
            .fontScale = 11.0f,
            .color     = glm::vec4{0.9f, 0.95f, 1.0f, 1.0f},
            .startPos  = glm::vec2{0.0f, 0.0f},
            .visible   = false
    }
    );
    registry.emplace<Position>(towerOverlay.mineralsTextEntity, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(towerOverlay.mineralsTextEntity);

    // 3. Goop icon
    towerOverlay.goopIconEntity = registry.create();
    auto& goopSr                = registry.emplace<SpriteRenderer>(towerOverlay.goopIconEntity, "goop", false);
    goopSr.bakeStrength         = 1.0f;
    registry.emplace<Position>(towerOverlay.goopIconEntity, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(towerOverlay.goopIconEntity);
    registry.patch<SpriteRenderer>(
        towerOverlay.goopIconEntity,
        [](SpriteRenderer& s)
        {
            s.opacity = 0.85f;
            s.visible = false;
            s.scale   = {0.75f, 0.75f, 1.0f};
        }
    );

    // 4. Goop cost text
    towerOverlay.goopTextEntity = registry.create();
    registry.emplace<TextRenderer>(
        towerOverlay.goopTextEntity,
        TextRenderer{
            .text      = "20", // Replace 20 with actual tower goop cost if available
            .fontScale = 11.0f,
            .color     = glm::vec4{0.9f, 1.0f, 0.9f, 1.0f},
            .startPos  = glm::vec2{0.0f, 0.0f},
            .visible   = false
    }
    );
    registry.emplace<Position>(towerOverlay.goopTextEntity, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(towerOverlay.goopTextEntity);

    // 5. Insufficient minerals text (buzz warning)
    towerOverlay.insufficientFundsTextEntity = registry.create();
    registry.emplace<TextRenderer>(
        towerOverlay.insufficientFundsTextEntity,
        TextRenderer{
            .text      = "NOT ENOUGH MINERALS",
            .fontScale = 12.0f,
            .color     = glm::vec4{1.0f, 0.3f, 0.3f, 1.0f},
            .startPos  = glm::vec2{0.0f, 0.0f},
            .visible   = false
    }
    );
    registry.emplace<Position>(towerOverlay.insufficientFundsTextEntity, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(towerOverlay.insufficientFundsTextEntity);

    // Enhancer
    blueprints.enhancerBlueprint = registry.create();
    registry.emplace<SpriteRenderer>(blueprints.enhancerBlueprint, "base_enhancer", false);
    registry.emplace<Position>(blueprints.enhancerBlueprint, 0.0f, 0.0f);
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(blueprints.enhancerBlueprint);

    registry.patch<SpriteRenderer>(
        blueprints.enhancerBlueprint, [](SpriteRenderer& sprite) { sprite.tint = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f); }
    );

    // Create the preview entity instance
    previewEntity = blueprints.towerBlueprint;

    // Initialize buzzer state
    buzzer.buzzing = false;
}

BuildSystem::~BuildSystem()
{
    if (previewEntity != entt::null && registry.valid(previewEntity))
    {
        registry.destroy(previewEntity);
    }
    if (rangePreviewEntity != entt::null && registry.valid(rangePreviewEntity))
    {
        registry.destroy(rangePreviewEntity);
    }
}

void BuildSystem::update(float dt)
{
    // Update pulsating visual effects for placed enhancers  - no update inside enhancer system
    enhancerSystem.updateEnhancerEffects(dt);

    // Allow E-to-dismantle placed enhancers each frame
    enhancerSystem.handleEnhancerDestruction(dt);

    // Get the player entitites
    auto playerView = registry.view<Player, Position>();
    for (auto playerEntity: playerView)
    {
        auto& player    = playerView.get<Player>(playerEntity);
        auto& playerPos = playerView.get<Position>(playerEntity);

        // Check if the held item is an enhancer (has EnhancerHolder)
        const bool holdingEnhancer = player.heldItem
                                     != entt::null
                                     && registry.valid(player.heldItem)
                                     && registry.all_of<EnhancerHolder>(player.heldItem);

        // Swap the preview to match what the player is holding, if holding an enhancer go into build mode
        if (holdingEnhancer)
        {
            previewEntity = blueprints.enhancerBlueprint;
            registry.patch<Player>(playerEntity, [](Player& player) { player.inBuildMode = true; });
        }
        else
        {
            previewEntity = blueprints.towerBlueprint;
        }

        // Handle build mode
        if (player.inBuildMode)
        {
            // Show and update build preview based on player position and facing direction
            showPreview();
            updatePreview(playerPos, player.facingDir, holdingEnhancer);

            // Update floating overlay only for tower preview
            if (!holdingEnhancer && previewEntity == blueprints.towerBlueprint)
            {
                updateFloatingOverlay();
                // Show range
                const auto& p         = registry.get<Position>(previewEntity);
                const float baseRange = BaseModule::sBaseStats.attackRange;
                towerSystem.showRangePreviewAt(p.pos, baseRange);
            }
            else
            {
                hideFloatingOverlay();
                towerSystem.hideRangePreview();
            }

            if (holdingEnhancer)
            {
                if (player.dropItem)
                {
                    handleDropEnhancer(playerEntity);
                }
                else if (player.useItem)
                {
                    if (placeEnhancer(playerEntity))
                    {
                        DEBUG_PRINTLN("Enhancer placed successfully");
                        registry.patch<Player>(playerEntity, [](Player& player) { player.inBuildMode = false; });
                    }
                    registry.patch<Player>(playerEntity, [](Player& player) { player.useItem = false; });
                }
            }
            else
            {
                // Infufficent funds buzzer
                if (buzzing(dt))
                {
                    return;
                }

                // Handle tower placement
                if (player.placeTower)
                {
                    if (placeTower(true, playerEntity))
                    {
                        DEBUG_PRINTLN("Tower placed successfully");
                        registry.patch<Player>(playerEntity, [](Player& player) { player.inBuildMode = false; });
                        hideFloatingOverlay();
                        towerSystem.hideRangePreview();
                    }
                    registry.patch<Player>(playerEntity, [](Player& player) { player.placeTower = false; });
                }
            }
        }
        else
        {
            // Hide preview when not in build mode
            hidePreview();
            hideFloatingOverlay();
            towerSystem.hideRangePreview();
        }
    }
}

bool BuildSystem::placeTower(bool active, entt::entity playerEntity)
{
    auto&      previewPos = registry.get<Position>(previewEntity);
    glm::ivec2 gridPos    = gameGrid.worldToGrid(previewPos.pos);
    Player&    player     = registry.get<Player>(playerEntity);

    int towerCost = towerSystem.BASE_TOWER_PRICE;

    // build if enough minerals
    entt::entity gi = registry.view<GameInfo>().front();
    if (registry.get<GameInfo>(gi).mineralCount < towerCost)
    {
        DEBUG_PRINTLN("Not enough minerals to place tower!");
        triggerInsufficientFundsBuzzer();
        return false;
    }

    if (isValidTowerPlacement(gridPos))
    {
        // registry.patch<Player>(playerEntity, [towerCost](Player& player) { player.mineralCount -= towerCost; });
        registry.patch<GameInfo>(gi, [towerCost](GameInfo& gi) { gi.mineralCount -= towerCost; });
        entt::entity    tower    = towerSystem.createTower(previewPos.x, previewPos.y, active);
        Position const& towerPos = registry.get<Position>(tower);
        Audio::playSoundAt("tower_place", towerPos.pos, 0.6f);
        enhancerSystem.applyAllNearbyEnhancersToTower(tower);

        hidePreview();
        hideFloatingOverlay();
        return true;
    }

    return false;
}

bool BuildSystem::placeEnhancer(entt::entity playerEntity)
{
    auto&      previewPos = registry.get<Position>(previewEntity);
    glm::ivec2 gridPos    = gameGrid.worldToGrid(previewPos.pos);
    Player&    player     = registry.get<Player>(playerEntity);

    if (isValidEnhancerPlacement(gridPos))
    {
        if (enhancerSystem.placeEnhancerDown(previewPos.pos, player.heldItem))
        {
            entt::entity enhancerEntity = player.heldItem;
            handleDropEnhancer(playerEntity);
            registry.patch<Player>(playerEntity, [](Player& player) { player.heldItem = entt::null; });
            registry.destroy(enhancerEntity);
            hidePreview();
        }
        return true;
    }

    return false;
}

bool BuildSystem::isValidTowerPlacement(const glm::ivec2& gridPos)
{
    // Calculate the top-left corner of the area
    int startRow = gridPos.y - TOTAL_TOWER_FOOTPRINT / 2;
    int startCol = gridPos.x - TOTAL_TOWER_FOOTPRINT / 2;

    // Check the entire 5x5 area
    for (int row = 0; row < TOTAL_TOWER_FOOTPRINT; ++row)
    {
        for (int col = 0; col < TOTAL_TOWER_FOOTPRINT; ++col)
        {
            int currentRow = startRow + row;
            int currentCol = startCol + col;

            glm::ivec2 index(currentCol, currentRow);
            // Check if within map bounds
            if (!gameGrid.isIndexValid(index))
            {
                return false;
            }

            // Edge (periphery) of the footprint
            const bool isEdge =
                (row == 0 || row == (TOTAL_TOWER_FOOTPRINT - 1) || col == 0 || col == (TOTAL_TOWER_FOOTPRINT - 1));

            GridCell& cell = gameGrid.getCell(index);

            if (cell.terrain != WALKABLE)
            {
                return false;
            }

            // Allow enhancers on the periphery ring to not block tower placement
            if (cell.structure != entt::null)
            {
                const entt::entity occ = cell.structure;
                if (registry.valid(occ) && registry.all_of<PlacedEnhancer>(occ) && isEdge)
                {
                    continue;
                }

                return false;
            }
        }
    }

    return true;
}

bool BuildSystem::isValidEnhancerPlacement(const glm::ivec2& gridPos)
{
    // Check if within map bounds
    if (!gameGrid.isIndexValid(gridPos))
    {
        return false;
    }

    // Check if cell is occupied by a wall or another tower
    if (gameGrid.getCell(gridPos).terrain != WALKABLE || gameGrid.getCell(gridPos).structure != entt::null)
    {
        return false;
    }

    return true;
}

void BuildSystem::updatePreview(const Position& playerPos, Direction facing, bool holdingEnhancer)
{
    // Calculate position in front of player based on facing direction
    glm::vec2 offset;
    switch (facing)
    {
        case Direction::Up:
            offset = glm::vec2(0.0f, -PLACEMENT_DISTANCE);
            break;
        case Direction::Down:
            offset = glm::vec2(0.0f, PLACEMENT_DISTANCE);
            break;
        case Direction::Left:
            offset = glm::vec2(-PLACEMENT_DISTANCE, 0.0f);
            break;
        case Direction::Right:
            offset = glm::vec2(PLACEMENT_DISTANCE, 0.0f);
            break;
    }

    // Calculate world position for preview
    glm::vec2  previewWorldPos = playerPos.pos + offset;
    glm::ivec2 targetGridPos   = gameGrid.worldToGrid(previewWorldPos);

    glm::vec2 snappedPos = gameGrid.roundToCellCenter(previewWorldPos);
    bool      validTint  = true;

    if (holdingEnhancer)
    {
        entt::entity occ = entt::null;
        if (gameGrid.isIndexValid(targetGridPos))
        {
            occ = gameGrid.getCell(targetGridPos).structure;
        }

        const bool occupiedByTower = (occ != entt::null) && registry.valid(occ) && registry.all_of<Tower>(occ);

        if (occupiedByTower)
        {
            // Step from the player cell towards the tower.
            glm::ivec2 playerCell = gameGrid.worldToGrid(playerPos.pos);
            glm::ivec2 step{0, 0};
            switch (facing)
            {
                case Direction::Up:
                    step = {0, -1};
                    break;
                case Direction::Down:
                    step = {0, 1};
                    break;
                case Direction::Left:
                    step = {-1, 0};
                    break;
                case Direction::Right:
                    step = {1, 0};
                    break;
            }

            glm::ivec2 cursor  = playerCell + step;
            bool       found   = false;
            const int  maxScan = 12;

            for (int i = 0; i < maxScan; ++i)
            {
                if (!gameGrid.isIndexValid(cursor))
                    break;

                auto& cell = gameGrid.getCell(cursor);

                // Stop at tower, use the immediately previous cell (touching the tower)
                if (cell.structure
                    != entt::null
                    && registry.valid(cell.structure)
                    && registry.all_of<Tower>(cell.structure))
                {
                    glm::ivec2 prev = cursor - step;
                    if (gameGrid.isIndexValid(prev))
                    {
                        auto& prevCell = gameGrid.getCell(prev);
                        if (prevCell.terrain == WALKABLE && prevCell.structure == entt::null)
                        {
                            snappedPos = gameGrid.getCellCenter(prev);
                            validTint  = true;
                            found      = true;
                        }
                        else
                        {
                            validTint = false;
                        }
                    }
                    else
                    {
                        validTint = false;
                    }
                    break;
                }

                // If blocked by anything that's not tower do not snap
                if (cell.terrain != WALKABLE || (cell.structure != entt::null))
                {
                    validTint = false;
                    break;
                }

                cursor += step;
            }

            if (!found && validTint)
            {
                // If we never encountered a tower do not snap.
                validTint = false;
            }
        }
        else
        {
            validTint = isValidEnhancerPlacement(targetGridPos);
        }
    }
    else
    {
        snappedPos = gameGrid.roundToCellCenter(previewWorldPos);
        validTint  = isValidTowerPlacement(gameGrid.worldToGrid(previewWorldPos));
    }

    // Update preview entity position
    registry.patch<Position>(previewEntity, [snappedPos](Position& position) { position.pos = snappedPos; });
    registry.patch<Position>(previewEntity, [snappedPos](Position& position) { position.pos.x = snappedPos.x; });
    registry.patch<Position>(previewEntity, [snappedPos](Position& position) { position.pos.y = snappedPos.y; });

    // Change preview color to be red if placement is invalid
    if (!buzzer.buzzing)
    {
        if (holdingEnhancer)
        {
            registry.patch<SpriteRenderer>(
                previewEntity,
                [validTint](SpriteRenderer& sprite)
                {
                    sprite.tint = validTint ? glm::vec4(0.5f, 1.0f, 0.5f, 0.8f) : glm::vec4(1.0f, 0.5f, 0.5f, 0.8f);
                    sprite.bakeStrength = 0.7f;
                }
            );
            return;
        }

        registry.patch<SpriteRenderer>(
            previewEntity,
            [validTint](SpriteRenderer& sprite)
            {
                sprite.tint         = validTint ? glm::vec4(0.5f, 1.0f, 0.5f, 0.8f) : glm::vec4(1.0f, 0.5f, 0.5f, 0.8f);
                sprite.bakeStrength = 0.7f;
            }
        );
    }
}

void BuildSystem::handleDropEnhancer(entt::entity& playerEntity)
{
    Player&         player         = registry.get<Player>(playerEntity);
    EnhancerHolder& enhancerHolder = registry.get<EnhancerHolder>(player.heldItem);
    hidePreview();
    previewEntity = blueprints.towerBlueprint;

    if (player.inBuildMode)
    {
        registry.patch<Player>(playerEntity, [](Player& player) { player.inBuildMode = false; });
        hidePreview();
    }
}

void BuildSystem::triggerInsufficientFundsBuzzer()
{
    buzzer.buzzing             = true;
    buzzer.buzzerTimeRemaining = buzzer.BUZZER_DURATION;

    registry.patch<SpriteRenderer>(
        previewEntity, [this](SpriteRenderer& sprite) { sprite.tint = glm::vec4(1.0f, 0.0f, 0.0f, 0.5f); }
    );

    // Show warning text
    registry.patch<TextRenderer>(towerOverlay.insufficientFundsTextEntity, [](TextRenderer& t) { t.visible = true; });
}

bool BuildSystem::buzzing(float dt)
{
    if (buzzer.buzzing)
    {
        buzzer.buzzerTimeRemaining -= dt;

        if (buzzer.buzzerTimeRemaining <= 0.0f)
        {
            registry.patch<SpriteRenderer>(
                previewEntity, [this](SpriteRenderer& sprite) { sprite.tint = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f); }
            );

            registry.patch<TextRenderer>(
                towerOverlay.insufficientFundsTextEntity, [](TextRenderer& t) { t.visible = false; }
            );

            buzzer.buzzing = false;
            return false;
        }
        else
        {
            return true;
        }
    }
    return false;
}

void BuildSystem::showPreview()
{
    registry.patch<SpriteRenderer>(
        previewEntity,
        [](SpriteRenderer& sprite)
        {
            sprite.visible = true;
            sprite.opacity = 0.7;
        }
    );

    if (previewEntity == blueprints.towerBlueprint && registry.all_of<TextRenderer>(previewEntity))
    {
        registry.patch<TextRenderer>(previewEntity, [](TextRenderer& text) { text.visible = true; });
    }
    if (previewEntity == blueprints.towerBlueprint && !registry.all_of<Highlight>(blueprints.towerBlueprint))
    {
        registry.emplace<Highlight>(blueprints.towerBlueprint);
    }
}

void BuildSystem::hidePreview()
{
    registry.patch<SpriteRenderer>(previewEntity, [](SpriteRenderer& sprite) { sprite.visible = false; });

    if (previewEntity == blueprints.towerBlueprint && registry.all_of<TextRenderer>(previewEntity))
    {
        registry.patch<TextRenderer>(previewEntity, [](TextRenderer& text) { text.visible = false; });
    }
    if (registry.valid(blueprints.towerBlueprint) && registry.all_of<Highlight>(blueprints.towerBlueprint))
    {
        registry.remove<Highlight>(blueprints.towerBlueprint);
    }
}

void BuildSystem::updateFloatingOverlay()
{
    if (previewEntity != blueprints.towerBlueprint)
    {
        hideFloatingOverlay();
        return;
    }

    // Fetch tower base cost (update text each frame if dynamic)
    int mineralsCost = towerSystem.BASE_TOWER_PRICE;
    registry.patch<TextRenderer>(
        towerOverlay.mineralsTextEntity, [mineralsCost](TextRenderer& tr) { tr.text = std::to_string(mineralsCost); }
    );

    auto setPos = [this](entt::entity e, glm::vec2 p)
    {
        if (!registry.valid(e))
            return;
        registry.patch<Position>(e, [p](Position& pos) { pos.pos = p; });
    };

    auto&     preview = registry.get<Position>(previewEntity);
    glm::vec2 basePos(preview.x, preview.y);
    setPos(towerOverlay.mineralsIconEntity, basePos + MINERALS_ICON_OFFSET);
    setPos(towerOverlay.mineralsTextEntity, basePos + MINERALS_TEXT_OFFSET);
    setPos(towerOverlay.goopIconEntity, basePos + GOOP_ICON_OFFSET);
    setPos(towerOverlay.goopTextEntity, basePos + GOOP_TEXT_OFFSET);
    setPos(towerOverlay.insufficientFundsTextEntity, basePos + INSUFFICIENT_TEXT_OFF);

    // Ensure visibility
    registry.patch<SpriteRenderer>(towerOverlay.mineralsIconEntity, [](SpriteRenderer& s) { s.visible = true; });
    registry.patch<TextRenderer>(towerOverlay.mineralsTextEntity, [](TextRenderer& t) { t.visible = true; });
    registry.patch<SpriteRenderer>(towerOverlay.goopIconEntity, [](SpriteRenderer& s) { s.visible = true; });
    registry.patch<TextRenderer>(towerOverlay.goopTextEntity, [](TextRenderer& t) { t.visible = true; });
}

void BuildSystem::hideFloatingOverlay()
{
    auto hideSR = [this](entt::entity e)
    {
        if (registry.valid(e) && registry.all_of<SpriteRenderer>(e))
        {
            registry.patch<SpriteRenderer>(e, [](SpriteRenderer& s) { s.visible = false; });
        }
    };
    auto hideTR = [this](entt::entity e)
    {
        if (registry.valid(e) && registry.all_of<TextRenderer>(e))
        {
            registry.patch<TextRenderer>(e, [](TextRenderer& t) { t.visible = false; });
        }
    };
    hideSR(towerOverlay.mineralsIconEntity);
    hideTR(towerOverlay.mineralsTextEntity);
    hideSR(towerOverlay.goopIconEntity);
    hideTR(towerOverlay.goopTextEntity);
    hideTR(towerOverlay.insufficientFundsTextEntity);
}
