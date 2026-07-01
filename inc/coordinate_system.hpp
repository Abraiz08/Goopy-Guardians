#pragma once
#include "glm/glm.hpp"
#include <vector>
#include <iostream>

// Utility class for converting between grid and world coordinates
//
// Grid coordinates: Top-left origin (0,0), integer-based (in array), used for collision map (and sprite overlap)
// World coordinates: Center origin (0,0), float-based (with int casting), used for entity positions
//
// Grid: 23 rows × 40 cols (22.5 rows × 40 cols with rounding up)
// World: 640x360 units (from -320 to +320 X, -180 to +180 Y)
// Tile size: 16×16 units per grid cell (Note: this could be abstacted if the tile size needs to change)

class CoordinateSystem
{
private:
    int   gridRows;
    int   gridCols;
    float tileSize; // size of each tile in the grid (in pixels)
    float worldWidth;
    float worldHeight;

    // List of valid spawn coordinates (grid positions where collision map index lookup != 1)
    std::vector<glm::ivec2> validSpawnCoordinates;

public:
    CoordinateSystem(int gridRows, int gridCols, float tileSize = 16.0f);

    // Convert grid cell (row, col) to world position (x, y)
    glm::vec2 gridToWorld(int row, int col);
    glm::vec2 gridToWorld(glm::ivec2 gridPos); // int vector

    // Convert world position (x, y) to grid cell (row, col)
    glm::ivec2 worldToGrid(float x, float y);
    glm::ivec2 worldToGrid(glm::vec2 worldPos); // float vector

    // Get world position of grid cell center
    glm::vec2 gridCenterToWorld(int row, int col);

    // Check if grid coordinates are valid; bound checking
    bool isValidGridPos(int row, int col);
    bool isValidGridPos(glm::ivec2 gridPos);

    // Getters; for compartmentalisation
    int getGridRows() { return gridRows; }

    int getGridCols() { return gridCols; }

    float getTileSize()
    { // 16.0f by default
        return tileSize;
    }

    float getWorldWidth()
    { // 640.0f for present implementation
        return worldWidth;
    }

    float getWorldHeight()
    { // 360.0f for for present implementation
        return worldHeight;
    }

    // Calculate and store valid spawn coordinates from collision map
    // collisionMap(row, col) returns 1 for walls, 0 for walkable (ref implementation inside Game.cpp)
    template<typename CollisionMapType> // template so as to allow extensability for future versions
    void calculateValidSpawnCoordinates(const CollisionMapType& collisionMap) // located here for compiler issues
    {
        validSpawnCoordinates.clear();

        // Run thru all grid poss
        for (int row = 0; row < gridRows; ++row)
        {
            for (int col = 0; col < gridCols; ++col)
            {
                // Check if this position is walkable/traversable (collision map value != 1)
                if (collisionMap(row, col) != 1)
                {
                    // Store as valid spawn coordinate (col=x, row=y)
                    validSpawnCoordinates.push_back(glm::ivec2(col, row));
                }
            }
        }

        std::cout
            << "Found "
            << validSpawnCoordinates.size()
            << " and stored all valid spawn coordinates."
            << std::endl;
    }

    // Return list of valid spawn coordinates; const as we don't these modified (for now at the very least)
    const std::vector<glm::ivec2>& getValidSpawnCoordinates() const { return validSpawnCoordinates; }
};
