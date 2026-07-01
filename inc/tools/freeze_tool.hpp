#pragma once
#include <entt/entt.hpp>
#include "items/item.hpp"
#include "components.hpp"
#include <vector>
#include <glm/glm.hpp>
#include "holding_system.inl"

class FreezeToolItem : public Item
{
private:
    FreezeToolItem() {};
    ~FreezeToolItem() = default;

    // cone parameters
    static constexpr float CONE_RANGE      = 150.0f; // max distance of cone
    static constexpr float CONE_ANGLE      = 45.0f;  // half-angle of cone in degrees
    static constexpr float FREEZE_DURATION = 1.5f;   // how long enemies are frozen
    static constexpr float CONE_LIFETIME   = 0.5f;   // how long cone entity exists
    static constexpr float COOLDOWN        = 3.f;    // cooldown in seconds

    // spawn a freeze cone entity at player position
    entt::entity spawnFreezeCone(entt::registry& r, glm::vec2 position, glm::vec2 direction, glm::vec2 scale);

    // check collisions between freeze cone and enemies
    void checkFreezeConeCollisions(entt::registry& r, const std::vector<glm::vec2>& vertices);

    // preview cone helpers
    void showPreview(entt::registry& r);
    void updatePreview(entt::registry& r, entt::entity playerEntity);
    void hidePreview(entt::registry& r);

protected:
    virtual bool canUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUpdateHeld(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUpdate(float dt, entt::registry& r, entt::entity item) override;

public:
    static inline entt::entity spawnFreezeToolItem(
        entt::registry& r, glm::vec2 pos, std::string textureName = "freeze_gun"
    )
    {
        entt::entity out = spawnEmptyHoldable<ItemHandler, FreezeToolCooldown>(
            r,
            pos,
            textureName,
            "Freeze Gun\nFreezes enemies in the cone\nE to use",
            std::move(
                ItemHandler{
                    .handler = &sFreezeToolItem,
                }
            ),
            std::move(
                FreezeToolCooldown{
                    .timeSinceLastUse = 0.f,
                }
            )
        );

        return out;
    }

    static FreezeToolItem        sFreezeToolItem;
    static struct CollisionMesh* sConeMesh;      // shared cone mesh for all freeze cones
    static entt::entity          sPreviewEntity; // preview cone entity
};
