#pragma once
#include "GLFW/glfw3.h"
#include "components.hpp"
#include "entt/entity/fwd.hpp"
#include "tutorial.hpp"

class Tutorial6 : public TutorialRuntime
{
private:
    enum T6State
    {
        T6State_Start = 0,
        T6State_WrenchHeld,
        T6State_WrenchUsed,
        T6State_WaitEnemyDrop,
        T6State_WaitEnemyDrop2,
        T6State_WaitFreezeGunHeld,
        T6State_WaitFreezeGunHeld2,
        T6State_WaitFreezeGunHeld3,
        T6State_WaitEnemyFrozen,
        T6State_WaitFrozenEnemyDead,
        T6State_Finished,

        T6State_Count,
    };

    T6State      mState;
    bool         mAlreadyDropped = false;
    bool         mHoldingWrench  = false;
    entt::entity freezeGun;
    entt::entity wrench;

    void dropFreezeGunOnDeath(entt::registry& r, entt::entity e);

public:
    Tutorial6(GLFWwindow* window)
        : TutorialRuntime(window)
        , mState(T6State_Start)
        , mAlreadyDropped(false)
        , mHoldingWrench(false)
        , freezeGun(entt::null)
        , wrench(entt::null)
    {
        mGame.registry.on_destroy<Tag<Tag_Enemy>>().connect<&Tutorial6::dropFreezeGunOnDeath>(this);
    }

    ~Tutorial6() {}

    virtual void tick(double dt) override;
    virtual void init() override;
};
