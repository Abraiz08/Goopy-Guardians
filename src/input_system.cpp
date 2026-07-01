#include "input_system.hpp"
#include "components.hpp"
#include "tower_system.hpp"
#include "ui_system.hpp"
#include "build_system.hpp"
#include <GLFW/glfw3.h>
#include <cassert>

void InputSystem::update(float dt)
{
    fetchKeyPresses();

    auto view = registry.view<Player>();

    for (auto entity: view)
    {
        auto& player = view.get<Player>(entity);

        registry.patch<Player>(
            entity,
            [this](Player& p)
            { p.tutorialNextPressed = m_currKeyPresses.keyTutorialContinue && !m_lastKeyPresses.keyTutorialContinue; }
        );

        // we need this directional determinism logic to know which direction the player is facing.
        // track which direction was pressed first for facing priority
        bool horizontalPressed    = m_currKeyPresses.keyLeft || m_currKeyPresses.keyRight;
        bool verticalPressed      = m_currKeyPresses.keyUp || m_currKeyPresses.keyDown;
        bool wasHorizontalPressed = m_lastKeyPresses.keyLeft || m_lastKeyPresses.keyRight;
        bool wasVerticalPressed   = m_lastKeyPresses.keyUp || m_lastKeyPresses.keyDown;

        // if horizontal was just pressed and vertical wasn't already held
        if (horizontalPressed && !wasHorizontalPressed && !wasVerticalPressed)
        {
            player.lastDirectionPressed = 1; // horizontal priority
        }
        // if vertical was just pressed and horizontal wasn't already held
        else if (verticalPressed && !wasVerticalPressed && !wasHorizontalPressed)
        {
            player.lastDirectionPressed = 2; // vertical priority
        }
        // if horizontal released but vertical still held, switch to vertical priority
        else if (!horizontalPressed && verticalPressed && player.lastDirectionPressed == 1)
        {
            player.lastDirectionPressed = 2;
        }
        // if vertical released but horizontal still held, switch to horizontal priority
        else if (!verticalPressed && horizontalPressed && player.lastDirectionPressed == 2)
        {
            player.lastDirectionPressed = 1;
        }
        // if both released, reset priority
        else if (!horizontalPressed && !verticalPressed)
        {
            player.lastDirectionPressed = 0;
        }

        player.moveLeft  = m_currKeyPresses.keyLeft;
        player.moveRight = m_currKeyPresses.keyRight;
        player.moveUp    = m_currKeyPresses.keyUp;
        player.moveDown  = m_currKeyPresses.keyDown;

        // dash input (SHIFT key)
        if (m_currKeyPresses.keyActionMovement && !m_lastKeyPresses.keyActionMovement)
        {
            player.dashPressed = true;
        }

        // track if E is held while holding an item (for hold-to-reset features)
        player.useItemHeld = (m_currKeyPresses.keyActionMain == true && player.heldItem != entt::null);

        // E Key pressed
        if (m_currKeyPresses.keyActionMain == true && m_lastKeyPresses.keyActionMain == false)
        {
            // Using currently held item takes priority
            if (player.heldItem != entt::null)
            {
                player.useItem = true;
            }
            // Placing tower while in build mode
            else if (player.inBuildMode)
            {
                player.placeTower = true;
            }
            // Interacting with entities in the world takes lowest priority
            else
            {
                if (player.lookingAt != entt::null)
                {
                    // Start enhancer deconstruction when looking at a placed enhancer
                    if (registry.all_of<Tag<Tag_Enhancer>>(player.lookingAt))
                    {
                        player.deconstructingEnhancer = true;
                    }
                    else if (registry.all_of<Tag<Tag_Item>>(player.lookingAt))
                    {
                        player.pickUpItem = true;
                    }
                    else if (registry.all_of<Tag<Tag_Tower>>(player.lookingAt))
                    {
                        // directly toggle the tower state
                        towerSystem.switchTowerState(player.lookingAt);
                    }
                    else if (registry.all_of<Hive>(player.lookingAt))
                    {
                        // deposit minerals into hive
                        player.depositMinerals = true;
                    }
                    else
                    {
                        assert(false && "Only items, towers, enhancers, and hives should be in focus");
                    }
                }
            }
        }
        // E key released
        else if (m_currKeyPresses.keyActionMain == false && m_lastKeyPresses.keyActionMain == true)
        {
            player.depositMinerals        = false;
            player.deconstructingEnhancer = false;
        }

        // Q key pressed
        if (m_currKeyPresses.keyActionSecondary == true && m_lastKeyPresses.keyActionSecondary == false)
        {
            // Dropping currently held item takes priority
            if (player.heldItem != entt::null)
            {
                player.dropItem = true;
            }
            // Exiting build mode takes priority over entering build mode and deconstruction
            else if (player.inBuildMode)
            {
                player.inBuildMode = false;
            }
            // TODO: Deconstruction timer needs to happen in a tower-centric system
            else if (registry.all_of<Tag<Tag_Tower>>(player.lookingAt))
            {
                player.deconstructingTower = true;
            }
            // Entering build mode is lowest priority
            else
            {
                player.inBuildMode = true;
            }
        }

        // Q key released
        else if (m_currKeyPresses.keyActionSecondary == false && m_lastKeyPresses.keyActionSecondary == true)
        {
            player.deconstructingTower = false;
        }
    }

    // F KEY PRESSED (FPS FOR M2 REQ)
    if (auto fps = registry.view<Tag<Tag_FPS>>();
        m_currKeyPresses.keyFps == true && m_currKeyPresses.keyFps != m_lastKeyPresses.keyFps && !fps.empty())
    {
        registry.patch<TextRenderer>(fps.front(), [](TextRenderer& tr) { tr.visible = !tr.visible; });
    }

    // R KEY PRESSED - relocate wrench to hive proxmity
    if (m_currKeyPresses.keyRelocateWrench == true && m_lastKeyPresses.keyRelocateWrench == false) [[unlikely]]
    {
        auto wrenchView = registry.view<Wrench, Position>();
        auto hiveView   = registry.view<Hive, Position>();

        if (wrenchView.begin() != wrenchView.end() && hiveView.begin() != hiveView.end())
        {
            glm::vec2 hivePos   = registry.get<Position>(hiveView.front()).pos;
            glm::vec2 targetPos = hivePos - glm::vec2(44.0f, 0.0f);

            for (auto wrenchEntity: wrenchView)
            {
                registry.patch<Position>(wrenchEntity, [targetPos](Position& pos) { pos.pos = targetPos; });
            }
        }
    }

    // T KEY PRESSED - relocate freeze tool to hive proximity (only if exists)
    if (m_currKeyPresses.keyRelocateFreezeTool == true && m_lastKeyPresses.keyRelocateFreezeTool == false) [[unlikely]]
    {
        auto freezeToolView =
            registry
                .view<FreezeToolCooldown, Position>(); // FTCooldown is the thing that indicates item is freeze tool?
        auto hiveView = registry.view<Hive, Position>();

        if (freezeToolView.begin() != freezeToolView.end() && hiveView.begin() != hiveView.end())
        {
            glm::vec2 hivePos   = registry.get<Position>(hiveView.front()).pos;
            glm::vec2 targetPos = hivePos + glm::vec2(44.0f, 0.0f);

            for (auto freezeToolEntity: freezeToolView)
            {
                registry.patch<Position>(freezeToolEntity, [targetPos](Position& pos) { pos.pos = targetPos; });
            }
            // alternatively use .front() on the view if there is just one
        }
    }

    // pause menu navigation
    if (registry.ctx().contains<GamePaused>())
    {
        if (m_currKeyPresses.keyUp && !m_lastKeyPresses.keyUp)
        {
            uiSystem.selected--;
            if (uiSystem.selected < 0)
                uiSystem.selected = 2;
        }
        else if (m_currKeyPresses.keyDown && !m_lastKeyPresses.keyDown)
        {
            uiSystem.selected++;
            if (uiSystem.selected > 2)
                uiSystem.selected = 0;
        }
        else if (m_currKeyPresses.keyActionMain && !m_lastKeyPresses.keyActionMain)
        {
            uiSystem.handleSelection();
        }
    }

    // ESC key pressed -- IMPORTANT: when saving is implemented pls update
    if (m_currKeyPresses.keyExit && !m_lastKeyPresses.keyExit)
    {
        if (!registry.ctx().contains<GamePaused>())
        {
            registry.ctx().emplace<GamePaused>();
        }
    }
}

void InputSystem::fetchKeyPresses()
{
    // storing last frame's key presses
    m_lastKeyPresses = m_currKeyPresses;

    // fetching this frame's key presses
    m_currKeyPresses.keyLeft               = glfwGetKey(window, m_keyMappings.keyLeft);
    m_currKeyPresses.keyRight              = glfwGetKey(window, m_keyMappings.keyRight);
    m_currKeyPresses.keyUp                 = glfwGetKey(window, m_keyMappings.keyUp);
    m_currKeyPresses.keyDown               = glfwGetKey(window, m_keyMappings.keyDown);
    m_currKeyPresses.keyActionMain         = glfwGetKey(window, m_keyMappings.keyActionMain);
    m_currKeyPresses.keyActionSecondary    = glfwGetKey(window, m_keyMappings.keyActionSecondary);
    m_currKeyPresses.keyActionMovement     = glfwGetKey(window, m_keyMappings.keyActionMovement);
    m_currKeyPresses.keyMenu               = glfwGetKey(window, m_keyMappings.keyMenu);
    m_currKeyPresses.keyExit               = glfwGetKey(window, m_keyMappings.keyExit);
    m_currKeyPresses.keyFps                = glfwGetKey(window, m_keyMappings.keyFps);
    m_currKeyPresses.keyTutorialContinue   = glfwGetKey(window, m_keyMappings.keyTutorialContinue);
    m_currKeyPresses.keyRelocateWrench     = glfwGetKey(window, m_keyMappings.keyRelocateWrench);
    m_currKeyPresses.keyRelocateFreezeTool = glfwGetKey(window, m_keyMappings.keyRelocateFreezeTool);
}
