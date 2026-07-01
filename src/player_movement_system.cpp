#include <entt/entt.hpp>

#include "components.hpp"
#include "player_movement_system.hpp"
#include "audio_system.hpp"

namespace
{
struct DashParticleTimer
{
    float emitDuration; // how long to emit before stopping
};

void spawnDashParticle(entt::registry& registry, glm::vec2 pos, glm::vec2 dashDir)
{
    entt::entity particle = registry.create();
    registry.emplace<Position>(particle, Position{.pos = pos});
    registry.emplace<DashParticleTimer>(particle, DashParticleTimer{.emitDuration = 0.08f});
    registry.emplace<SimpleColoredParticleEmitter>(
        particle,
        SimpleColoredParticleEmitter{
            .source            = {                              0.f,                             0.f},
            .emitDir           = -dashDir * 50.f,
            .randomDirStrength = 30.f,
            .shape             = ParticleEmitterShape::Circle,
            .wh                = {                             12.f,                             0.f},
            .color             = {.start = {1.0f, 1.0f, 1.0f, 1.0f}, .end = {0.5f, 0.7f, 1.0f, 0.0f}},
            .totalLifetime     = {                             0.3f,                            0.5f},
            .scaleMinMax       = {                              2.f,                             6.f},
            .stopEmitting      = false,
            .destroyOnStop     = true,
            .waitToDestroy     = std::chrono::duration<float>(0.6f),
            .maxParticles      = 12,
    }
    );
}

void updateDashParticles(entt::registry& registry, float dt)
{
    auto view = registry.view<DashParticleTimer, SimpleColoredParticleEmitter>();
    for (auto entity: view)
    {
        auto& timer = view.get<DashParticleTimer>(entity);
        timer.emitDuration -= dt;

        if (timer.emitDuration <= 0.0f)
        {
            registry.patch<SimpleColoredParticleEmitter>(
                entity, [](SimpleColoredParticleEmitter& em) { em.stopEmitting = true; }
            );
            registry.remove<DashParticleTimer>(entity);
        }
    }
}
} // namespace

void PlayerMovementSystem::update(float dt)
{
    // update dash particle emitters (set stopEmitting after burst)
    updateDashParticles(registry, dt);

    // Only update player entity
    auto view = registry.view<Motion, Player, SpriteRenderer, Position>();

    for (auto entity: view)
    {
        auto&           motion = view.get<Motion>(entity);
        auto&           player = view.get<Player>(entity);
        SpriteRenderer& sr     = view.get<SpriteRenderer>(entity);
        Position const& pos    = view.get<Position>(entity);

        // update dash cooldown
        if (player.dashCooldownTimer > 0.0f)
        {
            player.dashCooldownTimer -= dt;
        }

        // handle dash start
        if (player.dashPressed && !player.isDashing && player.dashCooldownTimer <= 0.0f)
        {
            glm::vec2 dashDir = directionToVec2(player.facingDir);
            // if player has input direction, use that instead
            glm::vec2 inputDir(0.0f);
            if (player.moveLeft)
                inputDir.x -= 1.0f;
            if (player.moveRight)
                inputDir.x += 1.0f;
            if (player.moveUp)
                inputDir.y -= 1.0f;
            if (player.moveDown)
                inputDir.y += 1.0f;

            if (glm::length(inputDir) > 0.0f)
            {
                dashDir = glm::normalize(inputDir);
            }

            player.isDashing         = true;
            player.dashTimer         = player.dashDuration;
            player.dashDirection     = dashDir;
            player.dashCooldownTimer = player.dashCooldown;
            player.dashParticleTimer = 0.0f;

            // spawn initial burst of particles at dash start
            spawnDashParticle(registry, pos.pos, dashDir);

            Audio::playSoundAt("dash", pos.pos, 0.4f);
        }
        player.dashPressed = false;

        // handle active dash
        if (player.isDashing)
        {
            player.dashTimer -= dt;

            // override velocity with dash velocity
            motion.velocity = player.dashDirection * player.dashSpeed;

            // spawn particle trail
            player.dashParticleTimer -= dt;
            if (player.dashParticleTimer <= 0.0f)
            {
                spawnDashParticle(registry, pos.pos, player.dashDirection);
                player.dashParticleTimer = player.dashParticleSpawnInterval;
            }

            if (player.dashTimer <= 0.0f)
            {
                player.isDashing = false;
                // reduce velocity after dash ends for smoother transition
                motion.velocity *= 0.3f;
            }

            continue;
        }

        glm::vec2 inputDirection(0.0f, 0.0f);

        if (player.moveLeft)
        {
            inputDirection.x -= 1.0f;
        }

        if (player.moveRight)
        {
            inputDirection.x += 1.0f;
        }

        if (player.moveUp)
        {
            inputDirection.y -= 1.0f;
        }

        if (player.moveDown)
        {
            inputDirection.y += 1.0f;
        }

        // apply acceleration on input
        if (inputDirection.x != 0.0f || inputDirection.y != 0.0f)
        {
            inputDirection = normalize(inputDirection);
            registry.patch<AnimationPlayer>(entity, [](AnimationPlayer& ar) { ar.playing = true; });

            // update footstep timer and play sound
            player.footstepTimer += dt;
            if (player.footstepTimer >= player.footstepInterval)
            {
                Position const& playerPos = registry.get<Position>(entity);
                Audio::playSoundAt("player_walk", playerPos.pos, 0.1f);
                player.footstepTimer = 0.0f;
            }

            // update facing direction (cardinal only, based on priority)
            if (player.lastDirectionPressed == 1) // horizontal priority
            {
                if (player.moveLeft)
                    player.facingDir = Direction::Left;
                else if (player.moveRight)
                    player.facingDir = Direction::Right;
            }
            else if (player.lastDirectionPressed == 2) // vertical priority
            {
                if (player.moveUp)
                    player.facingDir = Direction::Up;
                else if (player.moveDown)
                    player.facingDir = Direction::Down;
            }
            else // no priority set, use single direction
            {
                if (player.moveLeft)
                    player.facingDir = Direction::Left;
                else if (player.moveRight)
                    player.facingDir = Direction::Right;
                else if (player.moveUp)
                    player.facingDir = Direction::Up;
                else if (player.moveDown)
                    player.facingDir = Direction::Down;
            }

            // update rotation based on facing direction for sprite transformation
            switch (player.facingDir)
            {
                case Direction::Right:
                    registry.patch<SpriteRenderer>(entity, [](SpriteRenderer& sr) { sr.scale.x = -abs(sr.scale.x); });
                    if (player.heldItem != entt::null)
                    {
                        registry.patch<SpriteRenderer>(
                            player.heldItem, [](SpriteRenderer& sr) { sr.scale.x = abs(sr.scale.x); }
                        );
                    }
                    break;
                case Direction::Left:
                    registry.patch<SpriteRenderer>(entity, [](SpriteRenderer& sr) { sr.scale.x = abs(sr.scale.x); });
                    if (player.heldItem != entt::null)
                    {
                        registry.patch<SpriteRenderer>(
                            player.heldItem, [](SpriteRenderer& sr) { sr.scale.x = -abs(sr.scale.x); }
                        );
                    }
                    break;
                case Direction::Up:
                case Direction::Down:
                    break;
            }

            // apply acceleration with brief ramp-up from stationary
            float currentSpeed = length(motion.velocity);
            // min 0.5 to overcome physics deceleration, ramps to full very quickly (at 20% max speed)
            float speedRatio            = glm::clamp(currentSpeed / (player.maxSpeed * 0.2f), 0.5f, 1.0f);
            float effectiveAcceleration = player.acceleration * speedRatio;

            motion.velocity += inputDirection * effectiveAcceleration * dt;

            // clamp to max speed
            currentSpeed = length(motion.velocity);
            if (currentSpeed > player.maxSpeed)
            {
                motion.velocity = normalize(motion.velocity) * player.maxSpeed;
            }
        }
        else
        {
            registry.patch<AnimationPlayer>(
                entity,
                [](AnimationPlayer& ar)
                {
                    ar.playing      = false;
                    ar.progressTime = 0;
                }
            );

            // Grid snapping: when player stops moving, snap to nearest grid cell center
            // Complexity: O(k) - only executes on stop transition, not every frame
            // Uses grid's roundToCellCenter to find closest cell and updates position once
            // Was implemented to make traversability easier
            // if (glm::length(motion.velocity) > 1.0f) // player was moving but now stopped
            // {
            //     glm::vec2 snappedPos = gameGrid.roundToCellCenter(registry.get<Position>(entity).pos);
            //     registry.patch<Position>(entity, [snappedPos](Position& pos) {
            //         pos.pos = snappedPos;
            //     });
            // }
        }
    }
}
