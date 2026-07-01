#pragma once
#include "components.hpp"

#include "system.hpp"

class HoldingSystem : System
{
public:
    HoldingSystem(entt::registry& r, GameGrid& g)
        : System(r, g)
    {
    }

    ~HoldingSystem() = default;
    void update(float dt) override;
};

template<typename T>
inline entt::entity spawnEmptyHoldable(
    entt::registry& r, glm::vec2 pos, std::string spriteName, std::string interactableText = ""
);

#include "holding_system.inl"
