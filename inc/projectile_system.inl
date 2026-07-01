#pragma once
#include "GLFW/glfw3.h"
#include "components.hpp"
#include "collision_mesh.hpp"
#include "entt/entity/fwd.hpp"
#include "glm/gtx/norm.hpp"
#include <glm/glm.hpp>
#include <project_path.hpp>

inline entt::entity spawnLinearInterpolatedProjectile(
    entt::registry& r, Position source, entt::entity target, float timeToHit, int damage
)
{
    entt::entity out = r.create();

    r.emplace<InterpolatedProjectile>(
        out,
        InterpolatedProjectile{
            .p               = TrackingProjectile{.source = source, .dest = target, .damage = damage},
            .elapsedTime     = 0.f,
            .expectedEndTime = timeToHit,
    }
    );
    r.emplace<Position>(out, source);
    r.emplace<Tag<Tag_LinearProjectile>>(out);
    r.emplace<SpriteRenderer>(out, "projectile_base", true);
    r.emplace<RenderLayer<RenderLayer_Projectiles>>(out);
    r.emplace<Motion>(out, glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f), 0.f);

    return out;
}

inline entt::entity spawnReroutingProjectile(
    entt::registry& r, Position source, entt::entity target, float speed, int damage, std::string projectile_type
)
{
    entt::entity out = r.create();

    r.emplace<ReroutingProjectile>(
        out,
        ReroutingProjectile{
            .p =
                TrackingProjectile{
                                   .source = source,
                                   .dest   = target,
                                   .damage = damage,
                                   },
            .speed = speed,
    }
    );
    r.emplace<Position>(out, std::forward<Position>(source));
    r.emplace<Tag<Tag_ReroutingProjectile>>(out);
    r.emplace<SpriteRenderer>(out, projectile_type, true);
    r.emplace<RenderLayer<RenderLayer_Projectiles>>(out);
    r.emplace<Motion>(out, glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f), 0.f);

    return out;
}

inline entt::entity spawnDirectionalProjectile(
    entt::registry& r,
    Position        source,
    glm::vec2       direction,
    float           speed,
    int             damage,
    float           maxDistance,
    entt::entity    sourceEntity = entt::null
)
{
    entt::entity out = r.create();

    // Normalize direction
    glm::vec2 dir = direction;
    float     len = glm::length(dir);
    if (len <= 0.0001f)
    {
        dir = glm::vec2(1.f, 0.f);
    }
    else
    {
        dir /= len;
    }

    r.emplace<DirectionalProjectile>(
        out,
        DirectionalProjectile{
            .sourceEntity = sourceEntity,
            .damage       = damage,
            .speed        = speed,
            .traveled     = 0.f,
            .maxDistance  = maxDistance,
        }
    );
    r.emplace<Position>(out, source);
    r.emplace<Tag<Tag_DirectionalProjectile>>(out);
    r.emplace<SpriteRenderer>(out, "projectile_radial", true);
    r.emplace<RenderLayer<RenderLayer_Projectiles>>(out);
    r.emplace<Motion>(out, dir * speed, glm::vec2(1.f, 1.f), atan2(dir.y, dir.x));

    return out;
}

inline entt::entity spawnMortarProjectile(
    entt::registry& r,
    Position        source,
    glm::vec2       targetWorldPos,
    float           flightTime,
    float           arcHeight,
    int             damage,
    float           explosionRadius
)
{
    entt::entity e = r.create();
    r.emplace<MortarProjectile>(
        e,
        MortarProjectile{
            .source          = source.pos,
            .target          = targetWorldPos,
            .elapsedTime     = 0.f,
            .duration        = glm::max(0.01f, flightTime),
            .arcHeight       = arcHeight,
            .damage          = damage,
            .explosionRadius = explosionRadius,
        }
    );
    r.emplace<Position>(e, source);
    r.emplace<SpriteRenderer>(e, "projectile_mortar", true);
    r.emplace<RenderLayer<RenderLayer_Projectiles>>(e);
    r.emplace<Motion>(e, glm::vec2(0.f), glm::vec2(1.f, 1.f), 0.f);
    return e;
}

inline void applyDamageFlash(entt::registry& registry, entt::entity target)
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
}

inline CollisionMesh* getExplosionCircleMesh()
{
    static CollisionMesh* sExplosionMesh = nullptr;
    if (!sExplosionMesh)
    {
        sExplosionMesh            = new CollisionMesh();
        const std::string objPath = PROJECT_SOURCE_DIR + std::string("assets/meshes/tower_range.obj");
        if (!sExplosionMesh->loadFromOBJ(objPath))
        {
            printf("Failed to load explosion indicator\n");
        }
    }
    return sExplosionMesh;
}

inline void spawnExplosionIndicator(entt::registry& r, glm::vec2 center, float radius)
{
    entt::entity e = r.create();
    r.emplace<Position>(e, center.x, center.y);
    r.emplace<Motion>(e, glm::vec2(0.0f), glm::vec2(1.0f, 1.0f), 0.0f);
    r.emplace<MeshRenderer>(
        e,
        MeshRenderer{
            .mesh    = getExplosionCircleMesh(),
            .visible = true,
            .scale   = glm::vec3(radius * 2.0f, radius * 2.0f, 1.0f),
            .color   = glm::vec4(1.0f, 0.1f, 0.1f, 0.25f), // red, semi-transparent
        }
    );
    r.emplace<RenderLayer<RenderLayer_WorldUI>>(e);
    r.emplace<ExplosionIndicator>(e, ExplosionIndicator{.duration = 0.35f, .timer = 0.35f, .startAlpha = 0.25f});
}

inline void applyAoEDamage(entt::registry& r, glm::vec2 center, float radius, int damage)
{
    float r2        = radius * radius;
    auto  enemyView = r.view<Position, Tag<Tag_Enemy>>();
    for (auto enemy: enemyView)
    {
        const Position& ep = enemyView.get<Position>(enemy);
        if (glm::distance2(ep.pos, center) <= r2)
        {
            if (Health* hp = r.try_get<Health>(enemy))
            {
                r.patch<Health>(enemy, [&](Health& h) { h.current -= damage; });
                r.emplace_or_replace<Tag<Tag_HealthModified>>(enemy);
                applyDamageFlash(r, enemy);
            }
        }
    }
}
