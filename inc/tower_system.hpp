#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

#include "entt/entity/fwd.hpp"
#include "system.hpp"
#include "components.hpp"
#include "game_grid.hpp"
#include "goop_system.hpp"
#include "collision_mesh.hpp"

class TowerSystem : public System
{
private:
    GoopSystem& goopSystem;
    bool        isOverGooped          = false;
    float       towerDestructionTimer = 0.0f;

    void addTowerToCollisionMap(entt::entity& tower);
    void removeTowerFromCollisionMap(entt::entity& tower);
    bool handleTowerDestruction(float dt);

    // Tower destruction stuff
    void refundGoopForTower(entt::entity tower);
    void dropTowerModule(entt::entity& tower);

    // handle overGooped state
    void deactivateTowersOverGooped();
    void reactivateTowersOverGooped();

    void towerDestructionCleanup(entt::registry& registry, entt::entity tower);
    void towerStatsDestructionCleanup(entt::registry& registry, entt::entity tower);
    void onTowerStatsUpdate(entt::registry& r, entt::entity tower);
    void updateEldritchEffects(float dt);

    entt::entity          rangePreviewEntity = entt::null;
    static CollisionMesh* sRangeMesh;

    void initRangePreview();

    const glm::vec2 PROGRESS_BAR_OFFSET     = glm::vec2(0.0f, -30.0f);
    const float     MAX_PROGRESS_BAR_LENGTH = 24.0;
    ProgressBar*    pbToHide                = nullptr;

public:
    TowerSystem(entt::registry& r, GameGrid& gg, GoopSystem& gs)
        : System(r, gg)
        , goopSystem(gs)
    {
        initRangePreview();
        r.on_destroy<Tower>().connect<&TowerSystem::towerDestructionCleanup>(this);
        r.on_destroy<TowerStats>().connect<&TowerSystem::towerStatsDestructionCleanup>(this);
        r.on_update<TowerStats>().connect<&TowerSystem::onTowerStatsUpdate>(this);
    }

    ~TowerSystem()
    {
        registry.on_destroy<Tower>().disconnect(this);
        registry.on_destroy<TowerStats>().disconnect();
        registry.on_update<TowerStats>().disconnect(this);
    }

    const int   BASE_TOWER_PRICE       = 20;
    const float TOWER_DESTRUCTION_TIME = 1.0f; // seconds

    void         update(float dt) override;
    entt::entity createTower(float xpos, float ypos, bool active);
    void         switchTowerState(entt::entity& tower);

    void showRangePreviewAt(glm::vec2 center, float range);
    void hideRangePreview();
    void updateHighlightedTowerRangePreview();
};
