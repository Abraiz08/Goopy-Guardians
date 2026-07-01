#include "menu_runtime.hpp"
#include "components.hpp"
#include <GLFW/glfw3.h>
#include <iostream>

// internal resolution for UI positioning (must match render_system.cpp)
const float INTERNAL_WIDTH  = 640.0f;
const float INTERNAL_HEIGHT = 360.0f;

MenuRuntime::MenuRuntime(GLFWwindow* w)
    : Runtime(w)
    , registry()
    , animationBank()
    , renderer(registry, animationBank, w)
{
    std::cout << "MenuRuntime constructor complete" << std::endl;
}

void MenuRuntime::init()
{
    std::cout << "MenuRuntime::init() called" << std::endl;
    createMenuUI();
    std::cout << "MenuRuntime::init() complete" << std::endl;
}

void MenuRuntime::createMenuUI()
{
    // background image
    entt::entity background = registry.create();
    registry.emplace<SpriteRenderer>(
        background,
        SpriteRenderer{
            .spriteName = "main_background",
            .visible    = true,
            .scale      = glm::vec3(640.0f / 500.0f, 360.0f / 256.0f, 1.0f),
        }
    );
    registry.emplace<Position>(background, INTERNAL_WIDTH / 2.0f, INTERNAL_HEIGHT / 2.0f);
    registry.emplace<RenderLayer<RenderLayer_UIBackground>>(background);
    registry.emplace<IsUI>(background);

    // button dimensions
    const float buttonWidth   = 120.0f;
    const float buttonHeight  = 15.0f;
    const float buttonSpacing = 25.0f;                   // spacing between buttons
    const float buttonX       = INTERNAL_WIDTH - 120.0f; // right side with margin
    const float startY        = 220.0f;                  // start from bottom

    // create singleplayer button (top)
    singleplayerButton = registry.create();
    registry.emplace<Position>(singleplayerButton, buttonX, startY + buttonSpacing);
    registry.emplace<SpriteRenderer>(
        singleplayerButton,
        SpriteRenderer{
            .spriteName = "single_player_button",
            .visible    = true,
            .opacity    = 1.0f, // start highlighted
            .tint       = glm::vec4(0.3f, 0.3f, 0.0f, 0.0f)
        }
    );
    registry.emplace<TextRenderer>(
        singleplayerButton,
        TextRenderer{
            .text      = "SINGLEPLAYER",
            .fontScale = 8.0f,
            .color     = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
            .startPos  = glm::vec2(-30.0f, -3.5f), // centered on button
        }
    );
    registry.emplace<Button>(
        singleplayerButton, Button{.action = MenuSelection::Singleplayer, .size = glm::vec2(buttonWidth, buttonHeight)}
    );
    registry.emplace<Clickable>(singleplayerButton);
    registry.emplace<RenderLayer<RenderLayer_UIText>>(singleplayerButton);
    registry.emplace<IsUI>(singleplayerButton);

    // create multiplayer button (middle)
    // multiplayerButton = registry.create();
    // registry.emplace<Position>(multiplayerButton, buttonX, startY + buttonSpacing);
    // registry.emplace<SpriteRenderer>(
    //     multiplayerButton,
    //     SpriteRenderer{
    //         .spriteName = "single_player_button",
    //         .visible    = true,
    //         .scale      = glm::vec3(1.2f, 1.0f, 1.0f),
    //         .opacity    = 0.4f // not selected initially
    //     }
    // );
    // registry.emplace<TextRenderer>(
    //     multiplayerButton,
    //     TextRenderer{
    //         .text      = "MULTIPLAYER",
    //         .fontScale = 8.0f,
    //         .color     = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
    //         .startPos  = glm::vec2(-28.0f, -3.5f), // centered on button
    //     }
    // );
    // registry.emplace<Button>(
    //     multiplayerButton, Button{.action = MenuSelection::Multiplayer, .size = glm::vec2(buttonWidth, buttonHeight)}
    // );
    // registry.emplace<Clickable>(multiplayerButton);
    // registry.emplace<RenderLayer<RenderLayer_UI>>(multiplayerButton);

    // create tutorials button (bottom)
    tutorialsButton = registry.create();
    registry.emplace<Position>(tutorialsButton, buttonX, startY + buttonSpacing * 2);
    registry.emplace<SpriteRenderer>(
        tutorialsButton,
        SpriteRenderer{
            .spriteName = "single_player_button",
            .visible    = true,
            .opacity    = 0.4f // not selected initially
        }
    );
    registry.emplace<TextRenderer>(
        tutorialsButton,
        TextRenderer{
            .text      = "TUTORIALS",
            .fontScale = 8.0f,
            .color     = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
            .startPos  = glm::vec2(-20.0f, -3.5f), // centered on button
        }
    );
    registry.emplace<Button>(
        tutorialsButton, Button{.action = MenuSelection::Tutorials, .size = glm::vec2(buttonWidth, buttonHeight)}
    );
    registry.emplace<Clickable>(tutorialsButton);
    registry.emplace<RenderLayer<RenderLayer_UI>>(tutorialsButton);
    registry.emplace<IsUI>(tutorialsButton);

    // create quit button
    quitButton = registry.create();
    registry.emplace<Position>(quitButton, buttonX, startY + buttonSpacing * 3);
    registry.emplace<SpriteRenderer>(
        quitButton,
        SpriteRenderer{
            .spriteName = "single_player_button",
            .visible    = true,
            .opacity    = 0.4f // not selected initially
        }
    );
    registry.emplace<TextRenderer>(
        quitButton,
        TextRenderer{
            .text      = "QUIT",
            .fontScale = 8.0f,
            .color     = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
            .startPos  = glm::vec2(-10.0f, -3.5f), // centered on button
        }
    );
    registry.emplace<Button>(
        quitButton, Button{.action = MenuSelection::Quit, .size = glm::vec2(buttonWidth, buttonHeight)}
    );
    registry.emplace<Clickable>(quitButton);
    registry.emplace<RenderLayer<RenderLayer_UI>>(quitButton);
    registry.emplace<IsUI>(quitButton);
}

void MenuRuntime::tick(double dt)
{
    handleInput();
}

void MenuRuntime::handleInput()
{
    // get keyboard state
    bool keyW   = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    bool keyS   = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    bool keyE   = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    bool keyEsc = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;

    // handle W key (move up) - trigger on release
    if (!keyW && lastKeyW)
    {
        currentButtonIndex--;
        if (currentButtonIndex < 0)
            currentButtonIndex = 2; // wrap to bottom
    }

    // handle S key (move down) - trigger on release
    if (!keyS && lastKeyS)
    {
        currentButtonIndex++;
        if (currentButtonIndex > 2)
            currentButtonIndex = 0; // wrap to top
    }

    // handle E key (select) - trigger on release
    if (!keyE && lastKeyE)
    {
        handleButtonSelect();
    }

    // handle esc key - closes game
    if (keyEsc && !lastKeyEsc)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        exit(0);
    }

    // update button visual states
    updateButtonStates();

    // store key states for next frame
    lastKeyW   = keyW;
    lastKeyS   = keyS;
    lastKeyE   = keyE;
    lastKeyEsc = keyEsc;
}

void MenuRuntime::updateButtonStates()
{
    // update all buttons based on current selection
    for (int i = 0; i < 4; i++)
    {
        entt::entity button = getButtonByIndex(i);
        if (button == entt::null)
            continue;

        bool isSelected = (i == currentButtonIndex);

        // update button component
        if (registry.any_of<Button>(button))
        {
            registry.patch<Button>(button, [isSelected](Button& btn) { btn.isHovered = isSelected; });
        }

        // update visual feedback
        if (registry.any_of<SpriteRenderer>(button))
        {
            registry.patch<SpriteRenderer>(
                button,
                [isSelected](SpriteRenderer& sprite)
                {
                    sprite.opacity = isSelected ? 1.0f : 0.4f;
                    sprite.tint    = isSelected ? glm::vec4(0.3f, 0.3f, 0.0f, 0.0f) : glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
                }
            );
        }
    }
}

entt::entity MenuRuntime::getButtonByIndex(int index)
{
    switch (index)
    {
        case 0:
            return singleplayerButton;
        // case 1:
        //     return multiplayerButton;
        case 1:
            return tutorialsButton;
        case 2:
            return quitButton;
        default:
            return entt::null;
    }
}

void MenuRuntime::handleButtonSelect()
{
    entt::entity button = getButtonByIndex(currentButtonIndex);

    if (button == entt::null || !registry.any_of<Button>(button))
        return;

    auto& btn      = registry.get<Button>(button);
    selectedAction = btn.action;

    // set runtime as done to exit menu loop
    isDone = true;
}

void MenuRuntime::render()
{
    // clear screen with dark background
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // render menu UI
    renderer.render();

    glfwSwapBuffers(window);
}
