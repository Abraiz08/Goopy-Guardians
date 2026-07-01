#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "system.hpp"
#include <GLFW/glfw3.h>

struct UIElementParams
{
    glm::vec2   pos;
    std::string spriteName = "";
    glm::vec2   scale      = {1.0f, 1.0f};
    glm::vec2   textOffset = {0.0f, 0.0f};
    float       fontScale  = 9.0f;
};

struct ButtonConfig
{
    MenuSelection action;
    std::string   text;
    glm::vec2     startPos;
};

class UISystem : public System
{
private:
    float                       maxWaveBarLength   = 90.0f;
    float                       maxHealthBarLength = 192.0f;
    float                       maxGoopBarLength   = 105.0f;
    entt::entity                waveBar;
    entt::entity                healthBar;
    entt::entity                goopBar;
    entt::entity                infoBox;
    entt::entity                mineralCounter;
    entt::entity                fps;
    entt::entity                waveTime;
    entt::entity                hiveLevel;
    entt::entity                pause;
    float                       fpsUpdateTimer = 0.0f;
    void                        highlightEntity(entt::entity e);
    entt::entity                createUIElement(const UIElementParams& params);
    void                        createPauseMenuUI();
    std::array<ButtonConfig, 3> pauseButtons = {
        {ButtonConfig{.action = MenuSelection::Resume, .text = "Resume", .startPos = {-15.0f, -3.5f}},
         ButtonConfig{.action = MenuSelection::MainMenu, .text = "Main Menu", .startPos = {-20.0f, -3.5f}},
         ButtonConfig{.action = MenuSelection::Quit, .text = "Quit", .startPos = {-10.0f, -3.5f}}}
    };
    std::array<entt::entity, 3> pauseButtonEntities;
    GLFWwindow*                 window;

public:
    UISystem(entt::registry& r, GameGrid& g, GLFWwindow* w)
        : System(r, g)
        , window(w) {};
    ~UISystem() = default;
    void createUI();
    void update(float dt) override;
    // void updateInfoBoxTutorial(TutorialState state);
    void updateInfoBox(std::string_view text);
    void displayGameEnd();
    void displayGameOver();
    void displayPauseMenu();
    void hidePauseMenu();
    int  selected = 0;
    void handleSelection();
};
