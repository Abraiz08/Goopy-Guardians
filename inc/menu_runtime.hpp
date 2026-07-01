#pragma once

#include "runtime.hpp"
#include <entt/entt.hpp>
#include "render_system.hpp"

class MenuRuntime : public Runtime
{
private:
    entt::registry registry;
    AnimationBank  animationBank;
    RenderSystem   renderer;

    MenuSelection selectedAction = MenuSelection::None;

    entt::entity titleText;
    entt::entity singleplayerButton;
    entt::entity multiplayerButton;
    entt::entity tutorialsButton;
    entt::entity quitButton;

    int  currentButtonIndex = 0; // 0 = singleplayer, 1 = multiplayer, 2 = tutorials
    bool lastKeyW           = false;
    bool lastKeyS           = false;
    bool lastKeyE           = false;
    bool lastKeyEsc         = false;

    void         createMenuUI();
    void         handleInput();
    void         updateButtonStates();
    void         handleButtonSelect();
    entt::entity getButtonByIndex(int index);

public:
    MenuRuntime(GLFWwindow* window);
    ~MenuRuntime() = default;

    void init() override;
    void tick(double dt) override;
    void render() override;

    MenuSelection getSelection() const { return selectedAction; }
};
