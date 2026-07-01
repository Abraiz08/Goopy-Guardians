/*
#include "tutorial_system.hpp"
#include "components.hpp"
#include "drop_system.hpp"
#include "entt/entity/fwd.hpp"
#include "items/enhancer_item.hpp"
#include "items/module_item.hpp"
#include "mineral_system.hpp"
#include "modules/sniper_module.hpp"
#include "modules/radial_module.hpp"
#include "spawn_system.hpp"
#include "tools/wrench_tool.hpp"

void TutorialSystem::dropMineralOnDeath(entt::registry& r, entt::entity e)
{
    Position const& p = r.get<Position>(e);
    MineralSystem::spawnMineral(r, p.x, p.y);
}

void TutorialSystem::update(float dt)
{
    entt::entity    entity       = registry.view<Tutorial>().front();
    Tutorial const& tutorial     = registry.get<Tutorial>(entity);
    entt::entity    playerEntity = registry.view<Player>().front();
    Motion&         playerMotion = registry.get<Motion>(playerEntity);
    Player&         player       = registry.get<Player>(playerEntity);

    switch (tutorial.state)
    {
        case TutorialState_Move:
        {
            if (playerMotion.velocity != glm::vec2(0, 0))
            {
                registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_BuildTower; });
                uiSystem.updateInfoBoxTutorial(tutorial.state);
            }
            break;
        }
        case TutorialState_BuildTower:
        {
            if (!registry.view<Tower>().empty())
            {
                // for the sake of the tutorial, start with the tower off
                entt::entity tower = registry.view<Tower>().front();
                towerSystem.switchTowerState(tower);
                registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_Interact; });
                uiSystem.updateInfoBoxTutorial(tutorial.state);

                // give the player 40 extra minerals after they create a tower
                // in case the placement was bad
                registry.patch<GameInfo>(
                    registry.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount += 40; }
                );
            }
            break;
        }
        case TutorialState_Interact:
        {
            Tower& tower = registry.get<Tower>(registry.view<Tower>().front());
            if (tower.isOn)
            {
                spawnSystem.spawnEnemy();
                registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_Enemy; });
                uiSystem.updateInfoBoxTutorial(tutorial.state);
                registry.on_destroy<Tag<Tag_Enemy>>().connect<&TutorialSystem::dropMineralOnDeath>(this);
            }
            break;
        }
        case TutorialState_Enemy:
        {
            if (!registry.view<Mineral>().empty())
            {
                registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_Mineral; });
                uiSystem.updateInfoBoxTutorial(tutorial.state);
            }
            break;
        }
        case TutorialState_Mineral:
        {
            registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
            if (player.backpackMineralCount > 0)
            {
                registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_Deposit; });
                uiSystem.updateInfoBoxTutorial(tutorial.state);
            }
            break;
        }
        case TutorialState_Deposit:
        {
            if (player.backpackMineralCount == 0)
            {
                registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_Repair; });
                uiSystem.updateInfoBoxTutorial(tutorial.state);
                // drop the wrench item and set the tower(s) HP to low
                for (entt::entity tower: registry.view<Tower>())
                    registry.patch<Health>(tower, [](Health& hp) { hp.current -= DEFAULT_WRENCH_HEALTH_REPAIR; });
                // TODO: update magic numbers
                WrenchToolItem::spawnWrenchToolItem(
                    registry, registry.get<Position>(registry.view<Tower>().front()).pos + glm::vec2(0.f, 40.f)
                );
            }
            break;
        }
        case TutorialState_Repair:
        {
            for (entt::entity tower: registry.view<Tower>())
            {
                Health const& hp = registry.get<Health>(tower);
                if (hp.current == hp.max)
                {
                    registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_DamageEnhancer; });
                    uiSystem.updateInfoBoxTutorial(tutorial.state);
                    entt::entity tower = registry.view<Tower>().front();
                    EnhancerItem::spawnEnhancerItem(
                        registry,
                        registry.get<Position>(tower).pos + glm::vec2(0.f, 40.f),
                        TowerStats::towerModifiers{.projectileDamageFlat = 1.f},
                        Rarity::Common
                    );
                    enemySpawned = false;
                    break;
                }
            }
            break;
        }
        case TutorialState_DamageEnhancer:
        {
            // check if enhancer placed
            if (!registry.view<PlacedEnhancer>().empty())
            {
                // if no enemy defeated, spawn enemy
                if (!enemySpawned)
                {
                    spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                    enemySpawned = true;
                }
                else if (registry.view<Tag<Tag_Enemy>>().empty())
                {
                    registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_SniperModule; });
                    uiSystem.updateInfoBoxTutorial(tutorial.state);
                    entt::entity tower = registry.view<Tower>().front();
                    ModuleItem::spawnModuleItem(
                        registry, &RadialModule::sRadialModule, registry.get<Position>(tower).pos + glm::vec2(0.f, 40.f)
                    );
                    enemySpawned = false;
                }
            }

            break;
        }
        case TutorialState_SniperModule:
        {
            bool hasModule = false;
            for (const auto& tower: registry.view<Tower>())
                hasModule = hasModule || (registry.get<Tower>(tower).currentModule == &RadialModule::sRadialModule);

            if (hasModule)
            {
                if (!enemySpawned)
                {
                    spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                    enemySpawned = true;
                }
                else if (registry.view<Tag<Tag_Enemy>>().empty())
                {
                    registry.patch<Tutorial>(entity, [](Tutorial& t) { t.state = TutorialState_Complete; });
                    uiSystem.updateInfoBoxTutorial(tutorial.state);
                    enemySpawned = false;
                }
            }

            break;
        }
        default:
            registry.patch<Tutorial>(entity, [dt](Tutorial& t) { t.timer += dt; });
            // tutorial ends after 3 seconds
            if (tutorial.timer > 3)
            {
                registry.clear<Tutorial>();
                dropSystem.startDropSystem();
            }
    }
}
*/
