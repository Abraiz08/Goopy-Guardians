#include "collision_mesh.hpp"
#include <iostream>
#include <cstring>
#include <cmath>

// disable warnings about fscanf and fopen on Windows
#ifdef _MSC_VER
    #pragma warning(disable : 4996)
#endif

bool CollisionMesh::loadFromOBJ(const std::string& obj_path)
{
    printf("Loading collision mesh from OBJ: %s\n", obj_path.c_str());

    std::vector<glm::vec3> temp_vertices;
    std::vector<uint16_t>  temp_indices;
    std::vector<uint16_t>  normal_indices; // not used but needed for parsing

    FILE* file = fopen(obj_path.c_str(), "r");
    if (file == NULL)
    {
        std::cerr << "Failed to open OBJ file: " << obj_path << std::endl;
        return false;
    }

    while (true)
    {
        char lineHeader[128];
        int  res = fscanf(file, "%s", lineHeader);
        if (res == EOF)
            break;

        if (strcmp(lineHeader, "v") == 0)
        {
            // read vertex position (ignore color if present)
            glm::vec3 vertex;
            fscanf(file, "%f %f %f", &vertex.x, &vertex.y, &vertex.z);
            temp_vertices.push_back(vertex);
        }
        else if (strcmp(lineHeader, "f") == 0)
        {
            unsigned int vertexIndex[3], normalIndex[3], uvIndex[3];

            int matches = fscanf(file, "%d %d %d\n", &vertexIndex[0], &vertexIndex[1], &vertexIndex[2]);
            if (matches == 1) // try again
            {
                // note first vertex index is already consumed by the first fscanf call (match ==1) since it aborts on
                // the first error
                matches = fscanf(
                    file,
                    "//%d %d//%d %d//%d\n",
                    &normalIndex[0],
                    &vertexIndex[1],
                    &normalIndex[1],
                    &vertexIndex[2],
                    &normalIndex[2]
                );
                if (matches != 5) // try again
                {
                    matches = fscanf(
                        file,
                        "%d/%d %d/%d/%d %d/%d/%d\n",
                        &uvIndex[0],
                        &normalIndex[0],
                        &vertexIndex[1],
                        &uvIndex[1],
                        &normalIndex[1],
                        &vertexIndex[2],
                        &uvIndex[2],
                        &normalIndex[2]
                    );
                    if (matches != 8)
                    {
                        printf("File can't be read by our simple parser :-( Try exporting with other options\n");
                        fclose(file);
                        return false;
                    }
                }
            }

            // -1 since .obj starts counting at 1 and OpenGL starts at 0
            temp_indices.push_back((uint16_t)vertexIndex[0] - 1);
            temp_indices.push_back((uint16_t)vertexIndex[1] - 1);
            temp_indices.push_back((uint16_t)vertexIndex[2] - 1);
        }
        else
        {
            // skip other lines
            char buffer[1000];
            fgets(buffer, 1000, file);
        }
    }

    fclose(file);

    if (temp_vertices.empty())
    {
        std::cerr << "No vertices loaded from OBJ file." << std::endl;
        return false;
    }

    // compute bounding box
    glm::vec3 max_pos(-99999.f);
    glm::vec3 min_pos(99999.f);

    for (const glm::vec3& v: temp_vertices)
    {
        max_pos = glm::max(max_pos, v);
        min_pos = glm::min(min_pos, v);
    }

    glm::vec3 size3d = max_pos - min_pos;
    size             = glm::vec2(size3d.x, size3d.y);

    // normalize to -0.5 to 0.5 range and extract 2D positions
    for (const glm::vec3& v: temp_vertices)
    {
        glm::vec3 normalized = ((v - min_pos) / size3d) - glm::vec3(0.5f);
        vertices.push_back(glm::vec2(normalized.x, normalized.y));
    }

    // store face indices
    indices = temp_indices;

    printf(
        "Loaded %zu vertices and %zu indices (%zu triangles) for collision\n",
        vertices.size(),
        indices.size(),
        indices.size() / 3
    );
    return true;
}

std::vector<glm::vec2> CollisionMesh::getTransformedVertices(glm::vec2 position, glm::vec2 scale, float rotation) const
{
    std::vector<glm::vec2> transformed;
    transformed.reserve(vertices.size());

    float cos_angle = std::cos(rotation);
    float sin_angle = std::sin(rotation);

    for (const glm::vec2& vertex: vertices)
    {
        // scale
        glm::vec2 scaled = vertex * scale;

        // rotate
        glm::vec2 rotated(scaled.x * cos_angle - scaled.y * sin_angle, scaled.x * sin_angle + scaled.y * cos_angle);

        // translate
        transformed.push_back(rotated + position);
    }

    return transformed;
}

std::vector<Face> CollisionMesh::createFaces(const std::vector<glm::vec2>& worldVertices) const
{
    std::vector<Face> faces;

    // create faces from vertex indices (f lines from obj file)
    for (size_t i = 0; i + 2 < indices.size(); i += 3)
    {
        uint16_t idx1 = indices[i];
        uint16_t idx2 = indices[i + 1];
        uint16_t idx3 = indices[i + 2];

        if (idx1 < worldVertices.size() && idx2 < worldVertices.size() && idx3 < worldVertices.size())
        {
            Face face;
            face.v1 = worldVertices[idx1];
            face.v2 = worldVertices[idx2];
            face.v3 = worldVertices[idx3];

            faces.push_back(face);
        }
    }

    return faces;
}

bool CollisionMesh::intersectsBox(
    glm::vec2 position, glm::vec2 scale, float rotation, glm::vec2 boxCenter, glm::vec2 boxSize
) const
{
    // get transformed vertices in world space
    std::vector<glm::vec2> worldVerts = getTransformedVertices(position, scale, rotation);

    // calculate box bounds
    glm::vec2 boxMin = boxCenter - boxSize * 0.5f;
    glm::vec2 boxMax = boxCenter + boxSize * 0.5f;

    // check if any vertex is inside the box
    for (const glm::vec2& vertex: worldVerts)
    {
        if (vertex.x >= boxMin.x && vertex.x <= boxMax.x && vertex.y >= boxMin.y && vertex.y <= boxMax.y)
        {
            return true;
        }
    }

    return false;
}
