#include "collision_system.hpp"
#include "components.hpp"

CollisionSystem::CollisionSystem(entt::registry& r)
    : registry(r)
{
}

CollisionSystem::~CollisionSystem() {}

bool CollisionSystem::areColliding(entt::entity entityA, entt::entity entityB)
{
    // horizontal overlap check
    Position positionA = registry.get<Position>(entityA);
    Collider colliderA = registry.get<Collider>(entityA);

    Position positionB = registry.get<Position>(entityB);
    Collider colliderB = registry.get<Collider>(entityB);

    float aLeftBound   = positionA.x - (colliderA.width / 2);
    float aRightBound  = positionA.x + (colliderA.width / 2);
    float aTopBound    = positionA.y + (colliderA.height / 2);
    float aBottomBound = positionA.y - (colliderA.height / 2);

    float bLeftBound   = positionB.x - (colliderB.width / 2);
    float bRightBound  = positionB.x + (colliderB.width / 2);
    float bTopBound    = positionB.y + (colliderB.height / 2);
    float bBottomBound = positionB.y - (colliderB.height / 2);

    return (
        aLeftBound < bRightBound && aRightBound > bLeftBound && aTopBound > bBottomBound && aBottomBound < bTopBound
    );
}
