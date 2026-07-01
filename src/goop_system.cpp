#include "components.hpp"
#include <entt/entt.hpp>
#include "goop_system.hpp"
#include "modules/module.hpp"
#include <glm/glm.hpp>

const std::map<unsigned int, unsigned int> GoopSystem::mineralsToGoop{
    {0,  100},
    {1,  200},
    {2,  300},
    {3,  400},
    {4,  500},
    {5,  600},
    {6,  700},
    {7,  800},
    {8,  900},
    {9, 1000}
};

void GoopSystem::update(float dt)
{
    // update the goop capacity based on how many minerals we have stored
    registry.patch<GameInfo>(
        registry.view<GameInfo>().front(),
        [&](GameInfo& gi)
        { gi.goopCapacity = mineralsToGoop.at(glm::clamp(getMineralInterval(gi.mineralCount), 0u, 9u)); }
    );

    // update the goop active amount
    unsigned int goopAcc = 0;
    for (const entt::entity& entity: registry.view<Tower>())
    {
        Tower const& tower = registry.get<Tower>(entity);
        goopAcc += tower.isOn ? Module::getGoopCostOn(registry, entity) : 0;
    }
    registry.patch<GameInfo>(registry.view<GameInfo>().front(), [&](GameInfo& gi) { gi.goopActive = goopAcc; });
}
