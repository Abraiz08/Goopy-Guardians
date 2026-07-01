#pragma once
#include <string>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "enhancer_system.hpp"
#include "items/item.hpp"
#include "components.hpp"
#include "holding_system.inl"
#include <sstream>
#include <iomanip>

class EnhancerItem : public Item
{
protected:
    EnhancerItem()           = default;
    ~EnhancerItem() override = default;

    // Keep enhancers non-usable
    bool canUse(float, entt::registry&, entt::entity, entt::entity) override { return false; }

    void onUse(float, entt::registry&, entt::entity, entt::entity) override { /* no-op */ }

public:
    // Factory to create an enhancer item entity
    static inline entt::entity spawnEnhancerItem(
        entt::registry&                   r,
        glm::vec2                         pos,
        const TowerStats::towerModifiers& mods,
        Rarity                            rarity,
        const std::string&                spriteName = "base_enhancer"
    )
    {
        const std::string interactableText = formatModifiers(mods) + "\n@e_key@: Place";
        const auto        e                = spawnEmptyHoldable<ItemHandler, EnhancerHolder>(
            r,
            pos,
            spriteName,
            interactableText,
            ItemHandler{.handler = &sEnhancerItem},
            EnhancerHolder{.modifiers = mods, .rarity = rarity}
        );

        /*r.patch<SpriteRenderer>(
            e, [&](SpriteRenderer& sr) { sr.tint = EnhancerSystem::getEnhancerTint(mods, rarity); }
        );*/

        // make the enhancer item sprite lighter, more transparent, and smaller than a placed enhancer
        r.patch<SpriteRenderer>(
            e,
            [&](SpriteRenderer& sr)
            {
                glm::vec4 baseTint = EnhancerSystem::getEnhancerTint(mods, rarity);
                sr.tint            = glm::vec4(baseTint.r, baseTint.g, baseTint.b, 0.5f);
            }
        );

        return e;
    }

    // helper function that parses the enhancer modifiers into text
    static inline std::string formatModifiers(const TowerStats::towerModifiers& m)
    {
        std::ostringstream ssModifier;

        ssModifier << "Enhancer \n(";
        ssModifier << std::fixed << std::setprecision(2);

        bool first = true;
        auto add   = [&](const std::string& name, float value, const std::string& suffix = "")
        {
            if (value == 0)
                return;

            if (!first)
                ssModifier << "\n";
            first = false;
            ssModifier << name;
            if (value > 0)
                ssModifier << "+";
            ssModifier << value << suffix;
        };

        // Flat modifiers
        add("Health: ", m.healthFlat);
        add("Fire Cooldown: ", m.fireCooldownFlat);
        add("Projectile Damage: ", m.projectileDamageFlat);
        add("Projectile Speed: ", m.projectileSpeedFlat);
        add("Attack Range: ", m.attackRangeFlat);
        add("Goop Cost: ", m.goopCostFlat);

        // Percent modifiers
        add("Health: ", m.healthPercent * 100.f, "%");
        add("Fire Cooldown: ", m.fireCooldownPercent * 100.f, "%");
        add("Projectile Damage: ", m.projectileDamagePercent * 100.f, "%");
        add("Projectile Speed: ", m.projectileSpeedPercent * 100.f, "%");
        add("Attack Range: ", m.attackRangePercent * 100.f, "%");
        add("Goop Cost: ", m.goopCostPercent * 100.f, "%");

        ssModifier << ")";

        return ssModifier.str();
    }

    static EnhancerItem sEnhancerItem;
};
