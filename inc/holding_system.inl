#pragma once

#include <entt/entt.hpp>
#include "components.hpp"

template<typename... Args>
inline entt::entity spawnEmptyHoldable(
    entt::registry& r, glm::vec2 pos, std::string spriteName, std::string interactableText, Args... args
)
{
    auto out = r.create();
    r.emplace<Tag<Tag_Item>>(out);
    r.emplace<Position>(out, Position{.pos = pos});
    r.emplace<SpriteRenderer>(out, SpriteRenderer{.spriteName = spriteName, .visible = true, .bakeStrength = 0.75});

    r.emplace<RenderLayer<RenderLayer_World>>(out);
    r.emplace<Interactable>(
        out,
        Interactable{.priority = InteractablePriority_Item, .interactableText = interactableText, .canPickup = true}
    );

    // cool new C++ stuffs I didn't know about
    // https://stackoverflow.com/questions/7230621/how-can-i-iterate-over-a-packed-variadic-template-argument-list
    // https://stackoverflow.com/questions/68872572/lambda-call-operator-and-parenthesized-lambda/68872590#68872590
    (
        [&]
        {
            r.emplace<Args>(out, args);
        }(),
        ...
    );
    r.emplace<HighlightBox>(out, 1.0f, false);
    r.emplace<TextRenderer>(
        out,
        TextRenderer{
            .text      = "",
            .fontScale = 20.0f,
            .color     = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f},
            .startPos  = glm::vec2{-8.0f, -40.0f},
            .visible   = false
    }
    );

    return out;
}
