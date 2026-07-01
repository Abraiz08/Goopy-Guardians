#pragma once
#include <vector>
#include <string>
#include <glm/glm.hpp>

// triangle face for collision detection
struct Face
{
    glm::vec2 v1;
    glm::vec2 v2;
    glm::vec2 v3;
};

// simple 2D collision mesh loaded from OBJ files
struct CollisionMesh
{
    std::vector<glm::vec2> vertices; // 2D vertices for collision
    std::vector<uint16_t>  indices;  // face indices (triangles)
    glm::vec2              size;     // bounding box size

    // load vertices and faces from OBJ file (only extracts x,y positions)
    bool loadFromOBJ(const std::string& obj_path);

    // transform vertices to world space
    std::vector<glm::vec2> getTransformedVertices(glm::vec2 position, glm::vec2 scale, float rotation) const;

    // create faces from transformed vertices and indices
    std::vector<Face> createFaces(const std::vector<glm::vec2>& worldVertices) const;

    // check if any vertex is inside a box (AABB collision)
    bool intersectsBox(
        glm::vec2 position, glm::vec2 scale, float rotation, glm::vec2 boxCenter, glm::vec2 boxSize
    ) const;
};
