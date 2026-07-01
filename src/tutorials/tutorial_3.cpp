#include "tutorials/tutorial_3.hpp"
#include "entt/entity/fwd.hpp"
#include "spawn_system.hpp"
#include "tutorials/tutorial.hpp"
#include "components.hpp"
#include "items/enhancer_item.hpp"

void Tutorial3::tick(double dt)
{
    TutorialRuntime::tick(dt);

    if (!checkTutorialContinued())
        return;

    // to prevent softlock, ensure we have at least one tower always present
    auto hive           = mGame.registry.view<Hive>().front();
    auto relativeCenter = mGame.registry.get<Position>(hive).pos;
    auto htDim          = mGame.registry.get<Dimensions>(hive);
    if (mGame.registry.view<Tower>().size() < 1)
        mGame.towerSystem.createTower(
            relativeCenter.x, /*+ htDim.size.x * 8 + 32*/
            relativeCenter.y - htDim.size.y * 8 - 32,
            true
        );

    // bring hive and towers to full hp
    mGame.registry.patch<Health>(hive, [](Health& h) { h.current = h.max; });
    for (auto tower: mGame.registry.view<Tower>())
    {
        mGame.registry.patch<Health>(tower, [](Health& h) { h.current = h.max; });
    }

    // perform shared tutorial logic

    // perform state-specifc tutorial logic
    switch (mState)
    {
        case T3State_Start:
            // this is only hit once, and immediately enters the textbox thing and swaps state
            setTutorialTextBox("An enemy is coming, brace yourself", glm::vec2(500.f, 100.f));

            mState = T3State_AllowDrop;
            break;
        case T3State_AllowDrop:
            if (mEnemySpawned)
            {
                // check if enemy is dead
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    mState = T3State_PromptPickup;
                    for (auto enhancer: mGame.registry.view<EnhancerHolder>()) addKeyPrompt(enhancer, "e_key");
                    mEnemySpawned = false;
                }
            }
            else
            {
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                mEnemySpawned = true;
            }
            break;
        case T3State_PromptPickup:

            setTutorialTextBox(
                "Look, the enemy dropped a Enhancer!\nPick it up by pressing E next to it", glm::vec2(500.f, 100.f)
            );

            mState = T3State_ExpectPickup;
            break;
        case T3State_ExpectPickup:
            // wait for player to pick up enhancer
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).heldItem != entt::null)
            {
                for (auto enhancer: mGame.registry.view<EnhancerHolder>()) removeKeyPrompt(enhancer);
                setTutorialTextBox(
                    "Great, you're holding an enhancer. \nThese items provide towers with \nbuffs."
                    "\nPlace it near a tower to activate \nits effect by pressing E."
                    "\nIts effect can be seen in the bottom \nright corner."
                    " Drop it with Q. \nIf an enhancer is affecting a tower, you'll \nsee particle effects on the "
                    "tower.",
                    glm::vec2(500.f, 100.f),
                    8.f
                );
                mState = T3State_ExpectBuild;

                // Highlight the neighborhood around tower for placement guidance
                for (auto tower: mGame.registry.view<Tower, HighlightBox>())
                {
                    if (!mGame.registry.any_of<Highlight>(tower))
                        mGame.registry.emplace<Highlight>(tower);
                }
            }
            break;
        case T3State_ExpectBuild:

            if (mGame.registry.view<EnhancerHolder>().empty())
            {
                // Remove placement highlights
                for (auto tower: mGame.registry.view<Tower, HighlightBox>())
                {
                    if (mGame.registry.any_of<Highlight>(tower))
                        mGame.registry.remove<Highlight>(tower);
                }

                setTutorialTextBox("Another enemy approaches", glm::vec2(500.f, 100.f));
                mState = T3State_TestEnhancer;
            }
            break;
        case T3State_TestEnhancer:
            if (mEnemySpawned)
            {
                // check if enemy is dead
                if (mGame.registry.view<Tag<Tag_Enemy>>().empty())
                {
                    mState = T3State_PromptDestroy;
                }
            }
            else
            {
                mGame.spawnSystem.spawnEnemy(EnemyType::NORMAL, SpawnType::NORMAL, TargetFlag::HIVE);
                mEnemySpawned = true;
            }
            break;
        case T3State_PromptDestroy:
            setTutorialTextBox(
                "Make the enhancer movable by looking \nat it and holding E. You'll \nthen be able to place it again.",
                glm::vec2(500.f, 100.f)
            );

            for (auto enhancer: mGame.registry.view<PlacedEnhancer>()) addKeyPrompt(enhancer, "e_key");

            mState = T3State_WaitComplete;
            break;
        case T3State_WaitComplete:

            // wait for enhancer to be destroyed
            if (mGame.registry.view<PlacedEnhancer>().empty())
            {
                setTutorialTextBox(
                    "Perfect!\nNow you're ready to move on\nto the next tutorial!", glm::vec2(500.f, 100.f)
                );
                mState = T3State_Finished;
            }
            break;
        case T3State_Finished:
            isDone = true;
            break;
        default:
            break;
    }
}

void Tutorial3::init()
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

void Tutorial3::dropEnhancerOnDeath(entt::registry& r, entt::entity e)
{
    const Position& pos = r.get<Position>(e);

    // Spawn a rare enhancer with a strong percent-based modifier
    TowerStats::towerModifiers mods{};
    mods.projectileDamagePercent = 0.5f; // 50% damage boost

    const entt::entity enhancer = EnhancerItem::spawnEnhancerItem(r, glm::vec2(pos.x, pos.y), mods, Rarity::Legendary);
}
