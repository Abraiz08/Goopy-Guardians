#include "components.hpp"
#include "goop_system.hpp"
#include <iostream>
#include <game.hpp>
#include "game_grid.hpp"
#include "hive_system.hpp"

entt::entity HiveSystem::spawnHive(float x, float y)
{
    hiveEntity = registry.create();
    registry.emplace<Hive>(hiveEntity, 1);
    registry.emplace<Health>(hiveEntity, 100, 100);
    registry.emplace<HighlightBox>(hiveEntity, 5.0f, true);
    registry.emplace<TextRenderer>(
        hiveEntity,
        TextRenderer{
            .text      = "",
            .fontScale = 20.0f,
            .color     = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f},
            .startPos  = glm::vec2{-8.0f, -60.0f},
            .visible   = false
    }
    );
    // snap tower to grid center
    glm::vec2 snappedPos = gameGrid.roundToCellCenter(glm::vec2(x, y));
    std::cout << "Hive spawn requested at: (" << x << ", " << y << ")" << std::endl;
    std::cout << "Hive snapped to: (" << snappedPos.x << ", " << snappedPos.y << ")" << std::endl;

    registry.emplace<Position>(hiveEntity, snappedPos.x, snappedPos.y);
    registry.emplace<Dimensions>(hiveEntity, glm::ivec2{5, 5});
    registry.emplace<SpriteRenderer>(hiveEntity, "hive", true);
    registry.emplace<RenderLayer<RenderLayer_World>>(hiveEntity);
    // we now automatically deposit minerals when the player is looking at the hive
    registry.emplace<Interactable>(hiveEntity, InteractablePriority_Hive, "Minerals to Next Level: 0");
    registry.emplace<PointLight>(hiveEntity, 16.0f, glm::vec3(0.5, 1.0, 0.5), 0.0f, 100.0f);

    // add particles
    registry.emplace<SimpleColoredParticleEmitter>(
        hiveEntity,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {                                                         0.f,                              0.f},
                .emitDir           = {                                                         0.f,                            -50.f},
                .randomDirStrength = 5.f,
                .shape             = ParticleEmitterShape::Rect,
                .wh                = {                                                        60.f,                             60.f},
                .color =
                    {.start = {153.f / 255.f, 229.f / 255.f, 80.f / 255.f, 255.f}, .end = {1.0f, 1.0f, 1.0f, 100.f}},
                .totalLifetime = {                                                        0.1f,                            0.25f},
                .scaleMinMax   = {                                                        0.1f,                              8.f},
                .stopEmitting  = false,
                .waitToDestroy = std::chrono::duration<float>(0.25f),
                .maxParticles  = 3,
    }
        )
    );

    addToCollisionMap(hiveEntity);
    return hiveEntity;
}

void HiveSystem::update(float dt)
{
    unsigned int mineralCount   = registry.get<GameInfo>(registry.view<GameInfo>().front()).mineralCount;
    std::string  mineralsNeeded = std::to_string(goopSystem.mineralsToNextLevel(mineralCount));
    registry.patch<Interactable>(
        hiveEntity,
        [mineralsNeeded](Interactable& i) { i.interactableText = "Minerals to Next Level:" + mineralsNeeded; }
    );
}

void HiveSystem::updateHealth(int amount)
{
    entt::entity hive = registry.view<Hive>().front();
    registry.patch<Health>(hive, [amount](Health& health) { health.current += amount; });
}

void HiveSystem::addToCollisionMap(entt::entity& e)
{
    glm::ivec2 size = registry.get<Dimensions>(e).size;

    const auto& position = registry.get<Position>(e);
    // TODO: Use GameGrid functions
    glm::ivec2 gridCoords = gameGrid.worldToGrid(position.pos);
    GridCell   gridCell   = gameGrid.getCell(gridCoords);

    // Calculate the top-left corner of the 3x3 area centered at gridCoords
    int startRow = gridCoords.y - size.y / 2;
    int startCol = gridCoords.x - size.x / 2;

    // Mark the entire area as SOLID
    for (int row = 0; row < size.y; ++row)
    {
        for (int col = 0; col < size.x; ++col)
        {
            int currentRow = startRow + row;
            int currentCol = startCol + col;

            glm::ivec2 index(currentCol, currentRow);

            // Check if the cell is within bounds
            if (gameGrid.isIndexValid(index))
            {
                gameGrid.getCell(index).terrain   = SOLID;
                gameGrid.getCell(index).structure = e;
            }
        }
    }
}
