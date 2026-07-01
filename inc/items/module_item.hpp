#pragma once
#include "items/item.hpp"
#include <entt/entt.hpp>
#include "components.hpp"
#include "holding_system.inl"
#include "modules/module.hpp"

class ModuleItem : public Item
{
protected:
    ModuleItem() {};
    ~ModuleItem() = default;

    virtual bool canUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;
    virtual void onUse(float dt, entt::registry& r, entt::entity player, entt::entity item) override;

public:
    static inline entt::entity spawnModuleItem(entt::registry& r, Module* moduleType, glm::vec2 pos)
    {
        entt::entity out = spawnEmptyHoldable<ItemHandler, ModuleHolder>(
            r,
            pos,
            moduleType->getModuleTextureName(),
            moduleType->getModuleInfoText(),
            std::move(
                ItemHandler{
                    .handler = &sModuleItem,
                }
            ),
            std::move(
                ModuleHolder{
                    .holder = moduleType,
                }
            )
        );

        return out;
    }

    static ModuleItem sModuleItem;
};
