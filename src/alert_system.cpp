#ifndef _USE_MATH_DEFINES
    #define _USE_MATH_DEFINES
#endif
#include <cmath>
#include "alert_system.hpp"
#include <chrono>
#include <entt/entt.hpp>
#include "components.hpp"
#include "entt/entity/entity.hpp"
#include "entt/entity/fwd.hpp"
#include "glm/common.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/fwd.hpp"
#include "render_system.hpp"
#include "system.hpp"
#include "macros.hpp"

AlertSystem::AlertSystem(entt::registry& r, GameGrid& gg, RenderSystem& rs)
    : System(r, gg)
    , renderer(rs)
{
}

void AlertSystem::update(float dt)
{
    // clear out any expired timers
    while (!alerts.empty() && (alerts.top().timer >= alerts.top().limit))
    {
        const Alert& a = alerts.top();
        registry.destroy(a.outlineEntity);
        registry.destroy(a.innerEntity);
        alerts.pop();
    }

    // since we increment each timer by the same amount, the invariant for pq is held
    for (Alert& alert: alerts)
    {
        alert.timer += std::chrono::duration<float>(dt);

        // update the position (clamp) and visibility
        bool clamped = clampAlert(alert);
        registry.patch<SpriteRenderer>(alert.outlineEntity, [clamped](SpriteRenderer& sr) { sr.visible = clamped; });
        registry.patch<SpriteRenderer>(alert.innerEntity, [clamped](SpriteRenderer& sr) { sr.visible = clamped; });
    }
}

void AlertSystem::addAlert(glm::vec2 target, float duration, float spriteScale, std::string spriteName, glm::vec4 tint)
{
    Alert alert{
        .outlineEntity = registry.create(),
        .innerEntity   = registry.create(),
        .spriteName    = spriteName,
        .limit         = std::chrono::duration<float>(duration),
        .timer         = std::chrono::duration<float>(0),
        .targetEntity  = entt::null,
        .target        = target,
    };

    registry.emplace<Position>(alert.outlineEntity, Position{.pos = target});
    // for rotation
    registry.emplace<Motion>(alert.outlineEntity);
    registry.emplace<SpriteRenderer>(
        alert.outlineEntity,
        SpriteRenderer{
            .spriteName = "alert_indicator",
            .visible    = false,
            .tint       = tint,
        }
    );
    registry.emplace<IsUI>(alert.outlineEntity);
    registry.emplace<RenderLayer<RenderLayer_UI>>(alert.outlineEntity);

    registry.emplace<Position>(alert.innerEntity, Position{.pos = target});
    registry.emplace<SpriteRenderer>(
        alert.innerEntity,
        SpriteRenderer{
            .spriteName = spriteName,
            .visible    = false,
            .scale      = {spriteScale, spriteScale, 1.f},
    }
    );
    registry.emplace<IsUI>(alert.innerEntity);
    registry.emplace<RenderLayer<RenderLayer_UI>>(alert.innerEntity);

    clampAlert(alert);

    alerts.push(std::move(alert));
}

void AlertSystem::addAlert(entt::entity e, float duration, float spriteScale, std::string spriteName, glm::vec4 tint)
{
    Alert alert{
        .outlineEntity = registry.create(),
        .innerEntity   = registry.create(),
        .spriteName    = spriteName,
        .limit         = std::chrono::duration<float>(duration),
        .timer         = std::chrono::duration<float>(0),
        .targetEntity  = e,
    };

    registry.emplace<Position>(alert.outlineEntity, Position{.pos = registry.get<Position>(e).pos});
    // for rotation
    registry.emplace<Motion>(alert.outlineEntity);
    registry.emplace<SpriteRenderer>(
        alert.outlineEntity,
        SpriteRenderer{
            .spriteName = "alert_indicator",
            .visible    = false,
            .tint       = tint,
        }
    );
    registry.emplace<IsUI>(alert.outlineEntity);
    registry.emplace<RenderLayer<RenderLayer_UI>>(alert.outlineEntity);

    registry.emplace<Position>(alert.innerEntity, Position{.pos = registry.get<Position>(e).pos});
    registry.emplace<SpriteRenderer>(
        alert.innerEntity,
        SpriteRenderer{
            .spriteName = spriteName,
            .visible    = false,
            .scale      = {spriteScale, spriteScale, 1.f},
    }
    );
    registry.emplace<IsUI>(alert.innerEntity);
    registry.emplace<RenderLayer<RenderLayer_UI>>(alert.innerEntity);

    clampAlert(alert);

    alerts.push(std::move(alert));
}

// return true if the alert is off screen
// false if it is on screen
bool AlertSystem::clampAlert(Alert& a)
{
    glm::mat4 view = renderer.getViewMat();
    glm::mat4 model(1.f);

    glm::vec2 target = a.target;
    if (a.targetEntity != entt::null)
        target = registry.get<Position>(a.targetEntity).pos;

    model      = glm::translate(model, glm::vec3(target, 0.f));
    auto projd = view * model * glm::vec4(0.f, 0.f, 0.f, 1.f);

    glm::vec2 pos{projd.x, projd.y};
    glm::vec2 clampd = glm::clamp(pos, glm::vec2(0.f, 0.f), glm::vec2(640.f, 360.f));

    if (clampd == pos)
    {
        return false;
    }
    // buffer space, for clarity
    clampd = glm::clamp(pos, glm::vec2(16.f, 16.f), glm::vec2(624.f, 344.f));

    auto clamper = [clampd](Position& pos)
    {
        pos.pos = clampd;
    };

    registry.patch<Position>(a.outlineEntity, clamper);
    registry.patch<Position>(a.innerEntity, clamper);

    // figure out rotation
    glm::vec2 center{640.f / 2.f, 360.f / 2.f};
    glm::vec2 vec{pos - clampd};
    float     angle = M_PI_2 + std::atan2(vec.y, vec.x);

    registry.patch<Motion>(a.outlineEntity, [angle](Motion& m) { m.rotation = angle; });

    return true;
}
