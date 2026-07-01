#pragma once
#include "system.hpp"
#include "components.hpp"
#include "hive_system.hpp"
#include "coordinate_system.hpp"
#include "goop_system.hpp"

class HiveSystem : public System
{
public:
    HiveSystem(entt::registry& r, GameGrid& g, GoopSystem& gs)
        : System(r, g)
        , goopSystem(gs) {};
    ~HiveSystem() = default;
    entt::entity spawnHive(float xpos, float ypos);
    void         updateHealth(int amount);

    void update(float dt) override;

private:
    entt::entity hiveEntity;
    GoopSystem&  goopSystem;
    void         addToCollisionMap(entt::entity& e);
};
