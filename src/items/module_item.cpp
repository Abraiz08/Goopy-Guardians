#include "items/module_item.hpp"
#include <entt/entt.hpp>
#include "components.hpp"
#include "modules/base_module.hpp"

ModuleItem ModuleItem::sModuleItem{};

bool ModuleItem::canUse(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    Player const& player = r.get<Player>(playerEntity);
    return (
        (player.lookingAt != entt::null)     // looking at is not null
        && r.all_of<Tower>(player.lookingAt) // looking at is a tower
    );
}

void ModuleItem::onUse(float dt, entt::registry& r, entt::entity playerEntity, entt::entity item)
{
    Player&      player   = r.get<Player>(playerEntity);
    entt::entity towerEnt = player.lookingAt;

    if (towerEnt == entt::null || !r.valid(towerEnt) || !r.all_of<Tower>(towerEnt) || !r.all_of<ModuleHolder>(item))
        return;

    Tower&        tower          = r.get<Tower>(towerEnt);
    ModuleHolder& heldHolder     = r.get<ModuleHolder>(item);
    Module*       incomingModule = heldHolder.holder;
    Module*       previousModule = tower.currentModule;

    if (incomingModule == nullptr)
        return;

    // Apply the incoming module to the tower
    incomingModule->applyToTower(r, towerEnt);

    // Reset fire cooldown
    r.patch<Tower>(towerEnt, [](Tower& t) { t.sinceLastFired = 0.f; });

    // If the tower previously had a module swap them
    if (previousModule != nullptr && previousModule != &BaseModule::sBaseModule)
    {
        r.patch<ModuleHolder>(item, [previousModule](ModuleHolder& mh) { mh.holder = previousModule; });
        if (r.all_of<SpriteRenderer>(item))
        {
            r.patch<SpriteRenderer>(
                item, [previousModule](SpriteRenderer& sr) { sr.spriteName = previousModule->getModuleTextureName(); }
            );
        }
    }
    // If it was base tower then consume the held module
    else
    {
        r.patch<Player>(playerEntity, [](Player& p) { p.heldItem = entt::null; });
        r.destroy(item);
    }

    const Position& towerPos = r.get<Position>(towerEnt);
    Audio::playSoundAt("module_upgrade", towerPos.pos, 0.2f);
}
