#pragma once
#include <entt/entt.hpp>
#include "entt/entity/fwd.hpp"
#include "system.hpp"
#include "components.hpp"
#include <random>

class DropSystem : System
{
private:
    std::random_device                    rd;
    std::default_random_engine            re;
    std::geometric_distribution<int>      dist;
    std::uniform_real_distribution<float> unif;

    int          enhancerDropsThisWave = 0;
    unsigned int lastWaveNumber        = 0;

    inline entt::entity makeCommonDrop();
    inline entt::entity makeUncommonDrop();
    inline entt::entity makeRareDrop();
    inline entt::entity makeEpicDrop();
    inline entt::entity makeLegendaryDrop();

    void dropOnEnemyDestroy(entt::registry& r, entt::entity enemy);

    inline void resetEnhancerDrops(Wave& wave);

public:
    DropSystem(entt::registry& r, GameGrid& gg);
    ~DropSystem();

    virtual void update(float dt) override {}

    void startDropSystem();
};

#include "drop_system.inl"
