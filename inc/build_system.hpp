#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

#include "system.hpp"
#include "components.hpp"
#include "coordinate_system.hpp"
#include "tower_system.hpp"
#include "enhancer_system.hpp"

class BuildSystem : public System
{
private:
    TowerSystem&    towerSystem;
    EnhancerSystem& enhancerSystem;

    // preview entity for showing placement
    entt::entity previewEntity = entt::null;

    // preview entity library
    struct PreviewEntityBlueprints
    {
        entt::entity towerBlueprint    = entt::null;
        entt::entity enhancerBlueprint = entt::null;
    } blueprints;

    // range preview (circular ring mesh)
    entt::entity   rangePreviewEntity = entt::null;
    CollisionMesh* rangeMesh          = nullptr;

    // overlay entities for showing cost
    struct TowerPreviewOverlayEntities
    {
        entt::entity mineralsIconEntity          = entt::null;
        entt::entity mineralsTextEntity          = entt::null;
        entt::entity goopIconEntity              = entt::null;
        entt::entity goopTextEntity              = entt::null;
        entt::entity insufficientFundsTextEntity = entt::null;
    } towerOverlay;

    static constexpr glm::vec2 MINERALS_ICON_OFFSET  = {-32.0f, -50.0f};
    static constexpr glm::vec2 MINERALS_TEXT_OFFSET  = {-22.0f, -52.0f};
    static constexpr glm::vec2 GOOP_ICON_OFFSET      = {16.0f, -50.0f};
    static constexpr glm::vec2 GOOP_TEXT_OFFSET      = {28.0f, -52.0f};
    static constexpr glm::vec2 INSUFFICIENT_TEXT_OFF = {-70.0f, -75.0f};

    const int   TOTAL_ENHANCER_FOOTPRINT = 1;
    const int   TOTAL_TOWER_FOOTPRINT    = 5;     // Total space needed (5*5)
    const float PLACEMENT_DISTANCE       = 36.0f; // Distance from player center (2 cells-ish)

    // insufficient funds placement buzzer
    struct Buzzer
    {
        bool        buzzing;
        float       buzzerTimeRemaining = 0.0f;
        const float BUZZER_DURATION     = 0.5f;
    } buzzer;

    // Try to place a tower at the current preview location
    bool placeTower(bool active, entt::entity playerEntity);

    // Try to place an enhancer at the current preview location
    bool placeEnhancer(entt::entity playerEntity);

    // Check if a position is valid for tower placement
    bool isValidTowerPlacement(const glm::ivec2& gridPos);

    // Check if a position is valid for enhancer placement
    bool isValidEnhancerPlacement(const glm::ivec2& gridPos);

    // Update the preview position based on player's position and facing direction
    void updatePreview(const Position& playerPos, Direction facing, bool holdingEnhancer);

    // Handle dropping enhancer from player
    void handleDropEnhancer(entt::entity& playerEntity);

    // If player tries to place tower under invalis
    void triggerInsufficientFundsBuzzer();

    // Check if the buzzer is going off
    bool buzzing(float dt);

    // Show/hide the placement preview
    void showPreview();
    void hidePreview();

    // Floating overlay helpers
    void updateFloatingOverlay();
    void hideFloatingOverlay();

public:
    BuildSystem(entt::registry& r, GameGrid& g, TowerSystem& ts, EnhancerSystem& es);
    ~BuildSystem();

    void update(float dt) override;
};
