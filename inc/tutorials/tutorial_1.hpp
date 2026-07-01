#pragma once
#include "components.hpp"
#include "tutorial.hpp"

class Tutorial1 : public TutorialRuntime
{
private:
    enum T1State
    {
        T1State_Start = 0,
        T1State_PromptDash,
        T1State_WaitDash,
        T1State_DashDelay,
        T1State_PromptCollect,
        T1State_Deposited,
        T1State_Finished,

        T1State_Count,
    };

    T1State mState;
    float   mDashDelayTimer = 0.0f;

public:
    Tutorial1(GLFWwindow* window)
        : TutorialRuntime(window)
        , mState(T1State_Start)
    {
    }

    virtual void tick(double dt) override;
    virtual void init() override;
};
