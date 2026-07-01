#pragma once

#include <entt/entt.hpp>
#include "system.hpp"
#include "spawn_system.hpp"

// Boss behavior system
// Manages boss-specific behavior including:
// - Decision tree health-based evaluation for projectile shooting & enemy spawning
// - Spawning projectiles:
//   - If health > 50%: shoot 1 projectile
//   - If health <= 50%: shoot 2 projectiles
// - Spawning minions:
//   - >= 75%: one NORMAL targeting towers
//   - >= 50%: one TANK targeting towers, one NORMAL targeting towers
//   - <= 50%: 2 BLITZ targeting hive, 1 TANK targeting a tower
class BossSystem : public System
{
public:
    BossSystem(entt::registry& r, GameGrid& g, SpawnSystem& spawner);
    ~BossSystem() = default;

    void update(float deltaTime) override;

private:
    SpawnSystem& spawnSystem;

    // Evaluate boss decision tree
    void evaluateBossDecisionTree(entt::entity bossEntity, float deltaTime);

    void updateBossProjectiles(entt::entity bossEntity, float deltaTime, float healthPercent);
    void updateBossMinions(entt::entity bossEntity, float deltaTime, float healthPercent);

    void shootProjectileAtTarget(entt::entity bossEntity, const glm::vec2& bossPos);
    void spawnBossMinions(entt::entity bossEntity, float healthPercent);
};
