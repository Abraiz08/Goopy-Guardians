#include "drop_system.hpp"
#include <entt/entt.hpp>
#include <random>
#include "components.hpp"
#include "entt/entity/entity.hpp"
#include "entt/entity/fwd.hpp"
#include "game_grid.hpp"
#include "mineral_system.hpp"
#include "macros.hpp"

/*
std::random_device               DropSystem::rd{};
std::default_random_engine       DropSystem::re{rd()};
std::geometric_distribution<int> DropSystem::dist{0.35};
*/

void DropSystem::startDropSystem()
{
    registry.on_destroy<Tag<Tag_Enemy>>().connect<&DropSystem::dropOnEnemyDestroy>(this);
}

DropSystem::DropSystem(entt::registry& r, GameGrid& gg)
    : System(r, gg)
    , re(rd())
    , dist(0.5f)
    , unif(0.f, 1.f)
{
    // TODO: update based on enemy type
    // registry.on_destroy<Tag<Tag_Enemy>>().connect<&DropSystem::dropOnEnemyDestroy>(this);
}

DropSystem::~DropSystem()
{
    registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
}

inline void DropSystem::resetEnhancerDrops(Wave& wave)
{
    if (wave.round != lastWaveNumber || wave.state == WaveState_NewRound || wave.state == WaveState_Prep)
    {
        lastWaveNumber        = wave.round;
        enhancerDropsThisWave = 0;
    }
}

void DropSystem::dropOnEnemyDestroy(entt::registry& r, entt::entity enemy)
{
    auto waveView = registry.view<Wave>();
    if (waveView.empty())
        return;

    entt::entity waveEntity = *waveView.begin();
    Wave&        wave       = registry.get<Wave>(waveEntity);

    [[unlikely]]
    if (!registry.view<Tutorial>().empty())
    {
        // do special tutorial drops
        return;
    }
    // we want some value on [0, Rarity::Count)
    /*
    int a, b, s, t;
    a       = 0;
    b       = (int)((int)Rarity::Count-1);
    s       = dist.min();
    t       = dist.max();
    int rnd = dist(re);
    DEBUG_PRINTLN("RAND: " << rnd);
    Rarity          rarity = (Rarity)((((rnd + a) * (t-s)) / (b-b)) - s);
    DEBUG_PRINTLN("RARE: " << (int)rarity);
    */

    resetEnhancerDrops(wave);

    Rarity          rarity = (Rarity)(dist(re));
    Position const& pos    = r.get<Position>(enemy);

    // Enforce enhancer cap
    const bool reachedEnhancerCap =
        enhancerDropsThisWave >= static_cast<int>(std::clamp(static_cast<int>(wave.round / 3), 1, 3));
    const bool isEnhancerRarity = rarity == Rarity::Common || rarity == Rarity::Uncommon || rarity == Rarity::Rare;

    if (reachedEnhancerCap && isEnhancerRarity)
    {
        rarity = Rarity::None;
    }

    entt::entity out = entt::null;
    switch (rarity)
    {
        case Rarity::None:
            break;
        case Rarity::Mineral:
            MineralSystem::spawnMineral(r, pos.x, pos.y);
            break;
        case Rarity::Common:
            out = makeCommonDrop();
            break;
        case Rarity::Uncommon:
            out = makeUncommonDrop();
            break;
        case Rarity::Rare:
            out = makeRareDrop();
            break;
        case Rarity::Epic:
            out = makeEpicDrop();
            break;
        case Rarity::Legendary:
            [[fallthrough]];
        default:
            out = makeLegendaryDrop();
            break;
    }
    if (out != entt::null)
    {
        r.patch<Position>(out, [&pos](Position& p) { p = pos; });

        if (r.any_of<EnhancerHolder>(out))
        {
            ++enhancerDropsThisWave;
        }
    }
}
