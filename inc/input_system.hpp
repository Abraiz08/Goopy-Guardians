#pragma once
#include <GLFW/glfw3.h>

#include "system.hpp"

// forward declaration
class TowerSystem;
class UISystem;

struct KeyMappings
{
    int keyLeft               = GLFW_KEY_A;
    int keyRight              = GLFW_KEY_D;
    int keyUp                 = GLFW_KEY_W;
    int keyDown               = GLFW_KEY_S;
    int keyActionMain         = GLFW_KEY_E;
    int keyActionSecondary    = GLFW_KEY_Q;
    int keyActionMovement     = GLFW_KEY_LEFT_SHIFT;
    int keyMenu               = GLFW_KEY_ESCAPE;
    int keyExit               = GLFW_KEY_ESCAPE;
    int keyFps                = GLFW_KEY_F;
    int keyTutorialContinue   = GLFW_KEY_SPACE;
    int keyRelocateWrench     = GLFW_KEY_R; // relocate wrench
    int keyRelocateFreezeTool = GLFW_KEY_T; // relocate freeze tool (if present)
};

struct KeyPresses
{
    bool keyLeft               = GLFW_RELEASE;
    bool keyRight              = GLFW_RELEASE;
    bool keyUp                 = GLFW_RELEASE;
    bool keyDown               = GLFW_RELEASE;
    bool keyActionMain         = GLFW_RELEASE;
    bool keyActionSecondary    = GLFW_RELEASE;
    bool keyActionMovement     = GLFW_RELEASE;
    bool keyMenu               = GLFW_RELEASE;
    bool keyExit               = GLFW_RELEASE;
    bool keyFps                = GLFW_RELEASE;
    bool keyTutorialContinue   = GLFW_RELEASE;
    bool keyRelocateWrench     = GLFW_RELEASE;
    bool keyRelocateFreezeTool = GLFW_RELEASE;
};

class InputSystem : public System
{
public:
    InputSystem(entt::registry& r, GameGrid& g, GLFWwindow* w, TowerSystem& ts, UISystem& us)
        : System(r, g)
        , window(w)
        , towerSystem(ts)
        , uiSystem(us)
    {
    }

    void update(float dt) override;

private:
    void fetchKeyPresses();

    GLFWwindow*  window;
    TowerSystem& towerSystem;
    UISystem&    uiSystem;
    KeyMappings  m_keyMappings;
    KeyPresses   m_currKeyPresses;
    KeyPresses   m_lastKeyPresses;
};
