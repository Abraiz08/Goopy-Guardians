#pragma once
#include "components.hpp"
#include "system.hpp"
#include <bit>
#include <map>

class GoopSystem : System
{
public:
    GoopSystem(entt::registry& r, GameGrid& g)
        : System(r, g) {};
    ~GoopSystem() = default;

    virtual void update(float dt) override;

    inline bool overGoopCapacity() const
    {
        GameInfo const& gi = registry.get<GameInfo>(registry.view<GameInfo>().front());
        return gi.goopActive > gi.goopCapacity;
    }

    inline static unsigned int mineralsToNextLevel(unsigned int mineralCount)
    {
        unsigned int current = getMineralInterval(mineralCount);

        unsigned int nextThreshold = (1u << current) * 100;

        if (mineralCount >= nextThreshold)
            return 0;
        return nextThreshold - mineralCount;
    }

private:
    inline static unsigned int getMineralInterval(unsigned int mineralCount)
    {
        mineralCount /= 100;
        unsigned int i = 0;
        while (mineralCount > 0)
        {
            mineralCount = mineralCount >> 1;
            ++i;
        }
        return i;
    }

    static const std::map<unsigned int, unsigned int> mineralsToGoop;
};
