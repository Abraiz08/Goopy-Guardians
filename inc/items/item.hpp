#pragma once
#include <entt/entt.hpp>

class Item
{
protected:
    Item() {};
    virtual ~Item() = default;

    // canUse is run every frame. You can perform timing/cooldown updates here
    virtual bool canUse(float dt, entt::registry& r, entt::entity player, entt::entity item) = 0;
    // onUse is run on frames *only* when canUse returns true
    virtual void onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) = 0;

public:
    virtual void onUpdateHeld(float dt, entt::registry& r, entt::entity player, entt::entity item) {}

    virtual void onUpdate(float dt, entt::registry& r, entt::entity item) {}

    inline void onUseUpdate(float dt, entt::registry& r, entt::entity player, entt::entity item)
    {
        if (canUse(dt, r, player, item))
            onUse(dt, r, player, item);
    }
};
