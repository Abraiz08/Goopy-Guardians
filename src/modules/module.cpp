#include "modules/module.hpp"
#include <entt/entt.hpp>
#include "components.hpp"

void Module::applyToTower(entt::registry& r, entt::entity tower)
{
    r.patch<Tower>(
        tower,
        [&](Tower& t)
        {
            t.currentModule = this;
            t.goopCost      = t.isOn ? getBaseStats().goopCost : 0;
        }
    );
    r.patch<TowerStats>(tower, [&](TowerStats& ts) { ts.baseStats = getBaseStats(); });
    r.patch<SpriteRenderer>(tower, [&](SpriteRenderer& sr) { sr.spriteName = getTowerTextureName(); });
}
