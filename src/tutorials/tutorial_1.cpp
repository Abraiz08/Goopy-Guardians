#include "tutorials/tutorial_1.hpp"
#include "entt/entity/fwd.hpp"
#include "tutorials/tutorial.hpp"
#include "components.hpp"

void Tutorial1::tick(double dt)
{
    TutorialRuntime::tick(dt);

    if (!checkTutorialContinued())
        return;

    // bring hive and towers to full hp
    auto hive = mGame.registry.view<Hive>().front();
    mGame.registry.patch<Health>(hive, [](Health& h) { h.current = h.max; });

    // perform shared tutorial logic

    // perform state-specifc tutorial logic
    switch (mState)
    {
        case T1State_Start:
            // this is only hit once, and immediately enters the textbox thing and swaps state
            setTutorialTextBox("Use WASD to move around!", glm::vec2(500.f, 100.f));

            addKeyPrompt(mGame.registry.view<Player>().front(), "WASD");

            mState = T1State_PromptDash;
            break;

        case T1State_PromptDash:
            setTutorialTextBox(
                "Press SHIFT to dash in the direction\nyou're moving or facing!", glm::vec2(500.f, 100.f)
            );

            // addKeyPrompt(mGame.registry.view<Player>().front(), "SHIFT");

            mState = T1State_WaitDash;
            break;

        case T1State_WaitDash:
            // wait for the player to dash (dashCooldownTimer > 0 means they just dashed)
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).dashCooldownTimer > 0.0f)
            {
                mDashDelayTimer = 0.7f;
                mState          = T1State_DashDelay;
            }
            break;

        case T1State_DashDelay:
            // wait before showing mineral collection
            mDashDelayTimer -= static_cast<float>(dt);
            if (mDashDelayTimer <= 0.0f)
            {
                // spawn mineral now to avoid softlock if player picks it up before dashing
                auto hive           = mGame.registry.view<Hive>().front();
                auto relativeCenter = mGame.registry.get<Position>(hive).pos;
                auto htDim          = mGame.registry.get<Dimensions>(hive);
                auto mineral        = mGame.mineralSystem.spawnMineral(
                    mGame.registry, relativeCenter.x + htDim.size.x * 48 + 4, relativeCenter.y + htDim.size.y + 4
                );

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

                setTutorialTextBox(
                    "A mineral bundle has appeared near\n"
                    "the hive!\n\n"
                    "Walk to the mineral bundle\n"
                    "to pick it up.",
                    glm::vec2(500.f, 100.f)
                );

                mState = T1State_PromptCollect;
            }
            break;

        case T1State_PromptCollect:
            if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).backpackMineralCount > 0)
            {
                mGame.registry.emplace<Highlight>(mGame.registry.view<Hive>().front());
                setTutorialTextBox(
                    "Now you've collected 1 bundle of\n10 minerals in your backpack! Your \nbackpack has a fixed "
                    "capacity that \n"
                    "is seen when picking up minerals.\n"
                    "Walking near the hive will deposit \n"
                    "minerals into the hive.\n"
                    "\nTry it out now!",
                    glm::vec2(500.f, 100.f),
                    8.f
                );
                mState = T1State_Deposited;
            }
            break;
        case T1State_Deposited:
            // wait for hive mineral count to reach 20
            if (mGame.registry.get<GameInfo>(mGame.registry.view<GameInfo>().front()).mineralCount == 10)
            {
                mGame.registry.remove<Highlight>(mGame.registry.view<Hive>().front());
                setTutorialTextBox(
                    "Perfect!\nNow you're ready to move on\nto the next tutorial!", glm::vec2(500.f, 100.f)
                );
                mState = T1State_Finished;
            }
            break;
        case T1State_Finished:
            isDone = true;
            break;
        default:
            break;
    }
}

void Tutorial1::init()
{
    TutorialRuntime::init();

    mGame.registry.emplace<HighlightBox>(
        mGame.registry.view<Player>().front(),
        std::move(
            HighlightBox{
                .size    = 1.f,
                .visible = false,
            }
        )
    );

    // set minerals to 0
    mGame.registry.patch<GameInfo>(mGame.registry.view<GameInfo>().front(), [](GameInfo& gi) { gi.mineralCount = 0; });
}
