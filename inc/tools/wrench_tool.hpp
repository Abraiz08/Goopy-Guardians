#pragma once
#include <entt/entt.hpp>
#include "components.hpp"
#include "holding_system.hpp"
#include "items/item.hpp"

class WrenchToolItem : public Item
{
protected:
    WrenchToolItem() {}

    ~WrenchToolItem() = default;

    virtual bool canUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;

public:
    virtual void onUpdate(float dt, entt::registry& r, entt::entity item) override;

    static inline entt::entity spawnWrenchToolItem(entt::registry& r, glm::vec2 pos, std::string spriteName = "wrench")
    {
        entt::entity out = spawnEmptyHoldable<ItemHandler, Wrench>(
            r,
            pos,
            spriteName,
            "Wrench \n@e_key@: Fix tower (increase hp by 10)",
            std::move(
                ItemHandler{
                    .handler = &sWrenchToolItem,
                }
            ),
            std::move(
                Wrench{
                    .timer        = std::chrono::duration<float>(0),
                    .cooldown     = DEFAULT_WRENCH_COOLDOWN,
                    .healthRepair = DEFAULT_WRENCH_HEALTH_REPAIR,
                }
            )
        );

        return out;
    }

    static WrenchToolItem sWrenchToolItem;
};
