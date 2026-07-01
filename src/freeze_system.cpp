#include "freeze_system.hpp"
#include "components.hpp"
#include <entt/entt.hpp>

void FreezeSystem::update(float dt)
{
    // update frozen entities in PhysicsSystem::updateMovement

    // update and cleanup freeze cone entities
    auto coneView = registry.view<FreezeCone>();
    for (auto entity: coneView)
    {
        FreezeCone& cone = registry.get<FreezeCone>(entity);

        // decrement lifetime
        cone.lifetime -= dt;

        // destroy cone entity when lifetime expires
        if (cone.lifetime <= 0.0f)
        {
            registry.destroy(entity);
        }
    }
}
