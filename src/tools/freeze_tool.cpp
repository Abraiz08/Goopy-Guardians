#include "tools/freeze_tool.hpp"
#include "collision_mesh.hpp"
#include "holding_system.inl"
#include <entt/entt.hpp>
#include "components.hpp"
#include <glm/glm.hpp>
#include <cmath>
#include "project_path.hpp"
#include <audio_system.hpp>
#include <sstream>

FreezeToolItem FreezeToolItem::sFreezeToolItem{};
CollisionMesh* FreezeToolItem::sConeMesh      = nullptr;
entt::entity   FreezeToolItem::sPreviewEntity = entt::null;

bool FreezeToolItem::canUse(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    // check if cooldown has elapsed
    bool canUse = r.get<FreezeToolCooldown>(item).timeSinceLastUse >= COOLDOWN;
    return canUse;
}

void FreezeToolItem::onUse(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    // reset cooldown
    r.patch<FreezeToolCooldown>(item, [](FreezeToolCooldown& cd) { cd.timeSinceLastUse = 0.f; });

    // Save original tint and set to red when cooldown
    if (r.all_of<SpriteRenderer>(item))
    {
        SpriteRenderer const& sr = r.get<SpriteRenderer>(item);
        r.patch<FreezeToolCooldown>(item, [&sr](FreezeToolCooldown& cd) { cd.originalTint = sr.tint; });
        r.patch<SpriteRenderer>(item, [](SpriteRenderer& sr) { sr.tint = {0.75f, 0.5f, 0.5f, 1.0f}; });
    }

    Player const&   player    = r.get<Player>(playerEntity);
    Position const& playerPos = r.get<Position>(playerEntity);

    // get player facing direction
    glm::vec2 facingDirection = directionToVec2(player.facingDir);

    printf(
        "[FREEZE DEBUG] Freeze tool activated at position (%.2f, %.2f), direction (%.2f, %.2f)\n",
        playerPos.pos.x,
        playerPos.pos.y,
        facingDirection.x,
        facingDirection.y
    );

    // spawn freeze cone offset in front of player
    float spawnOffset = 50.0f;

    // negate Y offset to make cone face correctly
    glm::vec2 offset   = glm::vec2(facingDirection.x, -facingDirection.y) * spawnOffset;
    glm::vec2 spawnPos = playerPos.pos + offset;

    printf(
        "[FREEZE DEBUG] Spawn offset: (%.2f, %.2f), spawn position: (%.2f, %.2f)\n",
        offset.x,
        offset.y,
        spawnPos.x,
        spawnPos.y
    );

    glm::vec2       coneScale  = glm::vec2(100.0f, 100.0f);
    entt::entity    coneEntity = spawnFreezeCone(r, spawnPos, coneScale, facingDirection);
    Position const& conePos    = r.get<Position>(coneEntity);
    Audio::playSoundAt("freeze_gun", conePos.pos, 0.6f);

    // TODO: add visual effect for cone area
    // TODO: add audio feedback for freeze activation
}

void FreezeToolItem::onUpdateHeld(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    Player const& player = r.get<Player>(playerEntity);

    // hide preview if player is dropping the item
    if (player.dropItem)
    {
        printf("[FREEZE DEBUG] Player is dropping item, hiding preview\n");
        hidePreview(r);
        return;
    }

    // show and update preview while item is held
    showPreview(r);
    updatePreview(r, playerEntity);
}

void FreezeToolItem::onUpdate(float dt, entt::registry& r, entt::entity item)
{
    bool wasOnCooldown = r.get<FreezeToolCooldown>(item).timeSinceLastUse < COOLDOWN;

    // update cooldown timer
    FreezeToolCooldown const& cd =
        r.patch<FreezeToolCooldown>(item, [dt](FreezeToolCooldown& cd) { cd.timeSinceLastUse += dt; });

    // update info text
    r.patch<Interactable>(
        item,
        [&cd](Interactable& i)
        {
            std::stringstream ss;
            ss << "Freeze Gun\nFreezes enemies in the cone\nE to use\n";
            if (cd.timeSinceLastUse >= COOLDOWN)
                ss << "Ready";
            else
                ss << "Cooldown: " << COOLDOWN - cd.timeSinceLastUse;

            i.interactableText = ss.str();
        }
    );

    // Restore original tint when cooldown completes
    bool isNowOffCooldown = cd.timeSinceLastUse >= COOLDOWN;

    if (wasOnCooldown && isNowOffCooldown && r.all_of<SpriteRenderer>(item))
    {
        glm::vec4 originalTint = cd.originalTint;
        r.patch<SpriteRenderer>(item, [originalTint](SpriteRenderer& sr) { sr.tint = originalTint; });
    }
}

entt::entity FreezeToolItem::spawnFreezeCone(
    entt::registry& r, glm::vec2 position, glm::vec2 scale, glm::vec2 direction
)
{
    // lazy load cone mesh on first use
    if (sConeMesh == nullptr)
    {
        sConeMesh = new CollisionMesh();

        // load from OBJ file
        std::string objPath = PROJECT_SOURCE_DIR + std::string("assets/meshes/freeze_cone.obj");
        if (!sConeMesh->loadFromOBJ(objPath))
        {
            printf("Warning: Failed to load freeze_cone.obj\n");
        }
        // if OBJ loaded successfully, use its dimensions as-is (already set by loadFromOBJ)
        printf("[FREEZE DEBUG] Freeze cone mesh loaded\n");
        printf("[FREEZE DEBUG] Freeze cone mesh size: (%.2f, %.2f)\n", sConeMesh->size.x, sConeMesh->size.y);
    }

    // create freeze cone entity
    entt::entity coneEntity = r.create();

    // calculate rotation from direction vector
    float rotation = std::atan2(direction.x, direction.y);

    printf(
        "[FREEZE DEBUG] Direction (%.2f, %.2f) -> Rotation %.2f rad (%.2f deg)\n",
        direction.x,
        direction.y,
        rotation,
        glm::degrees(rotation)
    );

    r.emplace<Position>(coneEntity, position.x, position.y);
    r.emplace<Motion>(coneEntity, glm::vec2(0.0f), scale, rotation);
    r.emplace<CollisionMeshComponent>(coneEntity, sConeMesh);
    r.emplace<FreezeCone>(coneEntity, CONE_LIFETIME);
    r.emplace<MeshRenderer>(
        coneEntity,
        MeshRenderer{
            .mesh    = sConeMesh,
            .visible = true,
            .scale   = glm::vec3(scale.x, scale.y, 1.f),
            .color   = {0.8f, 0.87f, 0.89f, 0.3f},
    }
    );

    // debug visualization: spawn sprites at each vertex
    std::vector<glm::vec2> worldVertices = sConeMesh->getTransformedVertices(position, scale, rotation);

    /*
    printf("[FREEZE DEBUG] Spawning debug sprites at %zu vertices\n", worldVertices.size());
    for (const glm::vec2& vertex: worldVertices)
    {
        entt::entity debugSprite = r.create();
        r.emplace<Position>(debugSprite, vertex.x, vertex.y);
        r.emplace<Motion>(debugSprite, glm::vec2(0.0f), glm::vec2(0.05f, 0.05f), 0.0f);
        r.emplace<SpriteRenderer>(debugSprite, "default", true);
        r.emplace<RenderLayer<RenderLayer_Enemies>>(debugSprite);
        r.emplace<FreezeCone>(debugSprite, CONE_LIFETIME); // tie lifetime to cone
    }

    printf(
        "[FREEZE DEBUG] Freeze cone spawned with %zu vertices, rotation %.2f rad\n",
        sConeMesh->vertices.size(),
        rotation
    );
    */

    // check collisions and freeze enemies
    checkFreezeConeCollisions(r, worldVertices);
    return coneEntity;
}

static bool pointInTriangle(const glm::vec2& p, const glm::vec2& v1, const glm::vec2& v2, const glm::vec2& v3)
{
    // Use cross-product sign test which is winding-order independent
    // This method works correctly regardless of whether triangles are CW or CCW

    // Helper lambda to compute 2D cross product (returns z-component)
    auto cross2D = [](const glm::vec2& a, const glm::vec2& b) -> float
    {
        return a.x * b.y - a.y * b.x;
    };

    // Compute cross products for each edge
    float d1 = cross2D(p - v1, v2 - v1);
    float d2 = cross2D(p - v2, v3 - v2);
    float d3 = cross2D(p - v3, v1 - v3);

    // Point is inside if all cross products have the same sign
    // Check if all are non-negative or all are non-positive
    bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);

    return !(hasNeg && hasPos);
}

// likely needs refactoring to do less iterations
void FreezeToolItem::checkFreezeConeCollisions(entt::registry& r, const std::vector<glm::vec2>& vertices)
{
    // create faces from transformed vertices and indices
    std::vector<Face> faces = sConeMesh->createFaces(vertices);

    printf("[FREEZE DEBUG] Created %zu faces for collision detection\n", faces.size());

    // check collision with all enemies
    auto enemyView = r.view<Position, Collider, Tag<Tag_Enemy>>();

    int totalEnemies = 0;
    int frozenCount  = 0;

    for (auto enemyEntity: enemyView)
    {
        totalEnemies++;
        const Position& enemyPos      = r.get<Position>(enemyEntity);
        const Collider& enemyCollider = r.get<Collider>(enemyEntity);

        // calculate enemy bounding box
        glm::vec2 enemyMin = enemyPos.pos - glm::vec2(enemyCollider.width, enemyCollider.height) * 0.5f;
        glm::vec2 enemyMax = enemyPos.pos + glm::vec2(enemyCollider.width, enemyCollider.height) * 0.5f;

        printf(
            "[FREEZE DEBUG] Enemy %d at (%.2f, %.2f), bbox: [%.2f,%.2f] to [%.2f,%.2f]\n",
            totalEnemies,
            enemyPos.pos.x,
            enemyPos.pos.y,
            enemyMin.x,
            enemyMin.y,
            enemyMax.x,
            enemyMax.y
        );

        bool overlaps = false;

        // check collision in both directions
        for (const Face& face: faces)
        {
            // check 1: is enemy center inside this triangle?
            if (pointInTriangle(enemyPos.pos, face.v1, face.v2, face.v3))
            {
                overlaps = true;
                printf("[FREEZE DEBUG]   HIT! Enemy center inside cone triangle\n");
                break;
            }

            // check 2: are any enemy corners inside this triangle?
            glm::vec2 corners[4] = {
                glm::vec2(enemyMin.x, enemyMin.y),
                glm::vec2(enemyMax.x, enemyMin.y),
                glm::vec2(enemyMin.x, enemyMax.y),
                glm::vec2(enemyMax.x, enemyMax.y)
            };

            for (int i = 0; i < 4; i++)
            {
                if (pointInTriangle(corners[i], face.v1, face.v2, face.v3))
                {
                    overlaps = true;
                    printf("[FREEZE DEBUG]   HIT! Enemy corner inside cone triangle\n");
                    break;
                }
            }

            if (overlaps)
                break;
        }

        printf("[FREEZE DEBUG] Enemy %d overlap result: %s\n", totalEnemies, overlaps ? "TRUE" : "FALSE");

        if (overlaps)
        {
            // freeze the enemy
            if (r.all_of<Frozen>(enemyEntity))
            {
                // extend freeze duration if already frozen
                Frozen& frozen      = r.get<Frozen>(enemyEntity);
                float   oldDuration = frozen.duration;
                frozen.duration     = std::max(frozen.duration, FREEZE_DURATION);
                printf(
                    "[FREEZE DEBUG] Extended freeze on enemy at (%.2f, %.2f) from %.2fs to %.2fs\n",
                    enemyPos.pos.x,
                    enemyPos.pos.y,
                    oldDuration,
                    frozen.duration
                );
            }
            else
            {
                // save original tint and apply icy blue color
                if (r.all_of<SpriteRenderer>(enemyEntity))
                {
                    SpriteRenderer const& sr           = r.get<SpriteRenderer>(enemyEntity);
                    glm::vec4             originalTint = sr.tint;

                    // add new Frozen component with original tint saved
                    r.emplace<Frozen>(enemyEntity, FREEZE_DURATION, originalTint);

                    // apply icy blue tint
                    r.patch<SpriteRenderer>(
                        enemyEntity,
                        [](SpriteRenderer& sprite)
                        {
                            sprite.tint = glm::vec4(0.5f, 0.8f, 1.0f, 0.8f); // icy blue color
                        }
                    );
                }
                else
                {
                    // no sprite renderer, just add frozen component
                    r.emplace<Frozen>(enemyEntity, FREEZE_DURATION);
                }

                printf(
                    "[FREEZE DEBUG] Froze enemy at (%.2f, %.2f) for %.2fs\n",
                    enemyPos.pos.x,
                    enemyPos.pos.y,
                    FREEZE_DURATION
                );
            }
            frozenCount++;
        }
    }

    printf("[FREEZE DEBUG] Collision check complete: %d/%d enemies frozen\n", frozenCount, totalEnemies);
}

void FreezeToolItem::showPreview(entt::registry& r)
{
    // create preview entity if it doesn't exist
    if (sPreviewEntity == entt::null || !r.valid(sPreviewEntity))
    {
        // lazy load cone mesh
        if (sConeMesh == nullptr)
        {
            sConeMesh           = new CollisionMesh();
            std::string objPath = PROJECT_SOURCE_DIR + std::string("assets/meshes/freeze_cone.obj");
            if (!sConeMesh->loadFromOBJ(objPath))
            {
                printf("Warning: Failed to load freeze_cone.obj for preview\n");
            }
        }

        sPreviewEntity = r.create();
        r.emplace<Position>(sPreviewEntity, 0.0f, 0.0f);
        r.emplace<Motion>(sPreviewEntity, glm::vec2(0.0f), glm::vec2(100.0f, 100.0f), 0.0f);
        r.emplace<MeshRenderer>(
            sPreviewEntity,
            MeshRenderer{
                .mesh    = sConeMesh,
                .visible = true,
                .scale   = glm::vec3(100.0f, 100.0f, 1.0f),
                .color   = glm::vec4(0.0f, 1.0f, 0.91f, 0.08f), // lower opacity for preview
            }
        );
    }
    else
    {
        // make sure it's visible when showing
        r.patch<MeshRenderer>(sPreviewEntity, [](MeshRenderer& mr) { mr.visible = true; });
    }
}

void FreezeToolItem::hidePreview(entt::registry& r)
{
    if (sPreviewEntity != entt::null && r.valid(sPreviewEntity))
    {
        r.patch<MeshRenderer>(sPreviewEntity, [](MeshRenderer& mr) { mr.visible = false; });
    }
}

void FreezeToolItem::updatePreview(entt::registry& r, entt::entity playerEntity)
{
    if (sPreviewEntity == entt::null || !r.valid(sPreviewEntity))
        return;

    Player const&   player    = r.get<Player>(playerEntity);
    Position const& playerPos = r.get<Position>(playerEntity);

    // get player facing direction
    glm::vec2 facingDirection = directionToVec2(player.facingDir);

    // calculate preview position (same as actual cone spawn)
    float     spawnOffset = 50.0f;
    glm::vec2 offset      = glm::vec2(facingDirection.x, -facingDirection.y) * spawnOffset;
    glm::vec2 previewPos  = playerPos.pos + offset;

    // calculate rotation from direction vector
    float rotation = std::atan2(facingDirection.x, facingDirection.y);

    // update preview position and rotation
    r.patch<Position>(sPreviewEntity, [previewPos](Position& pos) { pos.pos = previewPos; });
    r.patch<Motion>(sPreviewEntity, [rotation](Motion& motion) { motion.rotation = rotation; });
}
