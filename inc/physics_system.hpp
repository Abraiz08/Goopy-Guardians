#pragma once
#include <entt/entt.hpp>

#include "system.hpp"

class PhysicsSystem : public System
{
public:
    PhysicsSystem(entt::registry& r, GameGrid& g)
        : System(r, g)
    {
    }

    void update(float deltaTime);

private:
    // update functions for various applications
    void applyDecelerationToPlayer(float deltaTime);
    void updateMovement(float deltaTime);
    void resolvePlayerMapCollisions(float deltaTime);
    void resolveEnemyMapCollisions(
        float deltaTime
    ); // so enemy stops moving when it reaches an egg/tower. Stops and starts attacking.

    // Collision helper methods
    bool checkCircleCollision(float x, float y, float radius) const;
    bool checkEnemyCircleCollision(float x, float y, float radius) const; // DEPRECATED
    // Add more as needed: updateProjectiles, updateCollisions, etc.
};
