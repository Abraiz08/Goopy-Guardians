#pragma once
#include <vector>
#include <components.hpp>
#include <entt/entt.hpp>

struct CollisionEvent
{
    entt::entity& entityA;
    entt::entity& entityB;
};

class CollisionSystem
{
public:
    CollisionSystem(entt::registry& r);
    ~CollisionSystem();

private:
    bool areColliding(entt::entity entityA, entt::entity entityB);

    entt::registry& registry;
};
