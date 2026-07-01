#pragma once

#include "runtime.hpp"
#include <entt/entt.hpp>
#include "render_system.hpp"

class TutorialMenuRuntime : public Runtime
{
public:
    enum TutorialSelection : int
    {
        None = 0,
        Tutorial1,
        Tutorial2,
        Tutorial3,
        Tutorial4,
        Tutorial5,
        Tutorial6,
        Back,
    };

private:
    entt::registry registry;
    AnimationBank  animationBank;
    RenderSystem   renderer;

    TutorialSelection selectedTutorial = TutorialSelection::None;

    entt::entity tutorialButtons[6]; // 6 tutorial buttons
    entt::entity backButton;

    int  currentButtonIndex = 0; // 0-5 for tutorials, 6 for back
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
    TutorialMenuRuntime(GLFWwindow* window);
    ~TutorialMenuRuntime() = default;

    void init() override;
    void tick(double dt) override;
    void render() override;

    TutorialSelection getSelection() const { return selectedTutorial; }
};
