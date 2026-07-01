#pragma once

#include <entt/entt.hpp>
#include "components.hpp"

class CameraSystem
{
public:
    CameraSystem(entt::registry& registry);

    void update(double dt);

    glm::vec2 getCameraPosition() const;

    float getCameraZoom() const;

    // (1.0 = normal, 0.5 = zoomed in 2x, 2.0 = zoomed out 2x)
    void setCameraZoom(float zoom);

    // Set the camera target (usually the player entity)
    void setTarget(entt::entity target);

private:
    entt::registry& registry;
    entt::entity    cameraEntity;
    entt::entity    targetEntity;
};
