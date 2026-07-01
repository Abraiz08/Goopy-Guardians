#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <vector>

enum TerrainType
{
    WALKABLE        = 0,
    SOLID           = 1,
    SOLID_TO_PLAYER = 2,
    OOB             = 3,
};

struct GridCell
{
    int       row;
    int       col;
    glm::vec2 worldPos;

    // Collision property
    TerrainType terrain;

    // Tower, enhancer or hive
    entt::entity structure;

    // List of mobile entities in this cell
    std::vector<entt::entity> entities;
};

class GameGrid
{
public:
    GameGrid(std::string filename, int cellWidth, int cellHeight, entt::registry& registry);

    void loadMap(std::string filename);
    void loadGroundTexture(std::string filename);

    GridCell& getCell(glm::ivec2 index);

    int getCellWidth() const { return cellWidth; }

    int getCellHeight() const { return cellHeight; }

    int getNumRows() const { return numRows; }

    int getNumCols() const { return numCols; }

    void trackEntities();

    bool       isIndexValid(glm::ivec2 index) const;
    glm::ivec2 worldToGrid(glm::vec2 worldPos);
    glm::vec2  roundToCellCenter(glm::vec2 worldPos);
    glm::vec2  getCellCenter(glm::ivec2 index);

    glm::vec2 getEggCenter() const
    {
        // return glm::vec2(getNumCols() * getCellWidth() / 2, getNumRows() * getCellHeight() / 2);
        return hivePos;
    } // TODO: implement --Grid should know where the egg is

    // Assumption is center of the map TODO: align with assumption. AT PRESENT IS INCORRECT. TODO: FIX (M3)

    inline std::vector<entt::entity>& getSpawnPoints() { return spawnPoints; }

private:
    entt::registry&           registry;
    glm::vec2                 hivePos;
    std::vector<entt::entity> spawnPoints;

    int cellHeight;
    int cellWidth;

    int numCols;
    int numRows;

    std::vector<GridCell> cells;

    void clearEntities();
};
