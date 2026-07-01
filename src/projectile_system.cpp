#include "projectile_system.hpp"
#include "audio_system.hpp"
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "glm/ext/quaternion_geometric.hpp"
#include "glm/gtx/compatibility.hpp"
#include "glm/gtx/norm.hpp"
#include "macros.hpp"
#include <cmath>

ProjectileSystem::ProjectileSystem(entt::registry& r, GameGrid& g)
    : System(r, g)
{
    // register callbacks for processing damage
    registry.on_destroy<InterpolatedProjectile>().connect<&ProjectileSystem::onDestroyLinearInterpolatedProjectile>(
        this
    );
    registry.on_destroy<ReroutingProjectile>().connect<&ProjectileSystem::onDestroyReroutingProjectile>(this);
    registry.on_destroy<DepositingMineral>().connect<&ProjectileSystem::onDestroyDepositingMineral>(this);
}

ProjectileSystem::~ProjectileSystem()
{
    // deregister callbacks
    registry.on_destroy<InterpolatedProjectile>().disconnect<&ProjectileSystem::onDestroyLinearInterpolatedProjectile>(
        this
    );
    registry.on_destroy<ReroutingProjectile>().disconnect<&ProjectileSystem::onDestroyReroutingProjectile>(this);
    registry.on_destroy<DepositingMineral>().disconnect<&ProjectileSystem::onDestroyDepositingMineral>(this);
}

void ProjectileSystem::update(float dt)
{
    updateLinearInterpolatedProjectiles(dt);
    updateReroutingProjectiles(dt);
    updateDirectionalProjectiles(dt);
    updateMortarProjectiles(dt);
    updateDepositingMinerals(dt);

    updateExplosionIndicators(dt);
    updateDamageFlash(dt);
}

void ProjectileSystem::updateLinearInterpolatedProjectiles(float dt)
{
    auto                      v = registry.view<InterpolatedProjectile, Position, Motion, Tag<Tag_LinearProjectile>>();
    std::vector<entt::entity> fizzle = {};
    for (auto entity: v)
    {
        const auto& [proj, pos, _] = v.get(entity);

        // get target's position, destroy if target not available
        entt::entity target = proj.p.dest;
        if (registry.valid(target)) [[likely]]
        {
            Position const* tpos = registry.try_get<Position>(target);
            if (tpos)
            {
                // has reached its destination
                if (proj.elapsedTime < proj.expectedEndTime)
                {
                    // update position based on lerp from source to target pos
                    registry.patch<Position>(
                        entity,
                        [&](Position& position)
                        {
                            position.pos =
                                glm::lerp(proj.p.source.pos, tpos->pos, proj.elapsedTime / proj.expectedEndTime);
                        }
                    );
                    registry.patch<InterpolatedProjectile>(
                        entity, [&](InterpolatedProjectile& proj) { proj.elapsedTime += dt; }
                    );
                    registry.patch<Motion>(
                        entity,
                        [&](Motion& m)
                        {
                            m.rotation = glm::acos(
                                glm::dot(pos.pos, tpos->pos) / (glm::length(pos.pos) * glm::length(tpos->pos))
                            );
                        }
                    );
                }
                else
                {
                    fizzle.push_back(entity);
                }
            }
            else
            {
                fizzle.push_back(entity);
            }
        }
        else
        {
            // queue for destruction
            fizzle.push_back(entity);
        }
    }

    // clean up projectiles with no destination
    for (auto e: fizzle) registry.destroy(e);
}

void ProjectileSystem::updateReroutingProjectiles(float dt)
{
    auto                      v      = registry.view<ReroutingProjectile, Position, Motion>();
    std::vector<entt::entity> fizzle = {};
    for (auto entity: v)
    {
        const auto& [proj, pos, _] = v.get(entity);

        // get target's position, destroy if target not available
        entt::entity target = proj.p.dest;
        if (registry.valid(target)) [[likely]]
        {
            Position const* tpos = registry.try_get<Position>(target);
            if (tpos)
            {
                // current collision detection -- very jank!
                if (glm::distance2(tpos->pos, pos.pos) <= 100.f)
                {
                    fizzle.push_back(entity);
                }
                else
                {
                    // update velocity based on the target
                    registry.patch<Motion>(
                        entity,
                        [&](Motion& motion)
                        {
                            motion.velocity = glm::normalize(tpos->pos - pos.pos) * proj.speed;
                            motion.rotation = atan2(motion.velocity.y, motion.velocity.x);
                        }
                    );
                }
            }
            else
            {
                fizzle.push_back(entity);
            }
        }
        else
        {
            // queue for destruction
            fizzle.push_back(entity);
        }
    }

    // clean up projectiles with no destination
    for (auto e: fizzle) registry.destroy(e);
}

// TODO: CONFIRM THAT THIS IS ONLY FOR BOSS PROJECTILES NOW
void ProjectileSystem::updateDirectionalProjectiles(float dt)
{
    auto v = registry.view<DirectionalProjectile, Position, Motion, Tag<Tag_DirectionalProjectile>>();
    std::vector<entt::entity> fizzle = {};

    for (auto entity: v)
    {
        const auto& [proj, pos, _] = v.get(entity);
        registry.patch<DirectionalProjectile>(entity, [&](DirectionalProjectile& p) { p.traveled += p.speed * dt; });

        bool hitSomething = false;

        // Check if the source entity is a tower
        bool sourceIsTower = registry.valid(proj.sourceEntity) && registry.all_of<Tag<Tag_Tower>>(proj.sourceEntity);

        // If spawned by a tower, skip collision with all towers and hives
        if (!sourceIsTower)
        {
            auto structureView = registry.view<Position, Health>();
            for (auto structureEntity: structureView)
            {
                // Skip the source entity that spawned this projectile
                if (structureEntity == proj.sourceEntity)
                    continue;

                // skip enemies/other entities
                bool isTower = registry.all_of<Tag<Tag_Tower>>(structureEntity);
                bool isHive  = registry.all_of<Hive>(structureEntity);

                if (!isTower && !isHive)
                    continue;

                const auto& structurePos        = structureView.get<Position>(structureEntity);
                float       distanceToStructure = glm::distance(pos.pos, structurePos.pos);

                if (distanceToStructure < 20.0f) // Collision threshold
                {
                    // Deal damage to structure (tower or hive)
                    registry.patch<Health>(structureEntity, [&](Health& h) { h.current -= proj.damage; });
                    registry.emplace_or_replace<Tag<Tag_HealthModified>>(structureEntity);

                    // std::cout << "[ProjectileSystem] Directional projectile hit "
                    //           << (isTower ? "tower" : "hive") << " for "
                    //           << proj.damage << " damage!" << std::endl;

                    fizzle.push_back(entity);
                    hitSomething = true;
                    break; // Projectile can only hit one structure
                }
            }
        }

        if (hitSomething)
            continue;

        if (proj.traveled >= proj.maxDistance)
        {
            fizzle.push_back(entity);
            continue;
        }
    }

    // clean up projectiles with no destination
    for (auto e: fizzle) registry.destroy(e);
}

void ProjectileSystem::updateMortarProjectiles(float dt)
{
    auto                      v = registry.view<MortarProjectile, Position, Motion>();
    std::vector<entt::entity> toDestroy;

    for (auto e: v)
    {
        auto [mp, pos, motion] = v.get<MortarProjectile, Position, Motion>(e);

        mp.elapsedTime = glm::min(mp.elapsedTime + dt, mp.duration);
        float t        = mp.duration > 0.f ? (mp.elapsedTime / mp.duration) : 1.f;

        glm::vec2 base = glm::lerp(mp.source, mp.target, t);

        // Vertical parabolic offset
        float     arc    = 4.f * mp.arcHeight * t * (1.0f - t);
        glm::vec2 newPos = base - glm::vec2(0.0f, arc);
        registry.patch<Position>(e, [&](Position& p) { p.pos = newPos; });

        // Rotate sprite as it falls
        glm::vec2 baseVel = (mp.target - mp.source) / glm::max(0.0001f, mp.duration);
        glm::vec2 arcVel  = glm::vec2(0.0f, (mp.arcHeight * (1.0f - 2.0f * t)) / glm::max(0.0001f, mp.duration));
        glm::vec2 vel     = baseVel + arcVel;
        registry.patch<Motion>(e, [&](Motion& m) { m.rotation = std::atan2(vel.y, vel.x); });

        if (mp.elapsedTime >= mp.duration)
        {
            applyAoEDamage(registry, mp.target, mp.explosionRadius, mp.damage);
            spawnExplosionIndicator(registry, mp.target, mp.explosionRadius);
            toDestroy.push_back(e);
        }

        registry.patch<MortarProjectile>(e, [&](MortarProjectile& w) { w = mp; });
    }

    for (auto e: toDestroy) registry.destroy(e);
}

void ProjectileSystem::onDestroyLinearInterpolatedProjectile(entt::registry& r, entt::entity e)
{
    // if this entity is destroyed, it means that the projectile has reached its destination and should damage the
    // target
    const auto& proj = r.get<InterpolatedProjectile>(e);

    // check if the target is valid, and also that we *should* have reached the destination
    if (r.valid(proj.p.dest) && proj.elapsedTime >= proj.expectedEndTime)
    {
        // DEBUG_PRINTLN(
        //     "LinearInterpolatedProjectile (id: "
        //     << (unsigned int)e
        //     << ") has reached its target (id: "
        //     << (unsigned int)proj.p.dest
        //     << ")."
        // );

        // sanity check
        Health* enemyHealth = r.try_get<Health>(proj.p.dest);
        if (enemyHealth)
        {
            r.patch<Health>(proj.p.dest, [&](Health& h) { h.current -= proj.p.damage; });
            // mark enemy as health modified so cleanup system can process it
            r.emplace_or_replace<Tag<Tag_HealthModified>>(proj.p.dest);
            // apply damage flash effect
            applyDamageFlash(r, proj.p.dest);
        }
        else
        {
            DEBUG_PRINTLN("LinearInterpolatedProjectile TARGET IS NOT AN ENEMY -- NO HEALTH COMPONENT");
        }
    }

    // we can ignore it otherwise and proceed with the destruction
}

void ProjectileSystem::onDestroyReroutingProjectile(entt::registry& r, entt::entity e)
{
    // if this entity is destroyed, it means that the projectile has collided with some entity, and should damage the
    // target
    const auto& proj = r.get<ReroutingProjectile>(e);

    // perform damage (could be AoE, single target, etc. May need to change here, or perhaps in a separate damage
    // system?)
    if (r.valid(proj.p.dest))
    {
        // perform hit, perhaps we need to query the damage system here? TODO
        // sanity check
        Health* enemyHealth = r.try_get<Health>(proj.p.dest);
        if (enemyHealth)
        {
            // DEBUG_PRINTLN(
            //     "ReroutingProjectile (id: "
            //     << (unsigned int)e
            //     << ") has reached its target (id: "
            //     << (unsigned int)proj.p.dest
            //     << ")."
            // );

            r.patch<Health>(proj.p.dest, [&](Health& h) { h.current -= proj.p.damage; });
            // mark enemy as health modified so cleanup system can process it
            r.emplace_or_replace<Tag<Tag_HealthModified>>(proj.p.dest);
            // apply damage flash effect
            applyDamageEffect(proj.p.dest);
        }
        else
        {
            DEBUG_PRINTLN("LinearInterpolatedProjectile TARGET IS NOT AN ENEMY -- NO HEALTH COMPONENT");
        }
    }
}

void ProjectileSystem::updateDepositingMinerals(float dt)
{
    auto                      v      = registry.view<DepositingMineral, Position, Motion>();
    std::vector<entt::entity> fizzle = {};

    for (auto entity: v)
    {
        const auto& [mineral, pos, _] = v.get(entity);

        entt::entity target = mineral.target;
        if (registry.valid(target)) [[likely]]
        {
            Position const* tpos = registry.try_get<Position>(target);
            if (tpos)
            {
                float distance = glm::distance(tpos->pos, pos.pos);

                if (distance <= 15.f)
                {
                    fizzle.push_back(entity);
                }
                else
                {
                    // calculate speed with inverse distance scaling (faster as it gets closer)
                    float baseDistance    = 100.0f;
                    float speedMultiplier = baseDistance / std::max(distance, 10.0f);
                    float currentSpeed    = std::min(mineral.speed * speedMultiplier, mineral.maxSpeed);

                    registry.patch<Motion>(
                        entity,
                        [&](Motion& motion) { motion.velocity = glm::normalize(tpos->pos - pos.pos) * currentSpeed; }
                    );
                }
            }
            else
            {
                fizzle.push_back(entity);
            }
        }
        else
        {
            fizzle.push_back(entity);
        }
    }

    for (auto e: fizzle) registry.destroy(e);
}

void ProjectileSystem::onDestroyDepositingMineral(entt::registry& r, entt::entity e)
{
    const auto& mineral = r.get<DepositingMineral>(e);

    if (r.valid(mineral.target))
    {
        Position const* tpos = r.try_get<Position>(mineral.target);
        if (tpos)
        {
            Audio::playSoundAt("deposit", tpos->pos, 0.4f);
        }

        r.patch<GameInfo>(r.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount += 10; });
    }
}

// --------------------------------------------------
void ProjectileSystem::applyDamageEffect(entt::entity target)
{
    // Check if the entity (enemy) has a SpriteRenderer component (if it doesn't, vide spawn system)
    SpriteRenderer* sprite = registry.try_get<SpriteRenderer>(target);
    if (!sprite)
        return;

    // Check if already flashing - if so reset the timer
    DamageFlash* existingFlash = registry.try_get<DamageFlash>(target);
    if (existingFlash)
    {
        // Reset timer for repeated damage display - this implies the enemy can, in theory, remain red for the entirety
        // of its lifespan
        existingFlash->timer = existingFlash->duration;
        return;
    }

    // Create new damage flash component
    DamageFlash flash;
    flash.timer        = flash.duration;
    flash.originalTint = sprite->tint; // Store original tint to restore later

    // Apply red tint (red color with full strength & 0.7 opacity)
    sprite->tint = glm::vec4(1.0f, 0.0f, 0.0f, 0.7f);

    // Add flash component to entity
    registry.emplace<DamageFlash>(target, flash);
    if (registry.all_of<SimpleColoredParticleEmitter>(target))
        registry.patch<SimpleColoredParticleEmitter>(
            target, [](SimpleColoredParticleEmitter& emitter) { emitter.stopEmitting = false; }
        );
    // registry.emplace<SimpleColoredParticleEmitter>(
    //     target,
    //     std::move(
    //         SimpleColoredParticleEmitter{
    //             .source            = {                              0.f,                            0.f},
    //             .emitDir           = {                              0.f,                            1.f},
    //             .randomDirStrength = 5.f,
    //             .shape             = ParticleEmitterShape::Rect,
    //             .wh                = {                             10.f,                           10.f},
    //             .color             = {.start = {1.0f, 0.0f, 0.0f, 1.0f}, .end = {1.0f, 0.0f, 0.0f, 0.f}},
    //             .totalLifetime     = {                             0.1f,                          0.25f},
    //             .scaleMinMax       = {                             0.1f,                            5.f},
    //             .stopEmitting      = false,
    //             .waitToDestroy     = std::chrono::duration<float>(1.0f),
    //             .maxParticles      = 5,
    // }
    //     )
    // );
}

// manage the ExplosionIndicator components
void ProjectileSystem::updateExplosionIndicators(float dt)
{
    auto                      v = registry.view<ExplosionIndicator, MeshRenderer>();
    std::vector<entt::entity> cleanup;
    for (auto e: v)
    {
        auto [ind, mr] = v.get<ExplosionIndicator, MeshRenderer>(e);
        ind.timer -= dt;
        float norm = glm::clamp(ind.timer / glm::max(0.0001f, ind.duration), 0.0f, 1.0f);
        mr.color.a = ind.startAlpha * norm;

        registry.patch<ExplosionIndicator>(e, [&](ExplosionIndicator& w) { w = ind; });
        registry.patch<MeshRenderer>(e, [&](MeshRenderer& w) { w = mr; });

        if (ind.timer <= 0.0f)
            cleanup.push_back(e);
    }
    for (auto e: cleanup) registry.destroy(e);
}

// manage the DamageFlash components (invoked every frame)
void ProjectileSystem::updateDamageFlash(float dt)
{
    auto view = registry.view<DamageFlash, SpriteRenderer>();

    std::vector<entt::entity> toRemove;

    for (auto entity: view)
    {
        auto [flash, sprite] = view.get<DamageFlash, SpriteRenderer>(entity);

        // Countdown the timer
        flash.timer -= dt;

        if (flash.timer <= 0.0f)
        {
            // Flash effect is done/has fully elapsed - restore original tint
            sprite.tint = flash.originalTint;
            // Mark for component removal
            toRemove.push_back(entity);
            if (registry.all_of<SimpleColoredParticleEmitter>(entity))
                registry.patch<SimpleColoredParticleEmitter>(
                    entity, [](SimpleColoredParticleEmitter& emitter) { emitter.stopEmitting = true; }
                );
        }
    }

    // Remove DamageFlash components that are expired
    for (auto entity: toRemove) { registry.remove<DamageFlash>(entity); }
}

/**
Old code for rotation:
// OLD CODE
m.rotation = glm::acos(
    glm::dot(pos.pos, tpos->pos) / (glm::length(pos.pos) * glm::length(tpos->pos))
);
above calculated angle b/w two position vectors from origin which presupposes both angles were measured from 0,0
// NEW CODE
glm::vec2 direction = tpos->pos - pos.pos;
                       to <- from
m.rotation = std::atan2(direction.y, direction.x);
the angle of the direction vector pointing from projectile to target.

To confirm visually:
just see that the sprites are rotated TOWARDS a target. Spawn a -50 percent of the projectile speed to see effect
accurately.

Also should confirm early exit jic.

*/
