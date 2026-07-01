#include <iostream>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

#include "components.hpp"
#include "game_grid.hpp"
#include "glm/fwd.hpp"
#include "project_path.hpp"
#include "stb_image.h"

constexpr const glm::ivec4 WALL_COLOR{0xFF, 0xFF, 0xFF, 0xFF};
constexpr const glm::ivec4 HIVE_COLOR{0, 0, 0xFF, 0xFF};
constexpr const glm::ivec4 SPAWN_COLOR{0xFF, 0, 0, 0xFF};
constexpr const glm::ivec4 OOB_COLOR{0x80, 0x80, 0x80, 0xFF};

GameGrid::GameGrid(std::string filename, int cellWidth, int cellHeight, entt::registry& registry)
    : cellHeight(cellHeight)
    , cellWidth(cellWidth)
    , registry(registry)
    , hivePos({0.f, 0.f})
    , spawnPoints()
{
    loadMap(filename);
    // BUG:: Ground texture loading currently covers up highlights
    loadGroundTexture(filename);
}

void GameGrid::loadMap(std::string filename)
{
    std::string path   = PROJECT_SOURCE_DIR + std::string("assets/") + filename + std::string(".png");
    stbi_uc*    pixels = stbi_load(path.c_str(), &numRows, &numCols, nullptr, STBI_rgb_alpha);
    if (!pixels)
    {
        std::cerr << "Failed to load game map: " << std::endl;
    }
    else
    {
        std::cout << "Successfully loaded game map: " << std::endl;
    }

    cells = std::vector<GridCell>(numCols * numRows);

    int channels = STBI_rgb_alpha;

    for (int y = 0; y < numCols; ++y)
    {
        for (int x = 0; x < numRows; ++x)
        {
            int index = (y * numRows + x) * channels;

            unsigned char r = pixels[index + 0];
            unsigned char g = pixels[index + 1];
            unsigned char b = pixels[index + 2];
            unsigned char a = pixels[index + 3];
            glm::ivec4    cellColor{r, g, b, a};

            GridCell& cell = (*this).getCell(glm::ivec2(x, y));

            cell.row       = y;
            cell.col       = x;
            cell.structure = entt::null;

            // Only using red channel for now in collision map
            /*
            if (r > 128)
            {
                cell.terrain = SOLID; // non-walkable (1)

                glm::vec2 worldPos = getCellCenter(glm::ivec2(x, y));

                auto wallEntity = registry.create();
                registry.emplace<Position>(wallEntity, worldPos.x, worldPos.y);
                SpriteRenderer& spriteRenderer = registry.emplace<SpriteRenderer>(wallEntity, "wall", true);
                spriteRenderer.defaultNormal   = false;
                spriteRenderer.defaultHeight   = false;
                registry.emplace<RenderLayer<RenderLayer_World>>(wallEntity);
            }
            else
            {
                cell.terrain = WALKABLE; // walkable (0)
            }
            */
            if (cellColor == WALL_COLOR)
            {
                cell.terrain = SOLID;

                glm::vec2 worldPos = getCellCenter(glm::ivec2(x, y));

                auto wallEntity = registry.create();

                registry.emplace<Position>(wallEntity, worldPos.x, worldPos.y);
                auto& wall         = registry.emplace<SpriteRenderer>(wallEntity, "wall", true);
                wall.defaultNormal = false;
                wall.defaultHeight = false;
                registry.emplace<RenderLayer<RenderLayer_World>>(wallEntity);
            }
            else if (cellColor == HIVE_COLOR)
            {
                cell.terrain = SOLID;

                hivePos = getCellCenter(glm::ivec2(x, y));
            }
            else if (cellColor == SPAWN_COLOR)
            {
                cell.terrain = WALKABLE;

                glm::vec2 worldPos = getCellCenter(glm::ivec2(x, y));

                auto spawnEntity = registry.create();

                registry.emplace<Position>(spawnEntity, worldPos.x, worldPos.y);
                // TODO: uncomment when sprite exists
                registry.emplace<SpriteRenderer>(spawnEntity, "spawn_point", true);
                registry.emplace<RenderLayer<RenderLayer_OnGround>>(spawnEntity);
                registry.emplace<SpawnPoint>(spawnEntity);

                spawnPoints.push_back(spawnEntity);
            }
            else if (cellColor == OOB_COLOR)
            {
                cell.terrain = OOB;
            }
            else
            {
                cell.terrain = WALKABLE;
            }
        }
    }

    stbi_image_free(pixels);
}

void GameGrid::loadGroundTexture(std::string filename)
{
    auto ground = registry.create();
    registry.emplace<Position>(ground, 32 * 16.0f, 0.0f);
    registry.emplace<SpriteRenderer>(
        ground,
        SpriteRenderer{
            .spriteName = filename + "_ground_texture",
            .visible    = true,
            .scale      = glm::vec3(1.0f, 2.0f, 1.0f),
        }
    );
    registry.emplace<RenderLayer<RenderLayer_Ground>>(ground);
}

void GameGrid::trackEntities()

{
    clearEntities();

    auto view = registry.view<Motion>();
    for (auto entity: view)
    {
        Position&  pos       = registry.get<Position>(entity);
        glm::ivec2 gridIndex = worldToGrid(pos.pos);
        GridCell&  cell      = (*this).getCell(gridIndex);

        cell.entities.push_back(entity);
    }
}

void GameGrid::clearEntities()
{
    for (GridCell& cell: cells) { cell.entities.clear(); }
}

bool GameGrid::isIndexValid(glm::ivec2 index) const
{
    return (index.x >= 0 && index.x < numRows && index.y >= 0 && index.y < numCols);
}

glm::ivec2 GameGrid::worldToGrid(glm::vec2 worldPos)
{
    int col = static_cast<int>(std::floor(worldPos.x / cellWidth));
    int row = static_cast<int>(std::floor(worldPos.y / cellHeight));
    return glm::ivec2(col, row);
}

glm::vec2 GameGrid::roundToCellCenter(glm::vec2 worldPos)
{
    glm::ivec2 gridIndex = worldToGrid(worldPos);
    float      centerX   = (gridIndex.x + 0.5f) * cellWidth;
    float      centerY   = (gridIndex.y + 0.5f) * cellHeight;
    return glm::vec2(centerX, centerY);
}

glm::vec2 GameGrid::getCellCenter(glm::ivec2 index)
{
    float centerX = (index.x + 0.5f) * cellWidth;
    float centerY = (index.y + 0.5f) * cellHeight;
    return glm::vec2(centerX, centerY);
}

GridCell& GameGrid::getCell(glm::ivec2 index)
{
    if (index.x < 0 || index.x >= numRows || index.y < 0 || index.y >= numCols)
        throw std::out_of_range("GameGrid cell index out of range");

    return cells[index.y * numRows + index.x];
}
