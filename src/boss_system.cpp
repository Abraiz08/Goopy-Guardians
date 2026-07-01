#include "boss_system.hpp"
#include "components.hpp"
#include "projectile_system.inl"
#include <iostream>

BossSystem::BossSystem(entt::registry& r, GameGrid& g, SpawnSystem& spawner)
    : System(r, g)
    , spawnSystem(spawner)
{
    // std::cout << "[BossSystem] Initialized" << std::endl;
}

void BossSystem::update(float deltaTime)
{
    // Get all boss entities with the required components
    auto bossView = registry.view<Tag<Tag_Enemy_Boss>, BossDecisionTree, Health, Position>();

    for (auto bossEntity: bossView) { evaluateBossDecisionTree(bossEntity, deltaTime); }
}

void BossSystem::evaluateBossDecisionTree(entt::entity bossEntity, float deltaTime)
{
    auto&       decisionTree = registry.get<BossDecisionTree>(bossEntity);
    const auto& health       = registry.get<Health>(bossEntity);
    const auto& position     = registry.get<Position>(bossEntity);
    const auto& stats        = registry.get<EnemyStats>(bossEntity);

    // update decision state
    float healthPercent = health.max > 0 ? static_cast<float>(health.current) / static_cast<float>(health.max) : 0.0f;

    // Boss only shoots projectiles when it has reached its target (isAttacking is true) as opposed to when moving
    if (stats.isAttacking)
    {
        updateBossProjectiles(bossEntity, deltaTime, healthPercent);
    }

    // Boss spawns minions regardless of attacking state
    updateBossMinions(bossEntity, deltaTime, healthPercent);
}

void BossSystem::updateBossProjectiles(entt::entity bossEntity, float deltaTime, float healthPercent)
{
    auto& decisionTree = registry.get<BossDecisionTree>(bossEntity);

    // Update the cooldown timer that triggers a new volley
    decisionTree.shootCooldownTimer += deltaTime;

    if (decisionTree.shootCooldownTimer >= decisionTree.shootCooldownPeriod)
    {
        // reset
        decisionTree.shootCooldownTimer = 0.0f;

        // If health > 50%: shoot 1 projectile, else 2 projectiles (staggered)
        int projectilesToShoot = (healthPercent > 0.5f) ? 1 : 2;
        decisionTree.pendingProjectiles += projectilesToShoot;
    }

    // Stagger firing of pending projectiles
    if (decisionTree.pendingProjectiles > 0)
    {
        decisionTree.projectileIntervalTimer += deltaTime;
        if (decisionTree.projectileIntervalTimer >= decisionTree.projectileInterval)
        {
            decisionTree.projectileIntervalTimer = 0.0f;

            const auto& position = registry.get<Position>(bossEntity);
            shootProjectileAtTarget(bossEntity, position.pos);
            decisionTree.pendingProjectiles--;

            // std::cout << "[BOSS] Fired projectile at current target. Remaining: " << decisionTree.pendingProjectiles
            // << std::endl;
        }
    }
}

void BossSystem::updateBossMinions(entt::entity bossEntity, float deltaTime, float healthPercent)
{
    auto& decisionTree = registry.get<BossDecisionTree>(bossEntity);

    decisionTree.minionSpawnTimer += deltaTime;
    if (decisionTree.minionSpawnTimer >= decisionTree.minionSpawnPeriod)
    {
        decisionTree.minionSpawnTimer = 0.0f;
        spawnBossMinions(bossEntity, healthPercent);
    }
}

void BossSystem::shootProjectileAtTarget(entt::entity bossEntity, const glm::vec2& bossPos)
{
    // Get boss's current target from EnemyStats (could be tower OR hive)
    const auto& stats = registry.get<EnemyStats>(bossEntity);

    // Validate target exists
    if (stats.target == entt::null || !registry.valid(stats.target))
    {
        std::cerr << "[BossSystem] Boss has no valid target - cannot shoot" << std::endl;
        return;
    }

    // Get target position (tower or hive)
    const auto& targetPos = registry.get<Position>(stats.target);

    // Get boss decision tree parameters
    const auto& decisionTree = registry.get<BossDecisionTree>(bossEntity);

    // Calculate direction from boss to its current target
    glm::vec2 direction = targetPos.pos - bossPos;
    float     distance  = glm::length(direction);

    if (distance > 0.0001f)
    {
        direction = glm::normalize(direction);
    }
    else
    {
        // Default direction if boss is at target position (shouldn't happen)
        direction = glm::vec2(0.0f, -1.0f);
    }

    // Create a projectile that targets the boss's current target
    Position projectileSource;
    projectileSource.pos = bossPos;

    // Spawn the projectile using the existing (O) projectile system
    entt::entity projectile = spawnDirectionalProjectile(
        registry,
        projectileSource,
        direction,
        decisionTree.projectileSpeed,
        decisionTree.projectileDamage,
        distance + 24.0f // Max distance slightly beyond target to ensure it reaches
    );
}

void BossSystem::spawnBossMinions(entt::entity bossEntity, float healthPercent)
{
    // Health thresholds are inclusive as specified
    // >= 75%: one NORMAL targeting towers
    // >= 50%: one TANK targeting towers, one NORMAL targeting towers
    // <= 50%: 2 BLITZ targeting hive, 1 TANK targeting a tower

    const auto& bossPos = registry.get<Position>(bossEntity);

    auto spawnMinion = [&](EnemyType type, TargetFlag target)
    {
        entt::entity e = spawnSystem.spawnEnemyAtWorldPosition(type, bossPos.pos, target); // spawn at boss's position
        if (registry.valid(e))
        {
            registry.emplace<Minion>(e);
        }
    };

    if (healthPercent >= 0.75f)
    {
        spawnMinion(EnemyType::NORMAL, TargetFlag::TOWER);
    }
    else if (healthPercent >= 0.5f)
    {
        spawnMinion(EnemyType::TANK, TargetFlag::TOWER);
        spawnMinion(EnemyType::NORMAL, TargetFlag::TOWER);
    }
    else
    {
        spawnMinion(EnemyType::BLITZ, TargetFlag::HIVE);
        spawnMinion(EnemyType::BLITZ, TargetFlag::HIVE);
        spawnMinion(EnemyType::TANK, TargetFlag::TOWER);
    }
    // Yes I'm aware the change to spawnSystem.spawnEnemy()'s return type is redundant in this iteration - was there to
    // optimise the "limit" on enemies spawned.
}
