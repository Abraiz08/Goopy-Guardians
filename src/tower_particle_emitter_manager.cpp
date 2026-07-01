#include "tower_particle_emitter_manager.hpp"
#include "components.hpp"
#include "enhancer_system.hpp"
#include "macros.hpp"

TowerParticleEmitterManager::TowerParticleEmitterManager(
    entt::registry& r, entt::entity t, std::vector<entt::entity> enhancers
)
    : registry(r)
    , tower(t)
    , enhancerEmitters()
{
    for (const entt::entity enhancer: enhancers) { emplace(enhancer); }
}

TowerParticleEmitterManager& TowerParticleEmitterManager::operator=(TowerParticleEmitterManager&& manager)
{
    this->removeAllEmitters();

    this->registry         = std::move(manager.registry);
    this->tower            = std::move(manager.tower);
    this->enhancerEmitters = std::move(manager.enhancerEmitters);
    return *this;
}

TowerParticleEmitterManager::TowerParticleEmitterManager(TowerParticleEmitterManager&& manager)
    : registry(manager.registry)
    , tower(manager.tower)
    , enhancerEmitters(std::move(manager.enhancerEmitters))
{
}

TowerParticleEmitterManager::~TowerParticleEmitterManager()
{
    removeAllEmitters();
}

void TowerParticleEmitterManager::TowerParticleEmitterManager::emplace(entt::entity enhancer)
{
    PlacedEnhancer const& pe      = registry.get<PlacedEnhancer>(enhancer);
    const entt::entity    emitter = registry.create();
    enhancerEmitters.emplace(enhancer, emitter);
    registry.emplace<SimpleColoredParticleEmitter>(
        emitter,
        std::move(
            SimpleColoredParticleEmitter{
                .source            = {0.f, 0.f},
                .emitDir           = {0.01f, 0.01f},
                .randomDirStrength = 50.f,
                .shape             = ParticleEmitterShape::Circle,
                .wh                = {32.f, 0.f},
                .color             = {EnhancerSystem::getEnhancerTint(pe.modifiers, pe.rarity), {1.f, 1.f, 1.f, 1.f}},
                .totalLifetime     = {0.5f, 1.f},
                .scaleMinMax       = {0.1f, 5.f},
                .stopEmitting      = false,
                .waitToDestroy     = std::chrono::duration<float>(0.25f),
                .maxParticles      = 10,
    }
        )
    );
    glm::vec2 pos = registry.get<Position>(tower).pos;
    registry.emplace<Position>(
        emitter,
        std::move(
            Position{
                .pos = pos,
            }
        )
    );
}

void TowerParticleEmitterManager::remove(entt::entity enhancer)
{
    if (enhancerEmitters.contains(enhancer))
    {
        if (registry.valid(enhancerEmitters[enhancer]))
            registry.destroy(enhancerEmitters[enhancer]);
        enhancerEmitters.erase(enhancer);
    }
}

void TowerParticleEmitterManager::removeAllEmitters()
{
    for (auto [_, emitter]: enhancerEmitters)
    {
        if (registry.valid(emitter))
            registry.destroy(emitter);
    }
}
