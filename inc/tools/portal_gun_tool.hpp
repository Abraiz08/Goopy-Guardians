#pragma once
#include <entt/entt.hpp>
#include "items/item.hpp"
#include "components.hpp"
#include <glm/glm.hpp>
#include "holding_system.inl"

class GameGrid;

class PortalGunToolItem : public Item
{
private:
    PortalGunToolItem() {};
    ~PortalGunToolItem() = default;

    static constexpr float PORTAL_SPAWN_DISTANCE = 40.0f;
    static constexpr float PORTAL_RESET_TIME     = 1.0f;

    void placePortal(entt::registry& r, entt::entity playerEntity, entt::entity item, GameGrid& gameGrid);
    void resetPortals(entt::registry& r, entt::entity item);
    bool isValidPortalPlacement(glm::vec2 pos, GameGrid& gameGrid);

    void showPreview(entt::registry& r);
    void hidePreview(entt::registry& r);
    void updatePreview(entt::registry& r, entt::entity playerEntity, entt::entity item, GameGrid& gameGrid);

protected:
    virtual bool canUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUpdateHeld(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUpdate(float dt, entt::registry& r, entt::entity item) override;

public:
    static inline entt::entity spawnPortalGunToolItem(
        entt::registry& r, glm::vec2 pos, std::string textureName = "portal_gun"
    )
    {
        entt::entity out = spawnEmptyHoldable<ItemHandler, PortalGunState>(
            r,
            pos,
            textureName,
            "Portal Gun\nE: Place portal\nHold E: Reset portals",
            std::move(
                ItemHandler{
                    .handler = &sPortalGunToolItem,
                }
            ),
            std::move(
                PortalGunState{
                    .portalA    = entt::null,
                    .portalB    = entt::null,
                    .nextIsBlue = true,
                    .resetTimer = 0.f,
                }
            )
        );

        return out;
    }

    static PortalGunToolItem sPortalGunToolItem;
    static entt::entity      sPreviewEntity;
    static GameGrid*         sGameGrid;
};
