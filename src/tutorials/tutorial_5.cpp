#include "tutorials/tutorial_5.hpp"
#include "entt/entity/fwd.hpp"
#include "spawn_system.hpp"
#include "tutorials/tutorial.hpp"
#include "components.hpp"

/**
Goop Management
- Hive and several towers in the overgooped state
- Prompt player to deactivate some towers/ destroy a tower
- Spawn enemies that get killed and drop minerals
- Prompt player to deposit minerals to upgrade hive to support existing towers
 */

void Tutorial5::tick(double dt)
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

    // perform shared tutorial logic

    // perform state-specifc tutorial logic
    switch (mState)
    {
        case T5State_Start:
            // Setup (only once)
            if (!mStartStateSetup)
            {
                setTutorialTextBox(
                    "Watch out! You're overgooped!\nDeactivate a tower by walking up to \nit, looking at it, and "
                    "pressing E.",
                    glm::vec2(500.f, 100.f)
                );
                if (mGame.registry.view<Tower>().size() > 0)
                    for (auto tower: mGame.registry.view<Tower>()) addKeyPrompt(tower, "e_key");
                mStartStateSetup = true;
            }

            // Check if at least one tower has been deactivated (every frame until transition)
            if (!hasDeactivatedTower)
            {
                if (mGame.registry.view<Tower>().size() > 0)
                {
                    for (auto tower: mGame.registry.view<Tower>())
                    {
                        if (!mGame.registry.get<Tower>(tower).isOn)
                        {
                            hasDeactivatedTower = true;
                            mState              = T5State_PromptOvergoopedDestroyTower;
                            break;
                        }
                    }
                }
            }
            break;
        case T5State_PromptOvergoopedDestroyTower:
            // Setup (only once)
            if (!mDestroyTowerStateSetup)
            {
                setTutorialTextBox(
                    "Observe how the Goop is decreasing.\n(Goop is displayed bottom-left.) \nYou're still overgooped: "
                    "destroy a \ntower. In order to destroy a tower, \nwalk up to one and hold Q.",
                    glm::vec2(500.f, 100.f)
                );

                if (mGame.registry.view<Tower>().size() > 0)
                {
                    // Clean up e_key prompts
                    for (auto tower: mGame.registry.view<Tower>()) removeKeyPrompt(tower);

                    // Add q_key prompts for destroying towers
                    for (auto tower: mGame.registry.view<Tower>()) addKeyPrompt(tower, "q_key");
                }

                mDestroyTowerStateSetup = true;
            }

            // Check if tower was destroyed and transition to next state
            if (mGame.registry.view<Tower>().size() <= 5) // 6 originally, need to destroy at least 1
            {
                // Clean up prompts before transitioning
                for (auto tower: mGame.registry.view<Tower>()) removeKeyPrompt(tower);

                mState = T5State_PromptCollect;
            }
            break;
        case T5State_PromptCollect:
            if (!mPromptCollectStateSetup)
            {
                setTutorialTextBox(
                    "Great. Now see that you're either \nunder or at the goop limit. Kill\nthese enemies to get "
                    "minerals. \nDeposit to hive. Don't build or\ndestroy new towers right now.\nReach 100 minerals by "
                    "collecting\nand depositing.",
                    glm::vec2(500.f, 100.f)
                );
                mPromptCollectStateSetup = true;
            }
            // Setup (only once) - spawn enemy and show initial textbox
            if (!mEnemySpawned)
            {
                for (int i = 0; i < 5; i++)
                    mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                mEnemySpawned = true;
            }

            // Check if player has deposited minerals (to bring 'em up to 100)
            if (mGame.registry.get<GameInfo>(mGame.registry.view<GameInfo>().front()).mineralCount == 100)
            {
                mState = T5State_Deposited;
            }
            break;
        case T5State_Deposited:
            // wait for hive mineral count to reach 100
            if (mGame.registry.get<GameInfo>(mGame.registry.view<GameInfo>().front()).mineralCount == 100)
            {
                // Setup (only once)
                if (!mDepositedStateSetup)
                {
                    // removeKeyPrompt(mGame.registry.view<Hive>().front());
                    setTutorialTextBox(
                        "Awesome! Now you have enough minerals\nthat the hive has been upgraded. \nNote that if you go "
                        "below the limit\n(100) your level will decrease.\nKill some more enemies and reach 120 "
                        "\nminerals by collecting and depositing.",
                        glm::vec2(500.f, 100.f)
                    );
                    mDepositedStateSetup = true;
                    for (int i = 0; i < 2; i++)
                        mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                }
                towersPresent = mGame.registry.view<Tower>().size();
                mState        = T5State_WaitBuild;
            }
            break;
        case T5State_WaitBuild:
            // Setup (only once)
            // wait to reach 120
            if (mGame.registry.get<GameInfo>(mGame.registry.view<GameInfo>().front()).mineralCount == 120)
            {
                if (!mWaitBuildStateSetup)
                {
                    setTutorialTextBox(
                        "Build a tower using those 20\nminerals. Note that as you're goop \ncapacity increased you can "
                        "have more\ntowers. If you go under 100 minerals \nyou'll be overgooped, again.",
                        glm::vec2(500.f, 100.f)
                    );
                    mWaitBuildStateSetup = true;
                }
            }
            // wait for new tower to be built
            if (towersPresent < mGame.registry.view<Tower>().size() || lastSpawns)
            {
                if (!lastSet)
                {
                    setTutorialTextBox(
                        "Note how you can support 6\ntowers without being overgooped.\nPlay around a bit.",
                        glm::vec2(500.f, 100.f)
                    );
                    lastSet = true;
                }
                if (!lastSpawns)
                {
                    for (int i = 0; i < 6; i++)
                        mGame.spawnSystem.spawnEnemy(EnemyType::TANK, SpawnType::NORMAL, TargetFlag::HIVE);
                    lastSpawns = true;
                }
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    setTutorialTextBox(
                        "Perfect!\nNow you're ready to move on\nto the next tutorial!", glm::vec2(500.f, 100.f)
                    );
                    mState = T5State_Finished;
                }
            }
            break;
        case T5State_Finished:
            if (!mFinishedStateSetup)
            {
                mFinishedStateSetup = true;
            }
            isDone = true;
            break;
        default:
            break;
    }
}

void Tutorial5::init()
{
    TutorialRuntime::init();

    // set minerals to 50
    mGame.registry.patch<GameInfo>(mGame.registry.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount = 50; });

    // spawn towers hardcoded
    auto hive           = mGame.registry.view<Hive>().front();
    auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    auto htDim          = mGame.registry.get<Dimensions>(hive);
    // auto mineral = mGame.mineralSystem.spawnMineral(mGame.registry, relativeCenter.x + htDim.size.x * 8 + 4,
    // relativeCenter.y + htDim.size.y * 8 + 4);
    mGame.towerSystem.createTower(
        relativeCenter.x + htDim.size.x * 8 + 32, relativeCenter.y + htDim.size.y * 8 + 32, true
    );
    mGame.towerSystem.createTower(
        relativeCenter.x + htDim.size.x * 8 + 32, relativeCenter.y - htDim.size.y * 8 - 32, true
    );
    mGame.towerSystem.createTower(relativeCenter.x + htDim.size.x * 8 + 32, relativeCenter.y + htDim.size.y, true);

    mGame.towerSystem.createTower(
        relativeCenter.x - htDim.size.x * 8 - 48, relativeCenter.y + htDim.size.y * 8 + 32, true
    );
    mGame.towerSystem.createTower(
        relativeCenter.x - htDim.size.x * 8 - 48, relativeCenter.y - htDim.size.y * 8 - 32, true
    );
    mGame.towerSystem.createTower(relativeCenter.x - htDim.size.x * 8 - 48, relativeCenter.y + htDim.size.y, true);

    // mGame.towerSystem.createTower(970.f, 460.f, true);
    // mGame.towerSystem.createTower(910.f, 460.f, true);
    // mGame.towerSystem.createTower(1030.f, 460.f, true);
    // mGame.towerSystem.createTower(970.f, 610.f, true);
    // mGame.towerSystem.createTower(910.f, 610.f, true);
    // mGame.towerSystem.createTower(1030.f, 610.f, true);
}

void Tutorial5::dropMineralOnDeath(entt::registry& r, entt::entity e)
{
    Position const& pos     = r.get<Position>(e);
    auto            mineral = mGame.mineralSystem.spawnMineral(r, pos.x, pos.y);
    mGame.registry.emplace<HighlightBox>(
        mineral,
        std::move(
            HighlightBox{
                .size    = 1.f,
                .visible = true,
            }
        )
    );
    mGame.registry.emplace<Highlight>(mineral);
}
