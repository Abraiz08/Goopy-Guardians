#include "camera_system.hpp"
#include <glm/glm.hpp>

// TODO-LENA: MOVE THESE INTO A COMPONENT LATER
const float TILT_SCALING    = (16.0f / 14.0f);
const float INTERNAL_WIDTH  = 640.0;
const float INTERNAL_HEIGHT = 360.0f;
const float MAP_WIDTH       = 16.0 * 64;
const float MAP_HEIGHT      = 16.0 * 64;

CameraSystem::CameraSystem(entt::registry& registry)
    : registry(registry)
    , cameraEntity(entt::null)
    , targetEntity(entt::null)
{
    cameraEntity = registry.create();
    registry.emplace<Camera>(cameraEntity);
    registry.emplace<DebugInfo>(cameraEntity, "Camera");
}

void CameraSystem::update(double dt)
{
    auto& camera = registry.get<Camera>(cameraEntity);

    // if we have a target entity, update the target position
    if (targetEntity != entt::null && registry.valid(targetEntity))
    {
        // check if target has a Position component
        if (registry.all_of<Position>(targetEntity))
        {
            const auto& targetPos = registry.get<Position>(targetEntity);
            camera.targetPosition = targetPos.pos;
        }
    }

    // smoothly interpolate camera position towards target using lerp
    // formula: position = position + (target - position) * lerpSpeed * dt
    float lerpFactor = glm::clamp(camera.lerpSpeed * static_cast<float>(dt), 0.0f, 1.0f);
    camera.position  = glm::mix(camera.position, camera.targetPosition, lerpFactor);

    // TODO: magic numbers, figure out proper nums later
    // float halfViewWidth  = INTERNAL_WIDTH * 0.5f;
    // float halfViewHeight = INTERNAL_HEIGHT * 0.5f;

    float halfViewWidth  = INTERNAL_WIDTH * camera.zoom * 0.5f;
    float halfViewHeight = INTERNAL_HEIGHT * camera.zoom * 0.5f;

    // Clamp camera position so the view never goes outside the map
    camera.position.x = glm::clamp(camera.position.x, halfViewWidth, MAP_WIDTH - halfViewWidth);
    camera.position.y = glm::clamp(camera.position.y, halfViewHeight, MAP_HEIGHT - halfViewHeight);
}

glm::vec2 CameraSystem::getCameraPosition() const
{
    if (cameraEntity != entt::null && registry.valid(cameraEntity))
    {
        const auto& camera = registry.get<Camera>(cameraEntity);
        return camera.position;
    }
    return glm::vec2(0.0f, 0.0f);
}

float CameraSystem::getCameraZoom() const
{
    if (cameraEntity != entt::null && registry.valid(cameraEntity))
    {
        const auto& camera = registry.get<Camera>(cameraEntity);
        return camera.zoom;
    }
    return 1.0f;
}

void CameraSystem::setCameraZoom(float zoom)
{
    if (cameraEntity != entt::null && registry.valid(cameraEntity))
    {
        auto& camera = registry.get<Camera>(cameraEntity);
        camera.zoom  = glm::clamp(zoom, 0.1f, MAP_WIDTH / INTERNAL_WIDTH); // clamp to reasonable range
    }
}

void CameraSystem::setTarget(entt::entity target)
{
    targetEntity = target;

    // initialize camera position to target position
    if (target != entt::null && registry.valid(target))
    {
        if (registry.all_of<Position>(target))
        {
            const auto& targetPos = registry.get<Position>(target);
            auto&       camera    = registry.get<Camera>(cameraEntity);
            camera.position       = targetPos.pos;
            camera.targetPosition = targetPos.pos;
        }
    }
}
