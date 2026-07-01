#pragma once
#include "system.hpp"
#include "animation_bank.hpp"

class AnimationSystem : public System
{
public:
    AnimationSystem(entt::registry& r, GameGrid& g, AnimationBank& ab)
        : System(r, g)
        , animationBank(ab)
    {
    }

    void update(float dt) override;

private:
    AnimationBank& animationBank;
};
