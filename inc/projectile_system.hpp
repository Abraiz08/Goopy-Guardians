#pragma once

#include "entt/entity/fwd.hpp"
#include "projectile_system.inl"
#include <entt/entt.hpp>
#include <glm/glm.hpp>

#include "system.hpp"

// LinearInterpolated projectiles' positions are updated manually in this system
// Their collision is also detected as part of the update pass.
// To trigger the hit effect of this type of projectile, one must destroy that entity

// Rerouting Projectiles' position are NOT updated.
// Instead, they have a `Motion` component that is updated with its new velocity
// Collision detection for this projectile is NOT done in the update loop
// To trigger the hit effect of this type of projectile, one must destroy that entity.

class ProjectileSystem : public System
{
private:
    void updateLinearInterpolatedProjectiles(float dt);
    void updateReroutingProjectiles(float dt);
    void updateDirectionalProjectiles(float dt);
    void updateMortarProjectiles(float dt);
    void updateDepositingMinerals(float dt);

    void updateExplosionIndicators(float dt);
    void updateDamageFlash(float dt);

    void onDestroyLinearInterpolatedProjectile(entt::registry& r, entt::entity e);
    void onDestroyReroutingProjectile(entt::registry& r, entt::entity e);
    void onDestroyDepositingMineral(entt::registry& r, entt::entity e);

    void applyDamageEffect(entt::entity target);

public:
    ProjectileSystem(entt::registry& r, GameGrid& g);
    ~ProjectileSystem();

    void update(float deltaTime) override;
};
