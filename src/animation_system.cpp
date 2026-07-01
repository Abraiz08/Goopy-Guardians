#include <cmath>
#include "animation_system.hpp"
#include "animation_bank.hpp"
#include "components.hpp"
#include <iostream>

void AnimationSystem::update(float dt)
{
    auto view = registry.view<SpriteRenderer, AnimationPlayer>();

    for (auto entity: view)
    {
        SpriteRenderer&  spriteRenderer  = view.get<SpriteRenderer>(entity);
        AnimationPlayer& animationPlayer = view.get<AnimationPlayer>(entity);

        Animation animation = animationBank.getAnimation(spriteRenderer.spriteName);

        if (animationPlayer.playing)
        {
            animationPlayer.progressTime += (dt * 1000.0);

            if (animationPlayer.progressTime > animation.duration)
            {
                if (animationPlayer.loop)
                {
                    // animationPlayer.progressTime = fmod(animationPlayer.progressTime, animation.duration);
                    animationPlayer.progressTime = 0.0;
                }
                else
                {
                    animationPlayer.progressTime = animation.duration;
                }
            }
        }
    }
}
