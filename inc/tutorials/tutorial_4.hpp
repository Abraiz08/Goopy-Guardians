#pragma once
#include "components.hpp"
#include "tutorial.hpp"

class Tutorial4 : public TutorialRuntime
{
private:
    enum T4State
    {
        T4State_Start = 0,
        T4State_AllowDrop,
        T4State_PromptPickup,
        T4State_ExpectPickup,
        T4State_ExpectInsert,
        T4State_TestModule,

        T4State_PromptPickup2,
        T4State_ExpectPickup2,
        T4State_ExpectInsert2,
        T4State_ExpectDrop,
        T4State_TestModule2,

        T4State_PromptDestroy,
        T4State_WaitComplete,
        T4State_Finished,

        T4State_Count,
    };

    T4State mState;
    bool    mEnemySpawned = false;
    int     towersPresent = 0;

    void dropModuleOnDeath(entt::registry& r, entt::entity e);

public:
    Tutorial4(GLFWwindow* window)
        : TutorialRuntime(window)
        , mState(T4State_Start)
        , mEnemySpawned(false)
        , towersPresent(0)
    {
        // set up a hook so that enemy drops enhancer on death
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().connect<&Tutorial4::dropModuleOnDeath>(this);
    }

    ~Tutorial4()
    {
        // clear the hook
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
    }

    virtual void tick(double dt) override;
    virtual void init() override;
};
