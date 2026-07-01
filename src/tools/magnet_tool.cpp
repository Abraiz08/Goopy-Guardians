#include "tools/magnet_tool.hpp"
#include "collision_mesh.hpp"
#include <entt/entt.hpp>
#include "components.hpp"
#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>
#include "project_path.hpp"
#include "audio_system.hpp"
#include <sstream>
#include <iostream>

MagnetToolItem MagnetToolItem::sMagnetToolItem{};
CollisionMesh* MagnetToolItem::sRangeMesh          = nullptr;
entt::entity   MagnetToolItem::sRangePreviewEntity = entt::null;

bool MagnetToolItem::canUse(float dt, entt::registry& r, entt::entity player, entt::entity item)
{
    return false;
}

void MagnetToolItem::onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) {}

void MagnetToolItem::onUpdateHeld(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    Player const& player = r.get<Player>(playerEntity);

    if (player.dropItem)
    {
        hideRangePreview(r);
        return;
    }

    showRangePreview(r, item);
    updateRangePreview(r, item);
}

void MagnetToolItem::onUpdate(float dt, entt::registry& r, entt::entity item)
{
    if (!r.valid(item) || !r.all_of<Magnet, Position>(item))
        return;

    Magnet const&   magnet    = r.get<Magnet>(item);
    Position const& magnetPos = r.get<Position>(item);

    auto mineralView = r.view<Mineral, Position, Motion>();

    std::vector<entt::entity> toCollect;

    for (auto mineralEntity: mineralView)
    {
        Position& mineralPos    = mineralView.get<Position>(mineralEntity);
        Motion&   mineralMotion = mineralView.get<Motion>(mineralEntity);

        glm::vec2 toMagnet        = magnetPos.pos - mineralPos.pos;
        float     distanceSquared = glm::length2(toMagnet);
        float     rangeSquared    = magnet.range * magnet.range;

        if (distanceSquared <= magnet.collectRadius * magnet.collectRadius)
        {
            toCollect.push_back(mineralEntity);
            continue;
        }

        if (distanceSquared <= rangeSquared)
        {
            if (!r.all_of<MagnetAttracted>(mineralEntity))
            {
                r.emplace<MagnetAttracted>(mineralEntity, item);
            }

            float distance = std::sqrt(distanceSquared);
            if (distance > 0.001f)
            {
                glm::vec2 direction = toMagnet / distance;
                // pull strength increases as mineral gets closer (inverse of distance)
                float pullStrength     = magnet.pullSpeed * (magnet.range / distance);
                mineralMotion.velocity = direction * pullStrength;
            }
        }
        else
        {
            if (r.all_of<MagnetAttracted>(mineralEntity))
            {
                MagnetAttracted const& attracted = r.get<MagnetAttracted>(mineralEntity);
                if (attracted.magnetEntity == item)
                {
                    r.remove<MagnetAttracted>(mineralEntity);
                    mineralMotion.velocity = glm::vec2(0.0f);
                }
            }
        }
    }

    for (entt::entity mineralEntity: toCollect)
    {
        r.patch<GameInfo>(r.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount += 10; });

        Audio::playSoundAt("mineral_pickup", magnetPos.pos, 0.6f);

        r.destroy(mineralEntity);
    }

    r.patch<Interactable>(
        item,
        [&magnet](Interactable& i)
        {
            std::stringstream ss;
            ss << "Magnet\nAttracts nearby minerals\nRange: " << magnet.range;
            i.interactableText = ss.str();
        }
    );
}

void MagnetToolItem::showRangePreview(entt::registry& r, entt::entity magnetEntity)
{
    if (sRangeMesh == nullptr)
    {
        sRangeMesh = new CollisionMesh();
        // re-use tower_range.obj for magnet range preview
        const std::string objPath = PROJECT_SOURCE_DIR + std::string("assets/meshes/tower_range.obj");
        if (!sRangeMesh->loadFromOBJ(objPath))
        {
            std::cerr << "Warning: Failed to load tower_range.obj for magnet range preview" << std::endl;
        }
    }

    if (sRangePreviewEntity == entt::null || !r.valid(sRangePreviewEntity))
    {
        sRangePreviewEntity = r.create();
        r.emplace<Position>(sRangePreviewEntity, 0.0f, 0.0f);
        r.emplace<Motion>(sRangePreviewEntity, glm::vec2(0.0f), glm::vec2(1.0f, 1.0f), 0.0f);
        r.emplace<MeshRenderer>(
            sRangePreviewEntity,
            MeshRenderer{
                .mesh    = sRangeMesh,
                .visible = true,
                .scale   = glm::vec3(1.0f, 1.0f, 1.0f),
                .color   = glm::vec4(1.0f, 1.0f, 1.0f, 0.08f),
            }
        );
        r.emplace<RenderLayer<RenderLayer_WorldUI>>(sRangePreviewEntity);
    }
    else
    {
        r.patch<MeshRenderer>(sRangePreviewEntity, [](MeshRenderer& mr) { mr.visible = true; });
    }
}

void MagnetToolItem::hideRangePreview(entt::registry& r)
{
    if (sRangePreviewEntity != entt::null && r.valid(sRangePreviewEntity))
    {
        r.patch<MeshRenderer>(sRangePreviewEntity, [](MeshRenderer& mr) { mr.visible = false; });
    }
}

void MagnetToolItem::updateRangePreview(entt::registry& r, entt::entity magnetEntity)
{
    if (sRangePreviewEntity == entt::null || !r.valid(sRangePreviewEntity))
        return;

    if (!r.valid(magnetEntity) || !r.all_of<Position, Magnet>(magnetEntity))
        return;

    Position const& magnetPos = r.get<Position>(magnetEntity);
    Magnet const&   magnet    = r.get<Magnet>(magnetEntity);

    glm::vec2 scale = glm::vec2(magnet.range * 2.0f);

    r.patch<Position>(sRangePreviewEntity, [&magnetPos](Position& pos) { pos.pos = magnetPos.pos; });
    r.patch<MeshRenderer>(
        sRangePreviewEntity,
        [scale](MeshRenderer& mr)
        {
            mr.scale   = glm::vec3(scale.x, scale.y, 1.0f);
            mr.visible = true;
        }
    );
}
