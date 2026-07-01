#pragma once
#include "components.hpp"
#include "tutorial.hpp"

class Tutorial2 : public TutorialRuntime
{
private:
    enum T2State
    {
        T2State_Start = 0,
        T2State_PromptToggle,
        T2State_PromptCollect,
        T2State_Deposited,
        T2State_WaitBuild,
        T2State_Finished,

        T2State_Count,
    };

    T2State mState;
    bool    mEnemySpawned = false;
    int     towersPresent = 0;

    void dropMineralOnDeath(entt::registry& r, entt::entity e);

public:
    Tutorial2(GLFWwindow* window)
        : TutorialRuntime(window)
        , mState(T2State_Start)
        , mEnemySpawned(false)
        , towersPresent(0)
    {
        // set up a hook so that enemy drops mineral on death
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().connect<&Tutorial2::dropMineralOnDeath>(this);
    }

    ~Tutorial2()
    {
        // clear the hook
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
    }

    virtual void tick(double dt) override;
    virtual void init() override;
};
