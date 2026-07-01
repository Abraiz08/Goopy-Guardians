#include "tutorial_menu_runtime.hpp"
#include "components.hpp"
#include <GLFW/glfw3.h>
#include <iostream>

// internal resolution for UI positioning (must match render_system.cpp)
const float INTERNAL_WIDTH  = 640.0f;
const float INTERNAL_HEIGHT = 360.0f;

TutorialMenuRuntime::TutorialMenuRuntime(GLFWwindow* w)
    : Runtime(w)
    , registry()
    , animationBank()
    , renderer(registry, animationBank, w)
    , currentButtonIndex(1)
{
}

void TutorialMenuRuntime::init()
{
    createMenuUI();
}

void TutorialMenuRuntime::createMenuUI()
{
    entt::entity background = registry.create();
    registry.emplace<SpriteRenderer>(
        background,
        SpriteRenderer{
            .spriteName = "menu_popver",
            .visible    = true,
            .scale      = glm::vec3(1.0f, 1.0f, 1.0f),
        }
    );
    registry.emplace<Position>(background, INTERNAL_WIDTH / 2.0f, INTERNAL_HEIGHT / 2.0f);
    registry.emplace<RenderLayer<RenderLayer_UI>>(background);
    registry.emplace<IsUI>(background);

    // button dimensions
    const float buttonWidth     = 40.0f;
    const float buttonHeight    = 30.0f;
    const float verticalSpacing = 25.0f;
    const float startX          = INTERNAL_WIDTH / 2.0f; // center
    const float startY          = 100.0f;                // top row Y position

    const std::vector<std::string> tutorials = {
        " 1. Basics", " 2. Towers", "3. Enhancers", " 4. Modules", "  5. Goop", "  6. Tools"
    };

    // create 6 tutorial buttons in grid layout (3 in first row, 3 in second)
    for (int i = 0; i < 6; i++)
    {
        float posX = startX;
        float posY = startY + i * verticalSpacing;

        tutorialButtons[i] = registry.create();
        registry.emplace<Position>(tutorialButtons[i], posX, posY);
        registry.emplace<SpriteRenderer>(
            tutorialButtons[i],
            SpriteRenderer{
                .spriteName = "single_player_button",
                .visible    = true,
                .scale      = glm::vec3(1.5f, 1.2f, 1.0f),
                .opacity    = (i == 0) ? 1.0f : 0.4f, // first button highlighted
                .tint       = (i == 0) ? glm::vec4(0.3f, 0.3f, 0.0f, 0.0f) : glm::vec4(0.0f, 0.0f, 0.0f, 0.0f)
            }
        );

        // add text label (tutorial number)
        std::string label = std::to_string(i + 1);
        registry.emplace<TextRenderer>(
            tutorialButtons[i],
            TextRenderer{
                .text      = tutorials[i],
                .fontScale = 8.0f,
                .color     = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
                .startPos  = glm::vec2(-25.0f, -3.0f), // centered on button
            }
        );

        // add button component
        TutorialSelection tutorialEnum =
            static_cast<TutorialSelection>(static_cast<int>(TutorialSelection::Tutorial1) + i);
        registry.emplace<Button>(
            tutorialButtons[i],
            Button{.action = static_cast<MenuSelection>(tutorialEnum), .size = glm::vec2(buttonWidth, buttonHeight)}
        );
        registry.emplace<Clickable>(tutorialButtons[i]);
        registry.emplace<RenderLayer<RenderLayer_UI>>(tutorialButtons[i]);
        registry.emplace<IsUI>(tutorialButtons[i]);
    }

    // create back button (below the grid)
    backButton = registry.create();
    registry.emplace<Position>(backButton, INTERNAL_WIDTH / 2.0f, INTERNAL_HEIGHT - 100.0f);
    registry.emplace<SpriteRenderer>(
        backButton,
        SpriteRenderer{
            .spriteName = "button_alt", .visible = true, .scale = glm::vec3(1.5f, 1.2f, 1.0f), .opacity = 0.4f
        }
    );
    registry.emplace<TextRenderer>(
        backButton,
        TextRenderer{
            .text      = "Back",
            .fontScale = 8.0f,
            .color     = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
            .startPos  = glm::vec2(-10.0f, -3.0f),
        }
    );
    registry.emplace<Button>(
        backButton,
        Button{.action = static_cast<MenuSelection>(TutorialSelection::Back), .size = glm::vec2(100.0f, 30.0f)}
    );
    registry.emplace<Clickable>(backButton);
    registry.emplace<RenderLayer<RenderLayer_UI>>(backButton);
    registry.emplace<IsUI>(backButton);
}

void TutorialMenuRuntime::tick(double dt)
{
    handleInput();
}

void TutorialMenuRuntime::render()
{
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    renderer.render();
    glfwSwapBuffers(window);
}

void TutorialMenuRuntime::handleInput()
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
        if (currentButtonIndex < Tutorial1)
        {
            currentButtonIndex = Back;
        }
    }

    // handle S key (move down) - trigger on release
    if (!keyS && lastKeyS)
    {
        currentButtonIndex++;
        if (currentButtonIndex > Back)
        {
            currentButtonIndex = Tutorial1;
        }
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

void TutorialMenuRuntime::updateButtonStates()
{
    // update all buttons based on current selection
    for (int i = None + 1; i < Back + 1; i++) // 6 tutorials + 1 back button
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

entt::entity TutorialMenuRuntime::getButtonByIndex(int index)
{
    if (index >= Tutorial1 && index < Back)
        return tutorialButtons[index - 1];
    else if (index == Back)
        return backButton;
    else
        return entt::null;
}

void TutorialMenuRuntime::handleButtonSelect()
{
    entt::entity button = getButtonByIndex(currentButtonIndex);

    if (button == entt::null || !registry.any_of<Button>(button))
        return;

    auto& btn = registry.get<Button>(button);

    // map MenuSelection back to TutorialSelection
    selectedTutorial = static_cast<TutorialSelection>(btn.action);

    // set runtime as done to exit menu loop
    isDone = true;
}
