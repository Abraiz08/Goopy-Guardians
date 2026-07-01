#pragma once
#include "components.hpp"
#include "tutorial.hpp"

class Tutorial3 : public TutorialRuntime
{
private:
    enum T3State
    {
        T3State_Start = 0,
        T3State_AllowDrop,
        T3State_PromptPickup,
        T3State_ExpectPickup,
        T3State_ExpectBuild,
        T3State_TestEnhancer,
        T3State_PromptDestroy,
        T3State_WaitComplete,
        T3State_Finished,

        T3State_Count,
    };

    T3State mState;
    bool    mEnemySpawned = false;
    int     towersPresent = 0;

    void dropEnhancerOnDeath(entt::registry& r, entt::entity e);

public:
    Tutorial3(GLFWwindow* window)
        : TutorialRuntime(window)
        , mState(T3State_Start)
        , mEnemySpawned(false)
        , towersPresent(0)
    {
        // set up a hook so that enemy drops enhancer on death
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().connect<&Tutorial3::dropEnhancerOnDeath>(this);
    }

    ~Tutorial3()
    {
        // clear the hook
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().disconnect(this);
    }

    virtual void tick(double dt) override;
    virtual void init() override;
};
