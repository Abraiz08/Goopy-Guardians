#include "enhancer_system.hpp"
#include "entt/entity/fwd.hpp"
#include "items/enhancer_item.hpp"
#include "components.hpp"
#include <cmath>
#include <iostream>
#include <map>
#include <vector>
#include "components.inl"
#include "audio_system.hpp"

entt::entity EnhancerSystem::spawnEnhancerItem(
    glm::vec2 worldPos, const TowerStats::towerModifiers& mods, Rarity rarity
)
{
    return EnhancerItem::spawnEnhancerItem(registry, worldPos, mods, rarity);
}

bool EnhancerSystem::placeEnhancerDown(glm::vec2 worldPos, entt::entity enhancerItemEntity)
{
    // Validate
    if (!registry.valid(enhancerItemEntity) || !registry.all_of<EnhancerHolder>(enhancerItemEntity))
    {
        return false;
    }

    glm::vec2  snappedPos = gameGrid.roundToCellCenter(worldPos);
    glm::ivec2 gridIdx    = gameGrid.worldToGrid(snappedPos);

    EnhancerHolder& enhancer = registry.get<EnhancerHolder>(enhancerItemEntity);

    entt::entity placedEnhancer = createPlacedEnhancer(snappedPos, gridIdx, enhancer);

    // Mark the grid cell as occupied by this enhancer
    addEnhancerToCollisionMap(placedEnhancer);

    // Apply buffs to nearby towers immediately
    applyBuffsAroundCell(gridIdx, placedEnhancer);

    return true;
}

void EnhancerSystem::applyBuffsAroundCell(glm::ivec2 gridIdx, const entt::entity enhancerEntity) const
{
    auto view = registry.view<Tower, Position>();
    for (auto e: view)
    {
        auto&                 pos      = view.get<Position>(e);
        PlacedEnhancer const& enhancer = registry.get<PlacedEnhancer>(enhancerEntity);
        glm::ivec2            tCenter  = gameGrid.worldToGrid(pos.pos);
        if (towerInEnhancerNeighborhood(tCenter, gridIdx))
        {
            registry.patch<TowerStats>(
                e,
                [&](TowerStats& t)
                {
                    t.modifiers += enhancer.modifiers;
                    t.manager.emplace(enhancerEntity);
                }
            );
        }
    }
}

void EnhancerSystem::applyAllNearbyEnhancersToTower(entt::entity tower) const
{
    if (!registry.valid(tower) || !registry.all_of<Tower, Position>(tower))
    {
        return;
    }
    const auto& pos     = registry.get<Position>(tower);
    glm::ivec2  tCenter = gameGrid.worldToGrid(pos.pos);

    auto                       enhancers = registry.view<PlacedEnhancer>();
    TowerStats::towerModifiers modifiers{};
    std::vector<entt::entity>  enhancersList;
    for (auto e: enhancers)
    {
        const auto& pe = enhancers.get<PlacedEnhancer>(e);
        if (towerInEnhancerNeighborhood(tCenter, pe.gridIndex))
        {
            modifiers += pe.modifiers;
            enhancersList.push_back(e);
        }
    }

    registry.patch<TowerStats>(
        tower,
        [&](TowerStats& t)
        {
            t.modifiers += modifiers;
            t.manager = TowerParticleEmitterManager(registry, tower, enhancersList);
        }
    );
}

entt::entity EnhancerSystem::createPlacedEnhancer(glm::vec2 snappedPos, glm::ivec2 gridIdx, EnhancerHolder& enhancer)
{
    // Create a new entity for the placed enhancer
    entt::entity placedEnhancer = registry.create();

    registry.emplace<Tag<Tag_Enhancer>>(placedEnhancer, "Placed Enhancer");
    registry.emplace<Position>(placedEnhancer, Position{.pos = snappedPos});

    // Get the base tint and make it more prominent for placed enhancers
    glm::vec4 baseTint      = getEnhancerTint(enhancer.modifiers, enhancer.rarity);
    glm::vec4 prominentTint = baseTint;

    // Brighten the color while respecting the original hue
    // prominentTint.r = glm::clamp(baseTint.r * 1.2f, 0.0f, 1.0f);
    // prominentTint.g = glm::clamp(baseTint.g * 1.2f, 0.0f, 1.0f);
    // prominentTint.b = glm::clamp(baseTint.b * 1.4f, 0.0f, 1.0f); // kept blue more cuz easy on the eyes
    // prominentTint.a = glm::clamp(baseTint.a + 0.2f, 0.0f, 1.0f); // Increase opacity

    auto& sr = registry.emplace<SpriteRenderer>(
        placedEnhancer,
        SpriteRenderer{
            .spriteName = "base_enhancer_placed", .visible = true, .tint = baseTint // tint = getEnhancerTint(...)
        }
    );
    sr.bakeStrength = 0.7;
    registry.emplace<PlacedEnhancer>(
        placedEnhancer, PlacedEnhancer{.gridIndex = gridIdx, .modifiers = enhancer.modifiers, .rarity = enhancer.rarity}
    );

    // Add eldritch effect component for pulsating visuals
    EldritchEffect effect;
    effect.originalTint = baseTint;
    effect.cachedTint   = baseTint; // init cache
    effect.elapsedTime  = 0.0f;
    effect.frameCounter = 0;
    registry.emplace<EldritchEffect>(placedEnhancer, effect);

    std::string interactableText = EnhancerItem::formatModifiers(enhancer.modifiers) + "\nHold @e_key@: Move";

    registry.emplace<Interactable>(placedEnhancer, InteractablePriority_Item, interactableText, false);

    // Render enhancers with towers
    registry.emplace<RenderLayer<RenderLayer_OnGround>>(placedEnhancer);

    registry.emplace_or_replace<HighlightBox>(placedEnhancer, 1.0f, false);

    registry.emplace<TextRenderer>(
        placedEnhancer,
        TextRenderer{
            .text      = "",
            .fontScale = 20.0f,
            .color     = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f},
            .startPos  = glm::vec2{-8.0f, -40.0f},
            .visible   = false
    }
    );

    Position const& enhancerPos = registry.get<Position>(placedEnhancer);
    Audio::playSoundAt("enhancer_place", enhancerPos.pos, 0.6f);

    // Rarity-based particle color
    auto rarityParticleColor = [](Rarity r) -> glm::vec4
    {
        switch (r)
        {
            case Rarity::Common:
                return glm::vec4(1.f, 1.f, 1.f, 1.f); // white
            case Rarity::Uncommon:
                return glm::vec4(0.2f, 0.8f, 0.2f, 1.f); // green
            case Rarity::Rare:
                return glm::vec4(0.2f, 0.4f, 1.0f, 1.f); // blue
            case Rarity::Epic:
            case Rarity::Legendary:
                return glm::vec4(0.6f, 0.3f, 0.8f, 1.f); // purple
            default:
                return glm::vec4(1.f, 1.f, 1.f, 1.f);
        }
    };

    glm::vec4 particleEnd = rarityParticleColor(enhancer.rarity);

    registry.emplace<SimpleColoredParticleEmitter>(
        placedEnhancer,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {0.f, 0.f},
                .emitDir           = {0.f, -10.f},
                .randomDirStrength = 5.f,
                .shape             = ParticleEmitterShape::Rect,
                .wh                = {20.f, 25.f},
                .color =
                    {.start = EnhancerSystem::getEnhancerTint(enhancer.modifiers, enhancer.rarity), .end = particleEnd},
                .totalLifetime = {0.1f, 0.25f},
                .scaleMinMax   = {0.1f, 5.f},
                .stopEmitting  = false,
                .waitToDestroy = std::chrono::duration<float>(0.25f),
                .maxParticles  = 6,
    }
        )
    );

    // progress bar for enhancer moving
    entt::entity barBackground = registry.create();
    registry.emplace<SpriteRenderer>(barBackground, "progress_bar", false);
    registry.emplace<Position>(
        barBackground, enhancerPos.pos.x + PROGRESS_BAR_OFFSET.x, enhancerPos.pos.y + PROGRESS_BAR_OFFSET.y
    );
    registry.emplace<RenderLayer<RenderLayer_WorldUIText>>(barBackground);
    entt::entity bar = registry.create();
    registry.emplace<SpriteRenderer>(bar, "green_pixel", false, glm::vec3(24.0f, 2.0f, 1.0f));
    registry.emplace<Position>(
        bar, enhancerPos.pos.x + PROGRESS_BAR_OFFSET.x - 12.0f, enhancerPos.pos.y + PROGRESS_BAR_OFFSET.y
    );
    registry.emplace<RenderLayer<RenderLayer_WorldUI>>(bar);
    registry.emplace<ProgressBar>(placedEnhancer, barBackground, bar);

    return placedEnhancer;
}

void EnhancerSystem::handleEnhancerDestruction(float dt)
{
    auto playerView = registry.view<Player, Position>();
    for (auto playerEntity: playerView)
    {
        auto& player = playerView.get<Player>(playerEntity);

        // Must be holding E and looking at a placed enhancer
        if (!(player.deconstructingEnhancer)
            || player.lookingAt
            == entt::null
            || !registry.all_of<PlacedEnhancer>(player.lookingAt))
        {
            enhancerDestructionTimer = 0.0f;
            if (pbToHide != nullptr)
            {
                registry.patch<SpriteRenderer>(pbToHide->bar, [](SpriteRenderer& sr) { sr.visible = false; });
                registry.patch<SpriteRenderer>(pbToHide->barBackground, [](SpriteRenderer& sr) { sr.visible = false; });
                pbToHide = nullptr;
            }
            continue;
        }
        entt::entity enhancer    = player.lookingAt;
        ProgressBar& progressBar = registry.get<ProgressBar>(enhancer);
        pbToHide                 = &progressBar;

        enhancerDestructionTimer += dt;

        // destruction progress bar
        float scale = MAX_PROGRESS_BAR_LENGTH * (enhancerDestructionTimer / ENHANCER_DESTRUCTION_TIME);
        registry.patch<SpriteRenderer>(
            progressBar.bar,
            [scale](SpriteRenderer& sr)
            {
                sr.scale   = glm::vec3(scale, 2.0f, 1.0f);
                sr.visible = true;
            }
        );
        registry.patch<SpriteRenderer>(progressBar.barBackground, [](SpriteRenderer& sr) { sr.visible = true; });

        if (enhancerDestructionTimer >= ENHANCER_DESTRUCTION_TIME)
        {
            enhancerDestructionTimer = 0.0f;

            // capture data before destroy
            const auto& pe           = registry.get<PlacedEnhancer>(enhancer);
            glm::ivec2  enhancerCell = pe.gridIndex;
            const auto& pos          = registry.get<Position>(enhancer);
            glm::vec2   dropPos      = pos.pos;
            auto        mods         = pe.modifiers;
            auto        rarity       = pe.rarity;

            pbToHide = nullptr;
            registry.destroy(progressBar.bar);
            registry.destroy(progressBar.barBackground);
            registry.destroy(enhancer);

            // spawn enhancer item with same stats/rarity
            spawnEnhancerItem(dropPos, mods, rarity);

            player.lookingAt              = entt::null;
            player.deconstructingEnhancer = false;

            // Recompute modifiers for towers in neighborhood
            auto towerView = registry.view<Tower, Position>();
            for (auto tower: towerView)
            {
                const auto& tpos    = towerView.get<Position>(tower);
                glm::ivec2  tCenter = gameGrid.worldToGrid(tpos.pos);
                if (towerInEnhancerNeighborhood(tCenter, enhancerCell))
                {
                    recomputeEnhancerModifiersForTower(tower);
                }
            }
        }
    }
}

void EnhancerSystem::addEnhancerToCollisionMap(entt::entity& enhancer)
{
    glm::ivec2 enhancerSize = glm::ivec2(1, 1); // Example enhancer size in grid cells

    const auto& position   = registry.get<Position>(enhancer);
    glm::ivec2  gridCoords = gameGrid.worldToGrid(position.pos);

    // Mark the cell as enhancer
    if (gameGrid.isIndexValid(gridCoords))
    {
        gameGrid.getCell(gridCoords).structure = enhancer;
    }
}

bool EnhancerSystem::towerInEnhancerNeighborhood(glm::ivec2 towerCenter, glm::ivec2 enhancerCell)
{
    int dx = std::abs(towerCenter.x - enhancerCell.x);
    int dy = std::abs(towerCenter.y - enhancerCell.y);
    return (dx <= 2) && (dy <= 2);
}

void EnhancerSystem::removeEnhancerFromCollisionMap(entt::entity& enhancer)
{
    const auto& position   = registry.get<Position>(enhancer);
    glm::ivec2  gridCoords = gameGrid.worldToGrid(position.pos);

    if (gameGrid.isIndexValid(gridCoords))
    {
        auto& cell = gameGrid.getCell(gridCoords);
        if (cell.structure == enhancer)
        {
            cell.structure = entt::null;
        }
    }
}

void EnhancerSystem::recomputeEnhancerModifiersForTower(entt::entity tower) const
{
    if (!registry.valid(tower) || !registry.all_of<Tower, Position>(tower))
    {
        return;
    }

    const auto& pos     = registry.get<Position>(tower);
    glm::ivec2  tCenter = gameGrid.worldToGrid(pos.pos);

    TowerStats::towerModifiers total{};
    auto                       enhancers = registry.view<PlacedEnhancer>();
    std::vector<entt::entity>  enhancerList{};
    for (auto e: enhancers)
    {
        const auto& pe = enhancers.get<PlacedEnhancer>(e);
        if (towerInEnhancerNeighborhood(tCenter, pe.gridIndex))
        {
            total += pe.modifiers;
            enhancerList.push_back(e);
        }
    }

    registry.patch<TowerStats>(
        tower,
        [&](TowerStats& t)
        {
            t.modifiers = total;
            t.manager   = TowerParticleEmitterManager(registry, tower, enhancerList);
        }
    );
}

void EnhancerSystem::updateEnhancerEffects(float dt)
{
    auto enhancerView = registry.view<PlacedEnhancer, SpriteRenderer>();

    for (auto enhancer: enhancerView)
    {
        auto [placedData, sprite] = enhancerView.get<PlacedEnhancer, SpriteRenderer>(enhancer);

        // Add eldritch component if not present
        if (!registry.all_of<EldritchEffect>(enhancer))
        {
            EldritchEffect effect;
            effect.originalTint = sprite.tint;
            effect.cachedTint   = sprite.tint;
            effect.elapsedTime  = 0.0f;
            effect.frameCounter = 0;
            registry.emplace<EldritchEffect>(enhancer, effect);
        }

        // Update eldritch effect
        auto& effect = registry.get<EldritchEffect>(enhancer);
        effect.elapsedTime += dt;
        effect.frameCounter++;

        // Optimization: Only recalculate trig functions every 3rd frame
        if (effect.frameCounter % 3 == 0)
        {
            float time = effect.elapsedTime * 5.0f;

            glm::vec3 baseColor = glm::vec3(effect.originalTint);

            float intensity = 0.3f + 0.4f * std::abs(std::sin(time * 0.3f));

            // Cache the computed tint
            effect.cachedTint = glm::vec4(baseColor, intensity);
        }

        // Apply cached tint every frame (opt assignment)
        sprite.tint = effect.cachedTint;
    }
}

void EnhancerSystem::enhancerDestructionCleanup(entt::registry& registry, entt::entity enhancer)
{
    removeEnhancerFromCollisionMap(enhancer);
}
