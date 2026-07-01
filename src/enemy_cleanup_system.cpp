#include "enemy_cleanup_system.hpp"
#include "components.hpp"
#include "mineral_system.hpp"
#include <iostream>

void EnemyCleanupSystem::update(float dt)
{
    auto view = registry.view<Tag<Tag_HealthModified>, Tag<Tag_Enemy>, Health>();

    std::vector<entt::entity> toDestroy{};
    for (const auto& e: view)
    {
        Health const& h = registry.get<Health>(e);
        if (h.current <= 0.f)
        {
            toDestroy.push_back(e);
        }
    }

    for (const auto& e: toDestroy) registry.destroy(e);
}
