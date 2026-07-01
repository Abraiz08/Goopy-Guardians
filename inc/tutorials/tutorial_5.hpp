#pragma once
#include "components.hpp"
#include "tutorial.hpp"

class Tutorial5 : public TutorialRuntime
{
private:
    enum T5State
    {
        T5State_Start = 0, // T5State_PromptOvergoopedDisableTower,
        T5State_PromptOvergoopedDestroyTower,

        T5State_PromptCollect,
        T5State_Deposited,
        T5State_WaitBuild,
        T5State_Finished,

        T5State_Count,
    };

    T5State mState;
    bool    mEnemySpawned = false;
    int     towersPresent = 0;

    bool hasDeactivatedTower = false;
    bool hasDestroyedTower   = false;
    bool lastSpawns          = false;
    bool lastSet             = false;

    // State setup flags to prevent repeated component emplacement
    bool mStartStateSetup         = false;
    bool mDestroyTowerStateSetup  = false;
    bool mPromptCollectStateSetup = false;
    bool mDepositedStateSetup     = false;
    bool mWaitBuildStateSetup     = false;
    bool mFinishedStateSetup      = false;

    void dropMineralOnDeath(entt::registry& r, entt::entity e);

public:
    Tutorial5(GLFWwindow* window)
        : TutorialRuntime(window)
        , mState(T5State_Start)
        , mEnemySpawned(false)
        , towersPresent(0)
        , hasDeactivatedTower(false)
        , hasDestroyedTower(false)
        , mStartStateSetup(false)
        , mDestroyTowerStateSetup(false)
        , mPromptCollectStateSetup(false)
        , mDepositedStateSetup(false)
        , mWaitBuildStateSetup(false)
        , mFinishedStateSetup(false)
    {
        // set up a hook so that enemy drops mineral on death
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().connect<&Tutorial5::dropMineralOnDeath>(this);
    }

    ~Tutorial5()
    {
        // clear the hook
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
    }

    virtual void tick(double dt) override;
    virtual void init() override;
};
