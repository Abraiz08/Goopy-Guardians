#include "tools/portal_gun_tool.hpp"
#include "holding_system.inl"
#include <entt/entt.hpp>
#include "components.hpp"
#include <glm/glm.hpp>
#include <sstream>
#include <iomanip>
#include <audio_system.hpp>
#include "game_grid.hpp"

PortalGunToolItem PortalGunToolItem::sPortalGunToolItem{};
entt::entity      PortalGunToolItem::sPreviewEntity = entt::null;
GameGrid*         PortalGunToolItem::sGameGrid      = nullptr;

bool PortalGunToolItem::canUse(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    PortalGunState const& state = r.get<PortalGunState>(item);

    bool hasBlue   = state.portalA != entt::null && r.valid(state.portalA);
    bool hasOrange = state.portalB != entt::null && r.valid(state.portalB);

    if (hasBlue && hasOrange)
        return false;

    if (sGameGrid == nullptr)
        return true;

    Player const&   player    = r.get<Player>(playerEntity);
    Position const& playerPos = r.get<Position>(playerEntity);
    glm::vec2       facingDir = directionToVec2(player.facingDir);
    glm::vec2       offset    = glm::vec2(facingDir.x, -facingDir.y) * PORTAL_SPAWN_DISTANCE;
    glm::vec2       spawnPos  = playerPos.pos + offset;

    return isValidPortalPlacement(spawnPos, *sGameGrid);
}

void PortalGunToolItem::onUse(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    if (sGameGrid != nullptr)
    {
        placePortal(r, playerEntity, item, *sGameGrid);
    }
}

void PortalGunToolItem::onUpdateHeld(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    Player const&         player = r.get<Player>(playerEntity);
    PortalGunState const& state  = r.get<PortalGunState>(item);

    if (player.dropItem)
    {
        hidePreview(r);
        return;
    }

    bool hasBlue   = state.portalA != entt::null && r.valid(state.portalA);
    bool hasOrange = state.portalB != entt::null && r.valid(state.portalB);
    bool linked    = hasBlue && hasOrange;

    if (!linked && sGameGrid != nullptr)
    {
        showPreview(r);
        updatePreview(r, playerEntity, item, *sGameGrid);
    }
    else
    {
        hidePreview(r);
    }

    if (!linked)
    {
        r.patch<PortalGunState>(item, [](PortalGunState& s) { s.resetTimer = 0.f; });
        return;
    }

    if (player.useItemHeld)
    {
        r.patch<PortalGunState>(item, [dt](PortalGunState& s) { s.resetTimer += dt; });

        if (r.get<PortalGunState>(item).resetTimer >= PORTAL_RESET_TIME)
        {
            resetPortals(r, item);
        }
    }
    else
    {
        r.patch<PortalGunState>(item, [](PortalGunState& s) { s.resetTimer = 0.f; });
    }
}

void PortalGunToolItem::onUpdate(float dt, entt::registry& r, entt::entity item)
{
    PortalGunState const& state = r.get<PortalGunState>(item);

    bool hasBlue   = state.portalA != entt::null && r.valid(state.portalA);
    bool hasOrange = state.portalB != entt::null && r.valid(state.portalB);
    bool linked    = hasBlue && hasOrange;

    r.patch<Interactable>(
        item,
        [&](Interactable& i)
        {
            std::stringstream ss;
            ss << "Portal Gun\n";

            if (linked)
            {
                ss << "Portals linked!\n";
                ss << "Hold E to reset";
                if (state.resetTimer > 0.f)
                {
                    ss << " (" << std::fixed << std::setprecision(1) << (PORTAL_RESET_TIME - state.resetTimer) << "s)";
                }
            }
            else if (hasBlue)
            {
                ss << "Blue portal placed\n";
                ss << "E: Place orange portal";
            }
            else if (hasOrange)
            {
                ss << "Orange portal placed\n";
                ss << "E: Place blue portal";
            }
            else
            {
                ss << "E: Place blue portal";
            }

            i.interactableText = ss.str();
        }
    );
}

bool PortalGunToolItem::isValidPortalPlacement(glm::vec2 pos, GameGrid& gameGrid)
{
    // offset position by half a cell to center the 2-wide check
    float      cellWidth   = gameGrid.getCellWidth();
    glm::vec2  offsetPos   = pos - glm::vec2(cellWidth * 0.5f, 0.0f);
    glm::ivec2 baseGridPos = gameGrid.worldToGrid(offsetPos);

    // check 2 wide (x), 3 tall (y) for wall clearance
    for (int dy = -1; dy <= 1; ++dy)
    {
        for (int dx = 0; dx <= 1; ++dx)
        {
            glm::ivec2 checkPos = baseGridPos + glm::ivec2(dx, dy);

            if (!gameGrid.isIndexValid(checkPos))
                return false;

            GridCell& cell = gameGrid.getCell(checkPos);

            if (cell.terrain != WALKABLE)
                return false;

            // check structure collision for center cells
            if (dy == 0 && cell.structure != entt::null)
                return false;
        }
    }

    return true;
}

void PortalGunToolItem::showPreview(entt::registry& r)
{
    if (sPreviewEntity == entt::null || !r.valid(sPreviewEntity))
    {
        sPreviewEntity = r.create();
        r.emplace<Position>(sPreviewEntity, 0.0f, 0.0f);
        r.emplace<Motion>(sPreviewEntity, glm::vec2(0.0f), glm::vec2(1.0f, 1.0f), 0.0f);
        r.emplace<SpriteRenderer>(
            sPreviewEntity,
            SpriteRenderer{
                .spriteName = "portal_blue",
                .visible    = true,
                .opacity    = 0.5f,
            }
        );
        r.emplace<RenderLayer<RenderLayer_WorldUI>>(sPreviewEntity);
    }
    else
    {
        r.patch<SpriteRenderer>(sPreviewEntity, [](SpriteRenderer& sr) { sr.visible = true; });
    }
}

void PortalGunToolItem::hidePreview(entt::registry& r)
{
    if (sPreviewEntity != entt::null && r.valid(sPreviewEntity))
    {
        r.patch<SpriteRenderer>(sPreviewEntity, [](SpriteRenderer& sr) { sr.visible = false; });
    }
}

void PortalGunToolItem::updatePreview(
    entt::registry& r, entt::entity playerEntity, entt::entity item, GameGrid& gameGrid
)
{
    if (sPreviewEntity == entt::null || !r.valid(sPreviewEntity))
        return;

    Player const&         player    = r.get<Player>(playerEntity);
    Position const&       playerPos = r.get<Position>(playerEntity);
    PortalGunState const& state     = r.get<PortalGunState>(item);

    glm::vec2 facingDirection = directionToVec2(player.facingDir);
    glm::vec2 offset          = glm::vec2(facingDirection.x, -facingDirection.y) * PORTAL_SPAWN_DISTANCE;
    glm::vec2 previewPos      = playerPos.pos + offset;

    r.patch<Position>(sPreviewEntity, [previewPos](Position& pos) { pos.pos = previewPos; });

    bool        validPlacement = isValidPortalPlacement(previewPos, gameGrid);
    std::string spriteName     = state.nextIsBlue ? "portal_blue" : "portal_orange";

    r.patch<SpriteRenderer>(
        sPreviewEntity,
        [validPlacement, &spriteName](SpriteRenderer& sr)
        {
            sr.spriteName = spriteName;
            sr.tint       = validPlacement ? glm::vec4(0.0f, 0.0f, 0.0f, 0.0f) : glm::vec4(1.0f, 0.0f, 0.0f, 0.5f);
        }
    );
}

void PortalGunToolItem::placePortal(entt::registry& r, entt::entity playerEntity, entt::entity item, GameGrid& gameGrid)
{
    PortalGunState& state = r.get<PortalGunState>(item);

    Player const&   player    = r.get<Player>(playerEntity);
    Position const& playerPos = r.get<Position>(playerEntity);

    glm::vec2 facingDirection = directionToVec2(player.facingDir);
    glm::vec2 offset          = glm::vec2(facingDirection.x, -facingDirection.y) * PORTAL_SPAWN_DISTANCE;
    glm::vec2 spawnPos        = playerPos.pos + offset;

    if (!isValidPortalPlacement(spawnPos, gameGrid))
        return;

    bool placeBlue = state.nextIsBlue;

    entt::entity& targetPortal = placeBlue ? state.portalA : state.portalB;
    entt::entity& otherPortal  = placeBlue ? state.portalB : state.portalA;

    if (targetPortal != entt::null && r.valid(targetPortal))
    {
        r.destroy(targetPortal);
    }

    entt::entity portal = r.create();
    r.emplace<Position>(portal, spawnPos.x, spawnPos.y);
    r.emplace<Motion>(portal, glm::vec2(0.0f), glm::vec2(1.0f, 1.0f), 0.0f);

    r.emplace<SpriteRenderer>(
        portal,
        SpriteRenderer{
            .spriteName = placeBlue ? "portal_blue" : "portal_orange",
            .visible    = true,
        }
    );
    r.emplace<RenderLayer<RenderLayer_World>>(portal);
    r.emplace<Collider>(portal, 20.0f, 20.0f);

    r.emplace<SimpleColoredParticleEmitter>(
        portal,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {0.f, 0.f},
                .emitDir           = {0.f, -10.f},
                .randomDirStrength = 5.f,
                .shape             = ParticleEmitterShape::Rect,
                .wh                = {20.f, 30.f},
                .color =
                    {.start = placeBlue ? glm::vec4(0.4f, 0.7f, 0.9, 1.0f) : glm::vec4(1.0f, 0.6f, 0.0f, 1.0f),
                                      .end   = glm::vec4(1.0f, 1.0f, 1.0f, 0.0f)},
                .totalLifetime = {0.1f, 0.25f},
                .scaleMinMax   = {0.1f, 5.f},
                .stopEmitting  = false,
                .waitToDestroy = std::chrono::duration<float>(0.25f),
                .maxParticles  = 6,
    }
        )
    );

    Portal portalData{
        .linkedPortal = entt::null,
        .ownerGun     = item,
        .isBlue       = placeBlue,
        .cooldown     = 0.f,
    };

    if (otherPortal != entt::null && r.valid(otherPortal))
    {
        portalData.linkedPortal = otherPortal;
        r.patch<Portal>(otherPortal, [portal](Portal& p) { p.linkedPortal = portal; });
    }

    r.emplace<Portal>(portal, portalData);

    targetPortal = portal;

    r.patch<PortalGunState>(item, [](PortalGunState& s) { s.nextIsBlue = !s.nextIsBlue; });

    Audio::playSoundAt("portal_place", spawnPos, 0.5f);
}

void PortalGunToolItem::resetPortals(entt::registry& r, entt::entity item)
{
    PortalGunState& state = r.get<PortalGunState>(item);

    glm::vec2 soundPos = glm::vec2(0.f);
    if (state.portalA != entt::null && r.valid(state.portalA))
    {
        soundPos = r.get<Position>(state.portalA).pos;
        r.destroy(state.portalA);
    }

    if (state.portalB != entt::null && r.valid(state.portalB))
    {
        r.destroy(state.portalB);
    }

    r.patch<PortalGunState>(
        item,
        [](PortalGunState& s)
        {
            s.portalA    = entt::null;
            s.portalB    = entt::null;
            s.nextIsBlue = true;
            s.resetTimer = 0.f;
        }
    );

    Audio::playSoundAt("portal_reset", soundPos, 1.0f);
}
