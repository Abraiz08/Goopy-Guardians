#include "coordinate_system.hpp"
#include <algorithm> // For std::clamp

CoordinateSystem::CoordinateSystem(int gridRows, int gridCols, float tileSize)
    : gridRows(gridRows)
    , gridCols(gridCols)
    , tileSize(tileSize)
    , worldWidth(gridCols * tileSize)
    , worldHeight(gridRows * tileSize)
{
}

glm::vec2 CoordinateSystem::gridToWorld(int row, int col)
{
    // Grid (0,0) is top-left [pixels]
    // World (0,0) is center [float]

    // Calculate position from top-left corner (doesn't account for centrality yet)
    float worldX = col * tileSize;
    float worldY = row * tileSize;

    // Offset to "center" the coordinate system (account for neg now)
    worldX -= worldWidth / 2.0f;
    worldY = (worldHeight / 2.0f) - worldY; // Flip Y-axis (and centralise)

    return glm::vec2(worldX, worldY);
}

glm::vec2 CoordinateSystem::gridToWorld(glm::ivec2 gridPos)
{
    return gridToWorld(gridPos.y, gridPos.x); // y=row; x=col
}

glm::ivec2 CoordinateSystem::worldToGrid(float x, float y)
{
    // Grid (0,0) is top-left [pixels]
    // World (0,0) is center [float]

    // Offset from center to top-left
    float gridX = x + (worldWidth / 2.0f);
    float gridY = (worldHeight / 2.0f) - y; // Flip Y

    // Convert to grid cell indices; NOTE: should test for possible rounding but I think not necessary
    int col = static_cast<int>(gridX / tileSize);
    int row = static_cast<int>(gridY / tileSize);

    // Clamp to valid range (as indices are int-based and don't want out of bounds error).
    col = std::clamp(col, 0, gridCols - 1);
    row = std::clamp(row, 0, gridRows - 1);

    return glm::ivec2(col, row); // x=col; y=row
}

glm::ivec2 CoordinateSystem::worldToGrid(glm::vec2 worldPos)
{
    return worldToGrid(worldPos.x, worldPos.y);
}

// get to the (world-coordinates) center of the tile
glm::vec2 CoordinateSystem::gridCenterToWorld(int row, int col)
{
    // Get top-left corner of cell
    glm::vec2 topLeft = gridToWorld(row, col);

    // Add half tile size to get center; e.g. pixel is 16.0f so 16/2 = 8.0f
    return topLeft + glm::vec2(tileSize / 2.0f, -tileSize / 2.0f); // flip Y
}

// check if the grid position is valid
bool CoordinateSystem::isValidGridPos(int row, int col)
{
    // std::cout << gridRows << " " << gridCols << "\n";
    return row >= 0 && row < gridRows && col >= 0 && col < gridCols;
}

// Note: ivec2(x, y) = ivec2(col, row) because x=col, y=row -- is opposite to above overload
bool CoordinateSystem::isValidGridPos(glm::ivec2 gridPos)
{
    return isValidGridPos(gridPos.y, gridPos.x); // y=row, x=col
}
