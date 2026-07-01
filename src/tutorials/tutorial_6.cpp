#include "tutorials/tutorial_6.hpp"
#include <entt/entt.hpp>
#include "entt/entity/entity.hpp"
#include "entt/entity/fwd.hpp"
#include "spawn_system.hpp"
#include "tools/freeze_tool.hpp"
#include "tools/wrench_tool.hpp"
#include "tutorials/tutorial.hpp"
#include "components.hpp"

void Tutorial6::tick(double dt)
{
    TutorialRuntime::tick(dt);

    if (!checkTutorialContinued())
        return;

    // ensure at least one tower exists
    if (mGame.registry.view<Tower>().empty())
    {
        auto hive           = mGame.registry.view<Hive>().front();
        auto relativeCenter = mGame.registry.get<Position>(hive).pos;
        auto htDim          = mGame.registry.get<Dimensions>(hive);
        mGame.towerSystem.createTower(
            relativeCenter.x /*+ htDim.size.x * 8 + 32*/, relativeCenter.y - htDim.size.y * /*8*/ 8 - 32, true
        );
        if (mState < T6State_WrenchUsed)
        {
            mGame.registry.patch<Health>(
                mGame.registry.view<Tower>().front(), [](Health& t) { t.current = t.max / 2; }
            );
        }
    }

    // bring hive and towers to full hp
    auto hive = mGame.registry.view<Hive>().front();
    mGame.registry.patch<Health>(hive, [](Health& h) { h.current = h.max; });
    if (mState > T6State_WrenchUsed)
        for (auto tower: mGame.registry.view<Tower>())
        {
            mGame.registry.patch<Health>(tower, [](Health& h) { h.current = h.max; });
        }

    // perform shared tutorial logic

    // perform state-specifc tutorial logic
    auto towerHP = mGame.registry.get<Health>(mGame.registry.view<Tower>().front());
    switch (mState)
    {
        case T6State_Start:
            setTutorialTextBox("Look, your tower's damaged!\nPick up the wrench tool with E", glm::vec2(500.f, 100.f));
            addKeyPrompt(wrench, "e_key");
            mState = T6State_WrenchHeld;
            break;
        case T6State_WrenchHeld:
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem == wrench)
            {
                setTutorialTextBox(
                    "Awesome!\nNow heal the tower by walking up to it\nand clicking E\nThis will set the Wrench on "
                    "cooldown\nIt can be used again after\nthe cooldown is over",
                    glm::vec2(500.f, 100.f)
                );
                mState = T6State_WrenchUsed;
            }
            break;
        case T6State_WrenchUsed:
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem == wrench && !mHoldingWrench)
            {
                removeKeyPrompt(wrench);
                addKeyPrompt(mGame.registry.view<Tower>().front(), "e_key");
                mHoldingWrench = true;
            }
            else if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem
                     != wrench
                     && mHoldingWrench)
            {
                removeKeyPrompt(mGame.registry.view<Tower>().front());
                addKeyPrompt(wrench, "e_key");
                mHoldingWrench = false;
            }
            if (towerHP.current > (towerHP.max / 2))
            {
                removeKeyPrompt(mGame.registry.view<Tower>().front());
                mGame.registry.patch<Health>(
                    mGame.registry.view<Tower>().front(), [](Health& h) { h.current = h.max; }
                );
                setTutorialTextBox(
                    "Great!\nYour tower's looking all better\nalready\nHere comes an enemy, good luck!",
                    glm::vec2(500.f, 100.f)
                );
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                mState = T6State_WaitEnemyDrop;
            }
            break;
        case T6State_WaitEnemyDrop:

            if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
            {
                mGame.registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
                setTutorialTextBox(
                    "Enemies have a chance to drop items.\nThis enemy dropped a freeze gun!\n", glm::vec2(500.f, 100.f)
                );
                addKeyPrompt(wrench, "q_key");
                mState = T6State_WaitEnemyDrop2;
            }

            break;
        case T6State_WaitEnemyDrop2:
            setTutorialTextBox(
                "All Items can be picked up\nwith E and dropped with Q\nDrop the Wrench and\nPick up the Freeze Gun",
                glm::vec2(500.f, 100.f)
            );
            mState = T6State_WaitFreezeGunHeld;
            break;
        case T6State_WaitFreezeGunHeld:
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem
                == entt::null
                && !mAlreadyDropped)
            {
                removeKeyPrompt(wrench);
                addKeyPrompt(freezeGun, "e_key");
                mAlreadyDropped = true;
            }
            else if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem
                     == wrench
                     && mAlreadyDropped)
            {
                addKeyPrompt(wrench, "q_key");
                removeKeyPrompt(freezeGun);
                mAlreadyDropped = false;
            }
            else if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem == freezeGun)
            {
                setTutorialTextBox(
                    "Awesome!\nAll Items are used by pressing E\nHowever, some items\nHave conditions under "
                    "which\nthey can be used",
                    glm::vec2(500.f, 100.f)
                );
                mState = T6State_WaitFreezeGunHeld2;
            }

            break;

        case T6State_WaitFreezeGunHeld2:
            setTutorialTextBox(
                "The Wrench can only be used\nwhen facing a tower.\nThe freeze gun can be used\nat any time.",
                glm::vec2(500.f, 100.f)
            );
            mState = T6State_WaitFreezeGunHeld3;
            break;
        case T6State_WaitFreezeGunHeld3:
            setTutorialTextBox("Here comes another enemy,\ntry freezing it!", glm::vec2(500.f, 100.f));
            mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
            mState = T6State_WaitEnemyFrozen;
            break;
        case T6State_WaitEnemyFrozen:
            mGame.registry.patch<Health>(
                mGame.registry.view<Tag<Tag_Enemy>>().front(), [](Health& h) { h.current = h.max; }
            );
            if (!mGame.registry.view<Frozen>().empty())
            {
                setTutorialTextBox(
                    "Nice work!\nThe enemy was frozen! Press\nR or T to teleport wrench\nor gun close to hive "
                    "when\nnot held.",
                    glm::vec2(500.f, 100.f)
                );
                mState = T6State_WaitFrozenEnemyDead;
            }
            break;
        case T6State_WaitFrozenEnemyDead:
            if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
            {
                setTutorialTextBox(
                    "Excellent!\nYou've completed this tutorial\nPress Space to exit to tutorial menu",
                    glm::vec2(500.f, 100.f)
                );
                mState = T6State_Finished;
            }
            break;
        case T6State_Finished:
            isDone = true;
            break;
        default:
            break;
    }
}

void Tutorial6::init()
{
    TutorialRuntime::init();

    // spawn tower
    auto hive           = mGame.registry.view<Hive>().front();
    auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    auto htDim          = mGame.registry.get<Dimensions>(hive);
    mGame.towerSystem.createTower(
        relativeCenter.x /*+ htDim.size.x * 8 + 32*/, relativeCenter.y - htDim.size.y * /*8*/ 8 - 32, true
    );
    mGame.registry.patch<Health>(mGame.registry.view<Tower>().front(), [](Health& t) { t.current = t.max / 2; });

    // fix minerals
    mGame.registry.patch<GameInfo>(mGame.registry.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount = 0; });

    // spawn wrench
    wrench = WrenchToolItem::spawnWrenchToolItem(
        mGame.registry, mGame.registry.get<Position>(mGame.registry.view<Hive>().front()).pos + glm::vec2(0.f, 60.f)
    );

    mGame.registry.patch<Position>(
        mGame.registry.view<Player>().front(),
        [relativeCenter, htDim](Position& pos) { pos.pos.x = relativeCenter.x + htDim.size.x * 8 + 32; }
    );
}

void Tutorial6::dropFreezeGunOnDeath(entt::registry& r, entt::entity e)
{
    Position const& pos = r.get<Position>(e);
    freezeGun           = FreezeToolItem::spawnFreezeToolItem(r, pos.pos);
}
