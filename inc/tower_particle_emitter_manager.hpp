#pragma once
#include <entt/entt.hpp>
#include <map>
#include <vector>

class TowerParticleEmitterManager
{
private:
    std::map<entt::entity, entt::entity> enhancerEmitters;
    entt::entity                         tower;
    entt::registry&                      registry;

    void removeAllEmitters();

public:
    TowerParticleEmitterManager(entt::registry& r, entt::entity t, std::vector<entt::entity> enhancers);
    TowerParticleEmitterManager(TowerParticleEmitterManager&& manager);
    TowerParticleEmitterManager& operator=(TowerParticleEmitterManager&& manager);
    ~TowerParticleEmitterManager();

    void emplace(entt::entity enhancer);
    void remove(entt::entity enhancer);
};
