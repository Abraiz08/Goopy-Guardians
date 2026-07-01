#include "pathfinding_system.hpp"
#include "game_grid.hpp"
#include "components.hpp"
#include "game.hpp"
#include <map>
#include <set>
#include <algorithm>
#include <iostream>
#include "macros.hpp"

// Helper to compare glm::ivec2 for usage in map and set; TODO: explore hash + namespace alteration
// Compare positions
struct Vec2Compare
{
    bool operator()(const glm::ivec2& a, const glm::ivec2& b) const
    {
        if (a.y != b.y)
            return a.y < b.y; // compare rows first
        return a.x < b.x;     // compare columns
    }
};

PathfindingSystem::PathfindingSystem(entt::registry& r, GameGrid& g)
    : registry(r)
    , gameGrid(g)
{
    // std::cout << "PathfindingSystem initialized" << std::endl;
    DEBUG_PRINTLN("PathfindingSystem initialized");
}

// Teminology/implementation notes:
// - A "node" is a grid tile with extra pathfinding info; a grid tile is a tile on the collision map; int based.
// - Grid coordinates -> integer positions in the collision map array intGrid2D forward declared inside the header
// - World coordinates -> float positions where entities actually exist in the game; used for enemy_movement_system to
// have smooth animation. But summarily, this is just a standard A* algorithm using C++ data strucures and a custom
// comparer Vec2Compare to avoid redundancy.

std::vector<glm::vec2> PathfindingSystem::calculatePath(glm::vec2 startWorld, glm::vec2 goalWorld)
{
    // Convert world coordinates to grid coordinates
    // TODO: Use GameGrid functions
    glm::ivec2 startGrid = gameGrid.worldToGrid(startWorld);
    glm::ivec2 goalGrid  = gameGrid.worldToGrid(goalWorld);

    // Check if start (and goal: latter is redundant for now) is (are) valid
    if (!isWalkable(startGrid))
    {
        std::cerr << "Start position is not walkable. [Indicates invalid spawn cordinates.]" << std::endl;
        return {};
    }

    // Goal adjustment: when goal is not walkable, find nearest walkable cell
    // Does not necessarily find the closest walkable tile, just a valid one.
    if (!isWalkable(goalGrid))
    {
        glm::ivec2 originalGoal  = goalGrid;
        bool       foundWalkable = false;
        int        within        = 1; // within 1 tile of goal (so check 8 tiles)
        int        checked       = 0;

        // Search in expanding concentric rings around the goal to find the closest walkable cell
        for (int radius = 1; radius <= within && !foundWalkable; ++radius)
        {
            for (int dy = -radius; dy <= radius && !foundWalkable; ++dy)
            {
                for (int dx = -radius; dx <= radius && !foundWalkable; ++dx)
                {
                    if (std::abs(dx) != radius && std::abs(dy) != radius)
                        continue;

                    glm::ivec2 candidateGoal = originalGoal + glm::ivec2(dx, dy);
                    if (gameGrid.isIndexValid(candidateGoal) && isWalkable(candidateGoal))
                    {
                        goalGrid      = candidateGoal;
                        foundWalkable = true;
                        // DEBUG_PRINTLN(
                        //     "[PathfindingSystem] Goal adjusted from SOLID (" << originalGoal.x << ", " <<
                        //     originalGoal.y
                        //                                                       << ") to walkable (" << goalGrid.x <<
                        //                                                       ", "
                        //                                                       << goalGrid.y << ")"
                        // );
                    }
                    checked++;
                }
            }
        }

        // DEBUG_PRINTLN("Checked " << checked << " tiles for walkable goal.");

        if (!foundWalkable)
        {
            DEBUG_PRINTLN("[PathfindingSystem] Goal is not walkable and no nearby walkable cell found.");
            DEBUG_PRINTLN("Goal world: (" << goalWorld.x << ", " << goalWorld.y << ")");
            DEBUG_PRINTLN("Goal grid: (" << originalGoal.x << ", " << originalGoal.y << ")");
            DEBUG_PRINTLN(
                "Terrain: " << gameGrid.getCell(originalGoal).terrain << " (0=WALKABLE, 1=SOLID, 2=SOLID_TO_PLAYER)"
            );
            return {};
        }
    }

    // Final validation: ensure goal is valid
    if (!gameGrid.isIndexValid(goalGrid))
    {
        DEBUG_PRINTLN("[PathfindingSystem] Goal index invalid: col, row: " << goalGrid.x << ", " << goalGrid.y);
        return {};
    }

    // A* algorithm - (somewhat) standard - start
    std::priority_queue<Node*, std::vector<Node*>, NodeCompare> openSet;
    std::set<glm::ivec2, Vec2Compare>                           closedSet; // Tracks visited positions
    std::map<glm::ivec2, Node*, Vec2Compare>                    allNodes;  // Map grid poss to nodes

    // Create start node
    Node* startNode = new Node(startGrid, 0.0f, heuristic(startGrid, goalGrid));
    openSet.push(startNode);
    allNodes[startGrid] = startNode;

    Node* goalNode = nullptr;

    while (!openSet.empty())
    { // while E nodes to evaluate
        // Get node with lowest fCost
        Node* current = openSet.top();
        openSet.pop();

        // Check if reached goal
        if (current->gridPos == goalGrid)
        {
            goalNode = current;
            break;
        }

        // Add to closed set; explored
        closedSet.insert(current->gridPos);

        // Check all neighbors
        for (glm::ivec2 neighborPos: getNeighbors(current->gridPos))
        {
            // Skip if already evaluated
            if (closedSet.find(neighborPos) != closedSet.end())
            {
                continue;
            }

            // Skip if not walkable
            if (!isWalkable(neighborPos))
            {
                continue;
            }

            // Calculate costs
            float tentativeGCost = current->gCost + 1.0f; // Presupposes uniform cost

            // Check if this path is better
            Node* neighbor = nullptr;
            auto  it       = allNodes.find(neighborPos);

            if (it == allNodes.end())
            {
                // New node
                neighbor = new Node(neighborPos, tentativeGCost, heuristic(neighborPos, goalGrid), current);
                allNodes[neighborPos] = neighbor;
                openSet.push(neighbor);
            }
            else
            {
                neighbor = it->second;
                if (tentativeGCost < neighbor->gCost)
                { // <= technically
                    // Better path found
                    neighbor->gCost  = tentativeGCost;
                    neighbor->parent = current;
                    openSet.push(neighbor); // Re-add with updated cost
                }
            }
        }
    }

    // Reconstruct path
    std::vector<glm::vec2> path;
    if (goalNode != nullptr)
    {
        path = reconstructPath(goalNode);
    }
    else
    {
        std::cerr << "No path found!" << std::endl;
        // -----------------------------------------------------------------------------------------------
        // --- Debugging for pathfinding on account of enumeration ---
        std::cerr << "A* explored " << closedSet.size() << " nodes but couldn't reach goal" << std::endl;
        std::cerr << "This means the path is blocked by SOLID terrain (probably)" << std::endl;

        // Check immediate neighbors of goal to help debug
        std::cout << "Neighbors of goal (" << goalGrid.x << ", " << goalGrid.y << "):" << std::endl;
        for (int dy = -1; dy <= 1; dy++)
        {
            for (int dx = -1; dx <= 1; dx++)
            {
                glm::ivec2 neighbor(goalGrid.x + dx, goalGrid.y + dy);
                if (gameGrid.isIndexValid(neighbor))
                {
                    int terrain = gameGrid.getCell(neighbor).terrain;
                    std::cout << "  (" << neighbor.x << ", " << neighbor.y << "): " << terrain;
                    if (dx == 0 && dy == 0)
                        std::cout << " <- GOAL";
                    std::cout << std::endl;
                }
            }
        }
        // --- End debugging ---
        // -----------------------------------------------------------------------------------------------
    }

    // Clean up allocated nodes
    for (auto& pair: allNodes) { delete pair.second; }

    return path;
    // A* end
}

// ---------------------------------- Abstracted helpers ----------------------------------

void PathfindingSystem::update(float deltaTime)
{
    // For now, this doesn't do anything
    // TODO: recalculate paths dynamically if needed; is just invocation of calculatePath
}

float PathfindingSystem::heuristic(glm::ivec2 a, glm::ivec2 b) const
{
    // Manhattan distance (good for grid-based movement)
    return static_cast<float>(abs(a.x - b.x) + abs(a.y - b.y));

    // Euclidean distance (straight-line distance) - better for diagonals, though computationally expensive
    // int dx = a.x - b.x;
    // int dy = a.y - b.y;
    // return std::sqrt(
    //     static_cast<float>(dx * dx + dy * dy)
    // ); // technically, the sqrt wouldn't be necessary if you relaxed the defintion of a heuristic
}

// always check if you should even add the neighbour (this check is performed inside the A* loop, also)
std::vector<glm::ivec2> PathfindingSystem::getNeighbors(glm::ivec2 pos) const
{
    std::vector<glm::ivec2> neighbors;

    // 4-directional movement (up, down, left, right)
    if (isWalkable(glm::ivec2(pos.x, pos.y - 1)))
    { // Up
        neighbors.push_back(glm::ivec2(pos.x, pos.y - 1));
    }
    if (isWalkable(glm::ivec2(pos.x, pos.y + 1)))
    { // Down
        neighbors.push_back(glm::ivec2(pos.x, pos.y + 1));
    }
    if (isWalkable(glm::ivec2(pos.x - 1, pos.y)))
    { // Left
        neighbors.push_back(glm::ivec2(pos.x - 1, pos.y));
    }
    if (isWalkable(glm::ivec2(pos.x + 1, pos.y)))
    { // Right
        neighbors.push_back(glm::ivec2(pos.x + 1, pos.y));
    }

    // updgrade to 8-directional movement
    // Top-left diagonal NW
    if (isWalkable(glm::ivec2(pos.x - 1, pos.y)) && isWalkable(glm::ivec2(pos.x, pos.y - 1)))
    {
        neighbors.push_back(glm::ivec2(pos.x - 1, pos.y - 1));
    }
    // Top-right diagonal NE
    if (isWalkable(glm::ivec2(pos.x + 1, pos.y)) && isWalkable(glm::ivec2(pos.x, pos.y - 1)))
    {
        neighbors.push_back(glm::ivec2(pos.x + 1, pos.y - 1));
    }
    // Bottom-left diagonal SW
    if (isWalkable(glm::ivec2(pos.x - 1, pos.y)) && isWalkable(glm::ivec2(pos.x, pos.y + 1)))
    {
        neighbors.push_back(glm::ivec2(pos.x - 1, pos.y + 1));
    }
    // Bottom-right diagonal SE
    if (isWalkable(glm::ivec2(pos.x + 1, pos.y)) && isWalkable(glm::ivec2(pos.x, pos.y + 1)))
    {
        neighbors.push_back(glm::ivec2(pos.x + 1, pos.y + 1));
    }

    return neighbors;
}

bool PathfindingSystem::isWalkable(glm::ivec2 pos) const
{
    // Check bounds
    if (!gameGrid.isIndexValid(pos))
    {
        return false;
    }

    // Check collision map
    // 0=WALKABLE: open terrain
    // 1=SOLID: walls/obstacles - blocks all
    // 2=SOLID_TO_PLAYER: blocks player only
    TerrainType terrain = gameGrid.getCell(glm::ivec2(pos.x, pos.y)).terrain;

    // Enemies can walk through WALKABLE and SOLID_TO_PLAYER terrain
    return terrain == WALKABLE || terrain == SOLID_TO_PLAYER;
}

// A* builds the initial path from the goal node (if it knew the best path, it wouldn't need to run)
std::vector<glm::vec2> PathfindingSystem::reconstructPath(Node* goalNode)
{
    std::vector<glm::vec2> path;
    Node*                  current = goalNode;

    // Trace back from goal to start
    while (current != nullptr)
    {
        // Convert grid position to world position (center of tile)
        glm::vec2 worldPos = gameGrid.getCellCenter(current->gridPos);
        path.push_back(worldPos);
        current = current->parent;
    }

    // Reverse path (start to goal)
    std::reverse(path.begin(), path.end());

    return path;
}
