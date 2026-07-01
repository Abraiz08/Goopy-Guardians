#include "tools/wrench_tool.hpp"
#include <chrono>
#include <entt/entt.hpp>
#include <sstream>
#include "components.hpp"
#include "audio_system.hpp"

WrenchToolItem WrenchToolItem::sWrenchToolItem{};

bool WrenchToolItem::canUse(float dt, entt::registry& r, entt::entity player, entt::entity item)
{
    Player const& p      = r.get<Player>(player);
    Wrench const& wrench = r.get<Wrench>(item);

    if (r.all_of<Tower, Health>(p.lookingAt) && wrench.timer.count() <= 0.f)
        return true;
    return false;
}

void WrenchToolItem::onUse(float dt, entt::registry& r, entt::entity player, entt::entity item)
{
    Wrench const& wrench = r.get<Wrench>(item);
    r.patch<Wrench>(item, [](Wrench& w) { w.timer = w.cooldown; });
    Player const& p = r.get<Player>(player);
    r.patch<Health>(p.lookingAt, [&](Health& hp) { hp.current = std::min(hp.max, hp.current + wrench.healthRepair); });

    // Save original tint and set to red when cooldown starts
    if (r.all_of<SpriteRenderer>(item))
    {
        SpriteRenderer const& sr = r.get<SpriteRenderer>(item);
        r.patch<Wrench>(item, [&sr](Wrench& w) { w.originalTint = sr.tint; });
        r.patch<SpriteRenderer>(item, [](SpriteRenderer& sr) { sr.tint = {0.75f, 0.5f, 0.5f, 1.0f}; });
    }

    Audio::playSound("repair", 0.7f);
}

void WrenchToolItem::onUpdate(float dt, entt::registry& r, entt::entity item)
{
    bool wasOnCooldown = r.get<Wrench>(item).timer.count() > 0.f;

    Wrench const& w = r.patch<Wrench>(
        item,
        [dt](Wrench& w)
        {
            if (w.timer.count() > 0.f)
                w.timer -= std::chrono::duration<float>(dt);
        }
    );

    r.patch<Interactable>(
        item,
        [&w](Interactable& i)
        {
            std::stringstream ss;
            ss << "Wrench \n@e_key@: Fix tower (increase hp by 10)\nE to use\n";
            if (w.timer.count() <= 0.f)
                ss << "Ready";
            else
                ss << "Cooldown: " << w.timer;
            i.interactableText = ss.str();
        }
    );

    // Restore original tint when cooldown completes
    bool isNowOffCooldown = w.timer.count() <= 0.f;

    if (wasOnCooldown && isNowOffCooldown && r.all_of<SpriteRenderer>(item))
    {
        glm::vec4 originalTint = w.originalTint;
        r.patch<SpriteRenderer>(item, [originalTint](SpriteRenderer& sr) { sr.tint = originalTint; });
    }
}
