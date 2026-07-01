#pragma once
#include "render_system.hpp"
#include "system.hpp"
#include <chrono>
#include <entt/entt.hpp>
#include <queue>
#include <functional>
#include <vector>

class AlertSystem : public System
{
private:
    struct Alert
    {
        entt::entity outlineEntity;
        entt::entity innerEntity;

        std::string                  spriteName;
        std::chrono::duration<float> limit;
        std::chrono::duration<float> timer        = std::chrono::duration<float>(0.f);
        entt::entity                 targetEntity = entt::null;
        glm::vec2                    target;
    };

    struct AlertLess
    {
        constexpr bool operator()(const Alert& lhs, const Alert& rhs) const
        {
            return lhs.timer.count() > rhs.timer.count();
        }
    };

    class AlertPQ : public std::priority_queue<Alert, std::vector<Alert>, AlertLess>
    {
    public:
        using priority_queue::priority_queue;

        std::vector<Alert>::iterator begin() { return AlertSystem::AlertPQ::priority_queue::c.begin(); }

        std::vector<Alert>::iterator end() { return AlertSystem::AlertPQ::priority_queue::c.end(); }
    };

    AlertPQ       alerts;
    RenderSystem& renderer;

    bool clampAlert(Alert& a);

public:
    AlertSystem(entt::registry& r, GameGrid& gg, RenderSystem& rs);
    virtual ~AlertSystem() = default;

    virtual void update(float dt) override;
    void         addAlert(
                glm::vec2   target,
                float       duration,
                float       spriteScale,
                std::string spriteName,
                glm::vec4   tint = glm::vec4(1.f, 1.f, 1.f, 1.f)
            );
    void addAlert(
        entt::entity e,
        float        duration,
        float        spriteScale,
        std::string  spriteName,
        glm::vec4    tint = glm::vec4(1.f, 1.f, 1.f, 1.f)
    );
};
