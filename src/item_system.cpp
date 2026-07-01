#include "item_system.hpp"
#include "components.hpp"
#include "entt/entity/entity.hpp"

void ItemSystem::update(float dt)
{
    // first, update all items globally
    for (const entt::entity item: registry.view<ItemHandler>())
    {
        registry.get<ItemHandler>(item).handler->onUpdate(dt, registry, item);
    }
    const auto& players = registry.view<Player>();
    for (const entt::entity playerEntity: players)
    {
        Player const& player = registry.get<Player>(playerEntity);

        if (player.heldItem == entt::null)
            continue;

        const entt::entity item    = player.heldItem;
        ItemHandler const& handler = registry.get<ItemHandler>(item);
        handler.handler->onUpdateHeld(dt, registry, playerEntity, item);
        if (player.useItem)
        {
            handler.handler->onUseUpdate(dt, registry, playerEntity, item);
        }

        registry.patch<Player>(playerEntity, [](Player& p) { p.useItem = false; });
    }
}
