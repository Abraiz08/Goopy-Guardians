#pragma once
#include <entt/entt.hpp>
#include "components.hpp"
#include "holding_system.inl"
#include "items/item.hpp"
#include <glm/glm.hpp>

class MagnetToolItem : public Item
{
private:
    MagnetToolItem() {}

    ~MagnetToolItem() = default;

    void showRangePreview(entt::registry& r, entt::entity magnetEntity);
    void hideRangePreview(entt::registry& r);
    void updateRangePreview(entt::registry& r, entt::entity magnetEntity);

protected:
    virtual bool canUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUpdateHeld(float dt, entt::registry& r, entt::entity player, entt::entity item) override;

public:
    virtual void onUpdate(float dt, entt::registry& r, entt::entity item) override;

    static inline entt::entity spawnMagnetToolItem(entt::registry& r, glm::vec2 pos, std::string spriteName = "magnet")
    {
        entt::entity out = spawnEmptyHoldable<ItemHandler, Magnet>(
            r,
            pos,
            spriteName,
            "Magnet\nAttracts nearby minerals\nAlways active",
            std::move(
                ItemHandler{
                    .handler = &sMagnetToolItem,
                }
            ),
            std::move(
                Magnet{
                    .range         = DEFAULT_MAGNET_RANGE,
                    .pullSpeed     = DEFAULT_MAGNET_PULL_SPEED,
                    .collectRadius = DEFAULT_MAGNET_COLLECT_RADIUS,
                }
            )
        );

        return out;
    }

    static MagnetToolItem        sMagnetToolItem;
    static struct CollisionMesh* sRangeMesh;
    static entt::entity          sRangePreviewEntity;
};
