#include "mineral_system.hpp"
#include "components.hpp"
#include <cmath>
#include <iostream>
#include <queue>
#include <audio_system.hpp>
#include <queue>

entt::entity MineralSystem::spawnMineral(entt::registry& registry, float x, float y)
{
    auto mineral = registry.create();
    registry.emplace<Mineral>(mineral);
    registry.emplace<Position>(mineral, x, y);
    registry.emplace<Motion>(mineral, glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.5f), 0.0f);

    auto& sr        = registry.emplace<SpriteRenderer>(mineral, "mineral", true);
    sr.bakeStrength = 0.5;

    registry.emplace<TextRenderer>(
        mineral,
        TextRenderer{
            .text      = "",
            .fontScale = 20.0f,
            .color     = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f},
            .startPos  = glm::vec2{-8.0f, -60.0f},
            .visible   = false
    }
    );
    registry.emplace<RenderLayer<RenderLayer_OnGround>>(mineral);
    registry.emplace<PointLight>(mineral, 16.0f, glm::vec3(0.25, 0.25, 0.5), 0.f, 30.0f);
    return mineral;
}

static entt::entity spawnDepositingMineral(entt::registry& registry, glm::vec2 startPos, entt::entity hiveTarget)
{
    auto mineral = registry.create();
    registry.emplace<Position>(mineral, startPos.x, startPos.y);
    registry.emplace<Motion>(mineral, glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.5f), 0.0f);
    auto& sr        = registry.emplace<SpriteRenderer>(mineral, "mineral", true);
    sr.bakeStrength = 0.5;
    registry.emplace<RenderLayer<RenderLayer_Projectiles>>(mineral);
    registry.emplace<DepositingMineral>(
        mineral,
        DepositingMineral{
            .target   = hiveTarget,
            .speed    = 150.0f,
            .maxSpeed = 400.0f,
        }
    );
    return mineral;
}

void MineralSystem::update(float dt)
{
    constexpr float depositRadius = 120.0f;

    // get player entity
    auto playerView = registry.view<Player, Position>();

    auto  playerEntity = playerView.front();
    auto& player       = playerView.get<Player>(playerEntity);
    auto& playerPos    = playerView.get<Position>(playerEntity);

    // check if there's an active deposit animation
    MineralDepositAnimation* depositAnim = registry.try_get<MineralDepositAnimation>(playerEntity);

    if (depositAnim != nullptr)
    {
        // check if player is still within range of the hive
        bool stillInRange = false;
        if (registry.valid(depositAnim->hiveTarget))
        {
            Position const* hivePos = registry.try_get<Position>(depositAnim->hiveTarget);
            if (hivePos)
            {
                float dx              = playerPos.x - hivePos->x;
                float dy              = playerPos.y - hivePos->y;
                float distanceSquared = dx * dx + dy * dy;
                stillInRange          = (distanceSquared <= depositRadius * depositRadius);
            }
        }

        if (!stillInRange || player.backpackMineralCount <= 0)
        {
            registry.remove<MineralDepositAnimation>(playerEntity);
        }
        else
        {
            depositAnim->spawnTimer -= dt;

            if (depositAnim->spawnTimer <= 0.0f && player.backpackMineralCount > 0)
            {
                spawnDepositingMineral(registry, playerPos.pos, depositAnim->hiveTarget);
                player.backpackMineralCount--;
                depositAnim->spawnTimer = depositAnim->spawnDelay;

                std::stringstream ss;
                ss << player.backpackMineralCount << "/5";
                registry.patch<TextRenderer>(
                    playerEntity,
                    [&ss](TextRenderer& tr)
                    {
                        tr.visible = true;
                        tr.text    = ss.str();
                        tr.color   = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
                    }
                );
            }
        }
    }
    else if (player.backpackMineralCount > 0)
    {
        // start deposit animation when player is near the hive
        auto hiveView = registry.view<Hive, Position>();
        for (auto hiveEntity: hiveView)
        {
            Position const& hivePos = hiveView.get<Position>(hiveEntity);

            float dx              = playerPos.x - hivePos.x;
            float dy              = playerPos.y - hivePos.y;
            float distanceSquared = dx * dx + dy * dy;

            if (distanceSquared <= depositRadius * depositRadius)
            {
                registry.emplace<MineralDepositAnimation>(
                    playerEntity,
                    MineralDepositAnimation{
                        .hiveTarget        = hiveEntity,
                        .mineralsToDeposit = 0,
                        .spawnTimer        = 0.0f,
                        .spawnDelay        = 0.3f,
                    }
                );
                break;
            }
        }
    }

    // reset deposit flag (no longer used but keep for compatibility)
    player.depositMinerals = false;

    // get all minerals
    auto mineralView = registry.view<Mineral, Position>();

    for (auto mineralEntity: mineralView)
    {
        // SAME LOGIC AS IN src/holding_system.cpp
        Position& mineralPos = mineralView.get<Position>(mineralEntity);
        if (gameGrid.getCell(gameGrid.worldToGrid(mineralPos.pos)).terrain != TerrainType::WALKABLE)
        {
            // correct
            std::queue<glm::ivec2> q;
            q.push(gameGrid.worldToGrid(mineralPos.pos));
            while (!q.empty())
            {
                glm::ivec2 front = q.front();
                q.pop();

                if (gameGrid.getCell(front).terrain == TerrainType::WALKABLE)
                {
                    // set the position to this value
                    registry.patch<Position>(
                        mineralEntity, [&](Position& p) { p.pos = gameGrid.getCellCenter(front); }
                    );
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

        // calculate distance between player and mineral
        float dx                  = playerPos.x - mineralPos.x;
        float dy                  = playerPos.y - mineralPos.y;
        float distanceSquared     = dx * dx + dy * dy;
        float pickupRadiusSquared = player.MineralPickupRadius * player.MineralPickupRadius;

        // if mineral is within pickup range
        if (distanceSquared <= pickupRadiusSquared)
        {
            if (player.backpackMineralCount < 5)
            {
                // increment player's backpack mineral count (capped at 5)
                player.backpackMineralCount = std::min(5, player.backpackMineralCount + 1);
                Audio::playSoundAt("mineral_pickup", mineralPos.pos, 0.6f);

                // destroy the mineral entity
                registry.destroy(mineralEntity);
            }
            std::stringstream ssMineral;
            ssMineral << std::to_string(player.backpackMineralCount) << "/5";
            registry.patch<TextRenderer>(
                playerEntity,
                [dt, player, &ssMineral](TextRenderer& tr)
                {
                    tr.visible = true;
                    tr.text    = ssMineral.str();
                    tr.color   = player.backpackMineralCount == 5 ? glm::vec4(1.0f, 0.0f, 0.0f, 1.0f)
                                                                  : glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
                }
            );
        }
    }
}
