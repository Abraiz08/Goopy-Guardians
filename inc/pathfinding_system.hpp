#pragma once
#include <entt/entt.hpp>
#include <vector>
#include <queue>
#include "glm/glm.hpp"
#include "game_grid.hpp"
#include "coordinate_system.hpp"

// A* pathfinding system
// Calculates optimal path(s) through the collision grid (pixel-based) via populating PathfindingAStar components
class PathfindingSystem
{
public:
    PathfindingSystem(entt::registry& r, GameGrid& g);

    // Calculate A* path from start to goal (world coordinates)
    // Returns list of waypoints in world coordinates
    std::vector<glm::vec2> calculatePath(glm::vec2 startWorld, glm::vec2 goalWorld);

    // Update all entities with pathfinding components
    void update(float deltaTime);

private:
    entt::registry& registry;
    GameGrid&       gameGrid;

    // A* node for pathfinding
    struct Node
    {
        glm::ivec2 gridPos; // Grid coordinates
        float      gCost;   // Cost from start
        float      hCost;   // Heuristic cost to goal [Euclidean Distance used over Manhattan]

        float fCost() const { return gCost + hCost; }

        Node* parent;

        Node(glm::ivec2 pos, float g, float h, Node* p = nullptr)
            : gridPos(pos)
            , gCost(g)
            , hCost(h)
            , parent(p)
        {
        }
    };

    // Comparison for priority queue (min-heap based on fCost)
    struct NodeCompare
    {
        bool operator()(const Node* a, const Node* b) const { return a->fCost() > b->fCost(); }
    };

    // Helper functions
    float                   heuristic(glm::ivec2 a, glm::ivec2 b) const;
    std::vector<glm::ivec2> getNeighbors(glm::ivec2 pos) const;
    bool                    isWalkable(glm::ivec2 pos) const; // isTraversable i.e. grid tile is set to 0.
    std::vector<glm::vec2>  reconstructPath(Node* goalNode);
};
