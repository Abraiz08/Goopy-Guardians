#include "tutorials/tutorial_2.hpp"
#include "entt/entity/fwd.hpp"
#include "spawn_system.hpp"
#include "tutorials/tutorial.hpp"
#include "components.hpp"

void Tutorial2::tick(double dt)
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

    // to prevent softlock, ensure we have at least one tower always present
    auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    auto htDim          = mGame.registry.get<Dimensions>(hive);
    if (mGame.registry.view<Tower>().size() < 1)
        mGame.towerSystem.createTower(
            relativeCenter.x /*+ htDim.size.x * 8 + 32*/,
            relativeCenter.y - htDim.size.y * /*8*/ 8 - 32,
            mState > T2State_PromptToggle
        );

    // perform shared tutorial logic

    // perform state-specifc tutorial logic
    auto player = mGame.registry.view<Player>().front();
    switch (mState)
    {
        case T2State_Start:
            // this is only hit once, and immediately enters the textbox thing and swaps state
            setTutorialTextBox(
                "Watch out! An Enemy's coming!\nTurn on a tower by walking up to it,\nlooking at it, and "
                "pressing "
                "E.\nNotice how the tower looks different \n-- it's now on!",
                glm::vec2(500.f, 100.f)
            );
            for (auto tower: mGame.registry.view<Tower>()) addKeyPrompt(tower, "e_key");
            mState = T2State_PromptToggle;
            break;
        case T2State_PromptToggle:
            for (auto tower: mGame.registry.view<Tower>())
            {
                if (mGame.registry.get<Tower>(tower).isOn)
                    for (auto tower: mGame.registry.view<Tower>()) removeKeyPrompt(tower);
            }
            if (mEnemySpawned)
            {
                // check if enemy is dead
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    setTutorialTextBox(
                        "Look, the enemy dropped a mineral bundle!\nPick it up by walking over it!",
                        glm::vec2(500.f, 100.f)
                    );
                    mState = T2State_PromptCollect;
                }
            }
            else
            {
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                mEnemySpawned = true;
            }
            break;
        case T2State_PromptCollect:
            if (mGame.registry.get<Player>(player).backpackMineralCount > 0)
            {
                setTutorialTextBox(
                    "Now you've collected 1 bundle of\n10 minerals in your backpack! Your \nbackpack has a fixed "
                    "\ncapacity that is "
                    "seen "
                    "when picking \nup minerals. Make sure you deposit the \nminerals at the hive by approaching it",
                    glm::vec2(500.f, 100.f),
                    8.f
                );
                mState = T2State_Deposited;
            }
            break;
        case T2State_Deposited:
            // wait for hive mineral count to reach 20
            if (mGame.registry.get<GameInfo>(mGame.registry.view<GameInfo>().front()).mineralCount == 20)
            {
                // present textbox to prompt build mode
                setTutorialTextBox(
                    "Awesome! Now you have enough minerals \nto build a new tower! Click Q \nwhen not holding anything "
                    "to "
                    "open \nthe tower build menu. Place the tower \ndown with E. You can exit build \nmode with Q",
                    glm::vec2(500.f, 100.f)
                );
                mState = T2State_WaitBuild;
                addKeyPrompt(player, "q_key");
                towersPresent = mGame.registry.view<Tower>().size();
            }
            break;
        case T2State_WaitBuild:
            if (mGame.registry.get<Player>(player).inBuildMode)
            {
                removeKeyPrompt(player);
                addKeyPrompt(player, "e_key");
                mState = T2State_WaitBuild;
            }
            else if (!mGame.registry.get<Player>(player).inBuildMode)
            {
                removeKeyPrompt(player);
                addKeyPrompt(player, "q_key");
            }
            // wait for new tower to be built
            if (mGame.registry.view<Tower>().size() == towersPresent + 1)
            {
                removeKeyPrompt(player);
                setTutorialTextBox(
                    "Perfect!\nNow you're ready to move on\nto the next tutorial!", glm::vec2(500.f, 100.f)
                );
                mState = T2State_Finished;
            }
            break;
        case T2State_Finished:
            isDone = true;
            break;
        default:
            break;
    }
}

void Tutorial2::init()
{
    TutorialRuntime::init();

    // set minerals to 10
    mGame.registry.patch<GameInfo>(mGame.registry.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount = 10; });

    // spawn towers
    auto hive           = mGame.registry.view<Hive>().front();
    auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    auto htDim          = mGame.registry.get<Dimensions>(hive);
    // auto mineral = mGame.mineralSystem.spawnMineral(mGame.registry, relativeCenter.x + htDim.size.x * 8 + 4,
    // relativeCenter.y + htDim.size.y * 8 + 4);
    mGame.towerSystem.createTower(
        relativeCenter.x /*+ htDim.size.x * 8 + 32*/, relativeCenter.y + htDim.size.y * /*8*/ 8 + 32, false
    );
    mGame.towerSystem.createTower(
        relativeCenter.x /*+ htDim.size.x * 8 + 32*/, relativeCenter.y - htDim.size.y * /*8*/ 8 - 32, false
    );

    mGame.registry.emplace<HighlightBox>(
        mGame.registry.view<Player>().front(),
        std::move(
            HighlightBox{
                .size    = 1.f,
                .visible = false,
            }
        )
    );

    mGame.registry.patch<Position>(
        mGame.registry.view<Player>().front(),
        [relativeCenter, htDim](Position& pos) { pos.pos.x = relativeCenter.x - htDim.size.x * 8 - 32; }
    );
}

void Tutorial2::dropMineralOnDeath(entt::registry& r, entt::entity e)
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
