#include "holding_system.hpp"
#include <algorithm>
#include <queue>
#include <entt/entt.hpp>
#include "components.hpp"
#include "entt/entity/entity.hpp"
#include "entt/entity/fwd.hpp"
#include "game_grid.hpp"
#include "macros.hpp"
#include "audio_system.hpp"
#include <queue>

void HoldingSystem::update(float dt)
{
    // we want to drop anything the player may be holding
    auto players = registry.view<Player>();

    for (const auto player: players)
    {
        Player const& p = registry.get<Player>(player);

        if (p.dropItem)
        {
            const float offset = 10.f;
            registry.patch<Position>(
                p.heldItem,
                [&](Position& pos)
                {
                    glm::vec2 off{0.f, 0.f};
                    switch (p.facingDir)
                    {
                        case Direction::Up:
                            off.y -= offset;
                            break;
                        case Direction::Down:
                            off.y += offset;
                            break;
                        case Direction::Left:
                            off.x -= offset;
                            break;
                        case Direction::Right:
                            off.x += offset;
                            break;
                        default:
                            break;
                    }
                    pos.pos += off;
                }
            );
            Position const& targetPos = registry.get<Position>(p.heldItem);
            Audio::playSoundAt("drop", targetPos.pos, 0.7f);
            // we want to clear our held item
            registry.patch<Player>(
                player,
                [](Player& updated)
                {
                    updated.heldItem = entt::null;
                    updated.dropItem = false;
                }
            );
            continue;
        }

        if (p.pickUpItem)
        {
            // if the targeted item is holdable, then we want to "hold" it
            Interactable const& inter = registry.get<Interactable>(p.lookingAt);
            if (inter.canPickup)
            {
                registry.patch<Player>(
                    player,
                    [](Player& updated)
                    {
                        // assert the entity can be picked up
                        updated.heldItem   = updated.lookingAt;
                        updated.pickUpItem = false;
                    }
                );
                Position const& targetPos = registry.get<Position>(p.heldItem);
                Audio::playSoundAt("pickup", targetPos.pos, 0.7f);
            }
        }

        if (p.heldItem == entt::null)
            continue;

        Position* heldPos = registry.try_get<Position>(p.heldItem);
        if (heldPos == nullptr)
        {
            DEBUG_CERR("Held item has no position!");
            continue;
        }

        Position const& playerPos = registry.get<Position>(player);

        // magic number -- TODO: REMOVE
        const float offset = 16.f;
        registry.patch<Position>(
            p.heldItem,
            [&](Position& pos)
            {
                glm::vec2 off{0.f, 0.f};
                switch (p.facingDir)
                {
                    case Direction::Up:
                        off.y -= offset;
                        break;
                    case Direction::Down:
                        off.y += offset;
                        break;
                    case Direction::Left:
                        off.x -= offset;
                        break;
                    case Direction::Right:
                        off.x += offset;
                        break;
                    default:
                        break;
                }
                pos.pos = playerPos.pos + off;
            }
        );
    }

    // ensure that anything that can be dropped/picked up must be within the playable game area
    for (auto entity: registry.view<Interactable>())
    {
        if (std::any_of(
                players.begin(),
                players.end(),
                [&](entt::entity e) -> bool
                {
                    Player const& p = registry.get<Player>(e);
                    return p.heldItem == entity;
                }
            ))
            continue;

        Interactable const& inter = registry.get<Interactable>(entity);
        if (!inter.canPickup)
        {
            continue;
        }
        Position const& pos = registry.get<Position>(entity);
        if (gameGrid.getCell(gameGrid.worldToGrid(pos.pos)).terrain == TerrainType::WALKABLE)
            continue;

        // correct
        std::queue<glm::ivec2> q;
        q.push(gameGrid.worldToGrid(pos.pos));
        while (!q.empty())
        {
            glm::ivec2 front = q.front();
            q.pop();

            if (gameGrid.getCell(front).terrain == TerrainType::WALKABLE)
            {
                // set the position to this value
                registry.patch<Position>(entity, [&](Position& p) { p.pos = gameGrid.getCellCenter(front); });
                break;
            }

            glm::ivec2 top, bot, left, right;
            glm::ivec2 news[4];
            news[0] = front - glm::ivec2(0, 1);
            news[1] = front + glm::ivec2(0, 1);
            news[2] = front - glm::ivec2(1, 0);
            news[3] = front + glm::ivec2(1, 0);

            for (auto pos: news)
                if (gameGrid.isIndexValid(pos))
                    q.push(pos);
        }
    }
}
