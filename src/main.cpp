#include <chrono>
#include <ctime>
#include <iostream>
#include <thread>

#ifndef NOMINMAX
    #define NOMINMAX
#endif

#define GL3W_IMPLEMENTATION
#include <GL/gl3w.h> // loader

#include <GLFW/glfw3.h> // window

// game
#include "runtime.hpp"
#include "game.hpp"
#include "menu_runtime.hpp"
#include "tutorial_menu_runtime.hpp"

// tutorials
#include "tutorials/tutorial_1.hpp"
#include "tutorials/tutorial_2.hpp"
#include "tutorials/tutorial_3.hpp"
#include "tutorials/tutorial_4.hpp"
#include "tutorials/tutorial_5.hpp"
#include "tutorials/tutorial_6.hpp"

GLFWwindow* createWindow();

int main(int argc, char** argv)
{
    // Create window
    GLFWwindow* window = createWindow();
    if (!window)
    {
        return -1;
    }

    Runtime* rt       = nullptr;
    bool     showMenu = (argc != 2); // show menu unless launching with command line args

    constexpr const auto FIXED_DT      = std::chrono::duration(1s / 60.f);
    bool                 wasInTutorial = false;

    // main application loop
    while (!glfwWindowShouldClose(window))
    {
        if (showMenu) // no runtime args
        {
            MenuSelection selection;
            if (wasInTutorial)
            {
                selection = MenuSelection::Tutorials;
            }
            else
            {
                // create and run menu
                MenuRuntime* menu = new MenuRuntime(window);
                menu->init();

                float lastFrame = 0.0f;
                // menu loop
                while (!glfwWindowShouldClose(window) && !menu->getRuntimeDone())
                {
                    float currentFrame = static_cast<float>(glfwGetTime());
                    float deltaTime    = currentFrame - lastFrame;
                    lastFrame          = currentFrame;

                    glfwPollEvents();
                    menu->tick(deltaTime);
                    menu->render();
                }

                // get menu selection
                selection = menu->getSelection();
                delete menu;
            }

            // handle menu selection
            switch (selection)
            {
                case MenuSelection::Singleplayer:
                    rt       = new Game(window);
                    showMenu = false;
                    break;
                case MenuSelection::Multiplayer:
                    // TODO: implement multiplayer
                    std::cout << "Multiplayer not yet implemented" << std::endl;
                    rt       = nullptr;
                    showMenu = true;
                    break; // return to menu without creating a game instance
                case MenuSelection::Tutorials:
                    // show tutorial selection menu
                    {
                        bool showTutorialMenu = true;
                        while (showTutorialMenu && !glfwWindowShouldClose(window))
                        {
                            TutorialMenuRuntime* tutorialMenu = new TutorialMenuRuntime(window);
                            tutorialMenu->init();

                            float tutLastFrame = 0.0f;
                            // tutorial menu loop
                            while (!glfwWindowShouldClose(window) && !tutorialMenu->getRuntimeDone())
                            {
                                float currentFrame = static_cast<float>(glfwGetTime());
                                float deltaTime    = currentFrame - tutLastFrame;
                                tutLastFrame       = currentFrame;

                                glfwPollEvents();
                                tutorialMenu->tick(deltaTime);
                                tutorialMenu->render();
                            }

                            // get tutorial selection
                            TutorialMenuRuntime::TutorialSelection tutSelection = tutorialMenu->getSelection();
                            delete tutorialMenu;

                            wasInTutorial = true;

                            // handle tutorial selection
                            switch (tutSelection)
                            {
                                case TutorialMenuRuntime::Tutorial1:
                                    rt               = new Tutorial1(window);
                                    showTutorialMenu = false; // exit tutorial menu to run tutorial
                                    break;
                                case TutorialMenuRuntime::Tutorial2:
                                    rt               = new Tutorial2(window);
                                    showTutorialMenu = false;
                                    break;
                                case TutorialMenuRuntime::Tutorial3:
                                    rt               = new Tutorial3(window);
                                    showTutorialMenu = false;
                                    break;
                                case TutorialMenuRuntime::Tutorial4:
                                    rt               = new Tutorial4(window);
                                    showTutorialMenu = false;
                                    break;
                                case TutorialMenuRuntime::Tutorial5:
                                    rt               = new Tutorial5(window);
                                    showTutorialMenu = false;
                                    break;
                                case TutorialMenuRuntime::Tutorial6:
                                    rt               = new Tutorial6(window);
                                    showTutorialMenu = false;
                                    break;
                                case TutorialMenuRuntime::Back:
                                case TutorialMenuRuntime::None:
                                default:
                                    // return to main menu
                                    showMenu         = true;
                                    showTutorialMenu = false; // exit tutorial menu
                                    wasInTutorial    = false;
                                    break;
                            }
                        }
                    }
                    break;
                case MenuSelection::Quit:
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                    break;
                case MenuSelection::None:
                default:
                    // exit application
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                    break;
            }
        }
        else if (argc == 2)
        {
            // launch directly from command line args (bypass menu)
            switch (argv[1][0])
            {
                case '1':
                    rt = new Tutorial1(window);
                    break;
                case '2':
                    rt = new Tutorial2(window);
                    break;
                case '3':
                    rt = new Tutorial3(window);
                    break;
                case '4':
                    rt = new Tutorial4(window);
                    break;
                case '5':
                    rt = new Tutorial5(window);
                    break;
                case '6':
                    rt = new Tutorial6(window);
                    break;
                default:
                    rt = new Game(window);
                    break;
            }
            argc = 0; // prevent re-entering this block
        }

        // run game/tutorial if one was selected
        if (rt != nullptr)
        {
            std::cout << "Starting game/tutorial..." << std::endl;
            rt->init();

            float lastFrame = glfwGetTime();
            // game loop
            while (!glfwWindowShouldClose(window) && !rt->getRuntimeDone())
            {
                const auto start        = std::chrono::steady_clock::now();
                float      currentFrame = static_cast<float>(glfwGetTime());
                float      deltaTime    = currentFrame - lastFrame;
                lastFrame               = currentFrame;

                glfwPollEvents();
                rt->tick(deltaTime);
                rt->render();

                const auto end = std::chrono::steady_clock::now();
                std::this_thread::sleep_for(FIXED_DT - (end - start));
            }

            // cleanup runtime before returning to menu
            delete rt;
            rt = nullptr;

            showMenu = true;
        }
    }

    // Cleanup
    glfwTerminate();
    return 0;
}

const int window_width_px  = 1280; // figure out these values later
const int window_height_px = 720;

GLFWwindow* createWindow()
{
    if (!glfwInit())
    {
        std::cerr << "glfwInit failed\n";
        return nullptr;
    }

    glfwSwapInterval(0);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_RESIZABLE, 0);

    GLFWwindow* window = glfwCreateWindow(window_width_px, window_height_px, "Goopy Guardians", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "glfwCreateWindow failed\n";
        glfwTerminate();
        return nullptr;
    }
    glfwMakeContextCurrent(window);
    // vsync
    glfwSwapInterval(1);

    if (gl3wInit())
    {
        std::cerr << "gl3w_init failed\n";
        return nullptr;
    }

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);

    return window;
}
