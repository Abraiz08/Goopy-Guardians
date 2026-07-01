#include "tutorials/tutorial_4.hpp"
#include "entt/entity/fwd.hpp"
#include "spawn_system.hpp"
#include "tutorials/tutorial.hpp"
#include "components.hpp"
#include "items/module_item.hpp"
#include "modules/radial_module.hpp"
#include "modules/mortar_module.hpp"

void Tutorial4::tick(double dt)
{
    TutorialRuntime::tick(dt);

    if (!checkTutorialContinued())
        return;

    // bring hive and towers to full hp
    auto hive = mGame.registry.view<Hive>().front();
    mGame.registry.patch<Health>(hive, [](Health& h) { h.current = h.max; });
    for (auto tower: mGame.registry.view<Tower>())
    {
        mGame.registry.patch<Health>(tower, [](Health& h) { h.current = h.max; });
    }

    // // to prevent softlock, ensure we have at least one tower always present
    // auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    // auto htDim          = mGame.registry.get<Dimensions>(hive);
    // if (mGame.registry.view<Tower>().size() < 1)
    //     mGame.towerSystem.createTower(
    //         relativeCenter.x, /*+ htDim.size.x * 8 + 32*/
    //         relativeCenter.y - htDim.size.y * 8 - 32,
    //         true
    // );

    // auto towerView = mGame.registry.view<Tower>();

    // perform shared tutorial logic

    // perform state-specifc tutorial logic
    switch (mState)
    {
        case T4State_Start:
            // this is only hit once, and immediately enters the textbox thing and swaps state
            setTutorialTextBox("An enemy is coming, brace yourself", glm::vec2(400.f, 100.f));

            mState = T4State_AllowDrop;
            break;
        case T4State_AllowDrop:
            if (mEnemySpawned)
            {
                // check if enemy is dead
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    mState = T4State_PromptPickup;
                    for (auto enhancer: mGame.registry.view<ModuleHolder>()) addKeyPrompt(enhancer, "e_key");
                    mEnemySpawned = false;
                }
            }
            else
            {
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                mEnemySpawned = true;
            }
            break;
        case T4State_PromptPickup:

            setTutorialTextBox(
                "Look, the enemy dropped a Module!\nPick it up by pressing E next to it", glm::vec2(400.f, 100.f)
            );

            mState = T4State_ExpectPickup;
            break;
        case T4State_ExpectPickup:
            // wait for player to pick up module
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem != entt::null)
            {
                for (auto enhancer: mGame.registry.view<ModuleHolder>()) removeKeyPrompt(enhancer);
                setTutorialTextBox(
                    "Great, you're holding a module. \nThese items transform a tower \ncompletely."
                    "Insert it into a tower \nto activate its effect by pressing E."
                    "\nIts effect can be seen in the bottom \nright corner.",
                    glm::vec2(500.f, 100.f),
                    8.f
                );

                mState = T4State_ExpectInsert;

                // Highlight the neighborhood around tower for placement guidance
                for (auto tower: mGame.registry.view<Tower, HighlightBox>())
                {
                    addKeyPrompt(tower, "e_key");
                    if (!mGame.registry.any_of<Highlight>(tower))
                        mGame.registry.emplace<Highlight>(tower);
                }
            }
            break;
        case T4State_ExpectInsert:

            if (mGame.registry.view<ModuleHolder>().empty())
            {
                // Remove placement highlights
                for (auto tower: mGame.registry.view<Tower, HighlightBox>())
                {
                    if (mGame.registry.any_of<Highlight>(tower))
                        mGame.registry.remove<Highlight>(tower);
                }
                for (auto tower: mGame.registry.view<Tower>()) removeKeyPrompt(tower);

                setTutorialTextBox("Another enemy approaches", glm::vec2(400.f, 100.f));
                mState = T4State_TestModule;
            }
            break;
        case T4State_TestModule:

            if (mEnemySpawned)
            {
                // check if enemy is dead
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    mState = T4State_PromptPickup2;
                    for (auto enhancer: mGame.registry.view<ModuleHolder>()) addKeyPrompt(enhancer, "e_key");
                }
            }
            else
            {
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::TOWER);
                mEnemySpawned = true;
            }
            break;

        case T4State_PromptPickup2:
            setTutorialTextBox("A Mortar Module dropped!\nPick it up with E.", glm::vec2(430.f, 100.f));
            mState = T4State_ExpectPickup2;
            break;

        case T4State_ExpectPickup2:
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem != entt::null)
            {
                for (auto item: mGame.registry.view<ModuleHolder>()) removeKeyPrompt(item);
                setTutorialTextBox(
                    "Insert the Mortar Module into the \ntower with E to replace the \ncurrent one.",
                    glm::vec2(500.f, 100.f),
                    8.f
                );

                mState = T4State_ExpectInsert2;

                // Highlight towers for replacement
                for (auto tower: mGame.registry.view<Tower, HighlightBox>())
                {
                    addKeyPrompt(tower, "e_key");
                    if (!mGame.registry.any_of<Highlight>(tower))
                        mGame.registry.emplace<Highlight>(tower);
                }
            }
            break;

        case T4State_ExpectInsert2:
        {
            bool mortarInserted = false;
            for (auto towerEnt: mGame.registry.view<Tower>())
            {
                const Tower& t = mGame.registry.get<Tower>(towerEnt);
                if (t.currentModule == &MortarModule::sMortarModule)
                {
                    mortarInserted = true;
                    break;
                }
            }

            if (mortarInserted)
            {
                for (auto tower: mGame.registry.view<Tower, HighlightBox>())
                {
                    if (mGame.registry.any_of<Highlight>(tower))
                        mGame.registry.remove<Highlight>(tower);
                }
                for (auto tower: mGame.registry.view<Tower>()) removeKeyPrompt(tower);

                setTutorialTextBox("Drop the module with Q", glm::vec2(480.f, 100.f));
                mState = T4State_ExpectDrop;
                for (auto item: mGame.registry.view<ModuleHolder, HighlightBox>()) { addKeyPrompt(item, "q_key"); }
            }
            break;
        }
        case T4State_ExpectDrop:
        {
            auto          playerEnt = mGame.registry.view<Player>().front();
            const Player& pl        = mGame.registry.get<Player>(playerEnt);
            if (pl.heldItem == entt::null)
            {
                for (auto item: mGame.registry.view<ModuleHolder>()) removeKeyPrompt(item);

                setTutorialTextBox("Test the Mortar Module against \nanother enemy!", glm::vec2(430.f, 100.f));
                mState        = T4State_TestModule2;
                mEnemySpawned = false;
            }
        }
        break;

        case T4State_TestModule2:
            if (mEnemySpawned)
            {
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    mState = T4State_PromptDestroy;
                    for (auto tower: mGame.registry.view<Tower, HighlightBox>()) addKeyPrompt(tower, "q_key");
                }
            }
            else
            {
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::TOWER);
                mEnemySpawned = true;
            }
            break;

        case T4State_PromptDestroy:

            setTutorialTextBox(
                "Retrieve the module by destroying the \ntower. \nDo this by looking at the tower \nand holding Q",
                glm::vec2(500.f, 100.f)
            );

            mState = T4State_WaitComplete;
            break;

        case T4State_WaitComplete:

            // wait for tower to be destroyed
            if (mGame.registry.view<Tower>().empty())
            // // wait for tower to be destroyed or have no module
            // if (towerView.empty() || mGame.registry.get<Tower>(towerView.front()).currentModule == nullptr)
            {
                setTutorialTextBox(
                    "Perfect!\nNow you're ready to move on\nto the next tutorial!", glm::vec2(400.f, 100.f)
                );
                mState = T4State_Finished;
            }
            break;
        case T4State_Finished:
            isDone = true;
            break;
        default:
            break;
    }
}

void Tutorial4::init()
{
    TutorialRuntime::init();

    // set minerals to 10
    mGame.registry.patch<GameInfo>(mGame.registry.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount = 10; });

    // spawn tower
    auto hive           = mGame.registry.view<Hive>().front();
    auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    auto htDim          = mGame.registry.get<Dimensions>(hive);
    mGame.towerSystem.createTower(
        relativeCenter.x /*+ htDim.size.x * 8 + 32*/, relativeCenter.y + htDim.size.y * /*8*/ 8 + 32, true
    );
}

void Tutorial4::dropModuleOnDeath(entt::registry& r, entt::entity e)
{
    // State-dependent module drop
    const Position& pos = r.get<Position>(e);

    switch (mState)
    {
            // First cycle: Radial module drops
        case T4State_AllowDrop:
            ModuleItem::spawnModuleItem(r, &RadialModule::sRadialModule, pos.pos);
            break;

            // Second cycle: Mortar module drops
        case T4State_TestModule:
            ModuleItem::spawnModuleItem(r, &MortarModule::sMortarModule, pos.pos);
            break;

        default:
            break;
    }
}
