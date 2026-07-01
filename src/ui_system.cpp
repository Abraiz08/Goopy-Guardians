
#include "components.hpp"
#include "ui_system.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include "modules/module.hpp"
#include <entt/entt.hpp>
#include "macros.hpp"

const float INTERNAL_WIDTH  = 640.0f;
const float INTERNAL_HEIGHT = 360.0f;

const char* WaveTextMap[WaveState_Reward + 1] = {"Tutorial", "New Round", "Prep", "Combat", "Reward"};

void UISystem::highlightEntity(entt::entity e)
{
    // set the rest to not visible
    for (auto entity: registry.view<HighlightBox>())
    {
        registry.patch<HighlightBox>(entity, [](HighlightBox& hb) { hb.visible = false; });
    }

    // set looking at entity to visible
    if (e != entt::null && registry.any_of<HighlightBox>(e))
    {
        registry.patch<HighlightBox>(e, [](HighlightBox& hb) { hb.visible = true; });
    }
    for (auto entity: registry.view<Highlight>())
    {
        if (registry.any_of<HighlightBox>(entity))
        {
            registry.patch<HighlightBox>(entity, [](HighlightBox& hb) { hb.visible = true; });
        }
        else
        {
            DEBUG_PRINTLN("This entity doesn't have a highlight box");
        }
    }
}

entt::entity UISystem::createUIElement(const UIElementParams& params)
{
    entt::entity e = registry.create();
    registry.emplace<Position>(e, params.pos.x, params.pos.y);
    registry.emplace<TextRenderer>(
        e,
        TextRenderer{
            .text      = "",
            .fontScale = params.fontScale,
            .color     = glm::vec4(1.f, 1.f, 1.f, 1.f),
            .startPos  = params.textOffset
        }
    );
    registry.emplace<IsUI>(e);
    registry.emplace<RenderLayer<RenderLayer_UI>>(e);
    if (params.spriteName != "")
        registry.emplace<SpriteRenderer>(e, params.spriteName, true, glm::vec3(params.scale, 1.0f));
    return e;
}

void UISystem::createUI()
{
    entt::entity hud = createUIElement({.pos = glm::vec2(320.0f, 17.0f), .spriteName = "hud"});

    // mineral count
    mineralCounter = createUIElement({.pos = glm::vec2(380.0f, 25.0f)});
    // wave bar
    waveBar = createUIElement(
        {.pos        = glm::vec2(200.0f, 34.5f),
         .spriteName = "green_pixel",
         .scale      = glm::vec2(maxWaveBarLength, 5.0f),
         .textOffset = glm::vec2(0.0f, -10.0f),
         .fontScale  = 6.0f}
    );
    // wave time
    waveTime = createUIElement({.pos = glm::vec2(310.0f, 25.0f)});
    // health bar
    healthBar = createUIElement(
        {.pos        = glm::vec2(226.0f, 9.0f),
         .spriteName = "green_pixel",
         .scale      = glm::vec2(maxHealthBarLength, 10.0f),
         .textOffset = glm::vec2(-25.0f, -3.0f)}
    );
    hiveLevel = createUIElement({.pos = glm::vec2(425.0f, 5.0f)});
    // info box
    infoBox = createUIElement(
        {.pos        = glm::vec2(INTERNAL_WIDTH - 85.0f, INTERNAL_HEIGHT - 50.0f),
         .spriteName = "info_box",
         .textOffset = glm::vec2(-60.0f, -25.0f),
         .fontScale  = 6.0f}
    );
    // fps
    fps = createUIElement({.pos = glm::vec2(15.f, INTERNAL_HEIGHT - 20.0f)});
    registry.emplace<Tag<Tag_FPS>>(fps);

    // goop bar
    glm::vec2    goopBarPos(15.0f, 25.0f);
    entt::entity goopBarUI = createUIElement({
        .pos        = goopBarPos + glm::vec2(55.0f, -5.5f),
        .spriteName = "goop_bar",
    });

    goopBar = createUIElement(
        {.pos        = goopBarPos,
         .spriteName = "green_pixel",
         .scale      = glm::vec2(maxGoopBarLength * 0.5, 5.0f),
         .textOffset = glm::vec2(0.0f, 10.0f)}
    );

    // player text
    for (entt::entity e: registry.view<Player>())
    {
        registry.emplace<TextRenderer>(
            e, TextRenderer{"", 10.0f, glm::vec4(1.f, 1.f, 1.f, 1.f), glm::vec2(-10.0f, -20.0f), 0.0, false}
        );
    }

    createPauseMenuUI();
}

void UISystem::createPauseMenuUI()
{
    float startY        = 120.0f;
    float buttonSpacing = 50.0f;
    float buttonX       = 320.0f;
    float buttonWidth   = 300.0f;
    float buttonHeight  = 150.0f;

    entt::entity pauseKey =
        createUIElement({.pos = glm::vec2(INTERNAL_WIDTH - 40.f, 20.0f), .spriteName = "pause_key"});

    for (int i = 0; i < pauseButtons.size(); i++)
    {
        pauseButtonEntities[i] = registry.create();
        registry.emplace<IsUI>(pauseButtonEntities[i]);
        registry.emplace<RenderLayer<RenderLayer_UI>>(pauseButtonEntities[i]);
        float y = startY + buttonSpacing * i;

        registry.emplace<Position>(pauseButtonEntities[i], buttonX, y);

        registry.emplace<SpriteRenderer>(
            pauseButtonEntities[i],
            SpriteRenderer{
                .spriteName = "single_player_button",
                .visible    = false,
                .scale      = glm::vec3(1.5, 1.5, 1.0f),
                .opacity    = 0.5f
            }
        );
        registry.emplace<TextRenderer>(
            pauseButtonEntities[i],
            TextRenderer{
                .text      = pauseButtons[i].text,
                .fontScale = 8.0f,
                .color     = glm::vec4(1.0f),
                .startPos  = pauseButtons[i].startPos,
                .visible   = false
            }
        );

        registry.emplace<Button>(pauseButtonEntities[i], Button{pauseButtons[i].action});
    }
    pause = registry.create();
    registry.emplace<IsUI>(pause);
    registry.emplace<SpriteRenderer>(pause, SpriteRenderer{"pause_menu", false});
    registry.emplace<Position>(pause, 320.0f, 180.f);
    registry.emplace<RenderLayer<RenderLayer_UI>>(pause);
}

void UISystem::update(float dt)
{
    // Update wave bar
    const Wave&       wave = registry.get<Wave>(registry.view<Wave>().front());
    std::stringstream ssWave{};
    ssWave << "Wave: " << wave.round << ": " << WaveTextMap[wave.state];
    registry.patch<TextRenderer>(waveBar, [&ssWave](TextRenderer& tr) { tr.text = ssWave.str(); });
    std::stringstream ssWaveTime;

    if (wave.state == WaveState_Prep)
    {
        int seconds = int(DefaultWavePrepTime.count() - wave.prepTimer.count());
        ssWaveTime << "0:" << (seconds < 10 ? "0" : "") << seconds;
    }
    else
    {
        ssWaveTime << "0:00";
    }
    registry.patch<TextRenderer>(waveTime, [&ssWaveTime](TextRenderer& tr) { tr.text = ssWaveTime.str(); });

    float waveRatio = 0.0f;

    // If a boss is present, drive wave progress from boss damage dealt (inverse of health)
    // As boss takes damage, the bar fills up (0% health = 100% progress)
    auto bossView = registry.view<Tag<Tag_Enemy_Boss>, Health>();
    if (!(bossView.begin() == bossView.end()))
    {
        const auto  bossEntity = bossView.front();
        const auto& bossHealth = bossView.get<Health>(bossEntity);
        if (bossHealth.max > 0)
        {
            // Invert ratio: full health = 0% progress, no health = 100% progress
            waveRatio = std::clamp(
                1.0f - (static_cast<float>(bossHealth.current) / static_cast<float>(bossHealth.max)), 0.0f, 1.0f
            );
        }
    }
    else if (wave.enemiesSpawned > 0) // normal round
    {
        // Original:
        waveRatio = static_cast<float>(wave.enemiesKilled) / static_cast<float>(wave.enemiesSpawned);
    }

    glm::vec3 waveBarScale(waveRatio * maxWaveBarLength, 5.0f, 1.0f);
    registry.patch<SpriteRenderer>(waveBar, [&waveBarScale](SpriteRenderer& sr) { sr.scale = waveBarScale; });

    // Update Goop bar
    GameInfo const&   gi = registry.get<GameInfo>(registry.view<GameInfo>().front());
    std::stringstream ssGoop{};
    ssGoop << "Goop: " << std::to_string(gi.goopActive) << " / " << std::to_string(gi.goopCapacity);
    registry.patch<TextRenderer>(goopBar, [&ssGoop](TextRenderer& tr) { tr.text = ssGoop.str(); });
    float     goopUsageRatio = static_cast<float>(gi.goopActive) / static_cast<float>(gi.goopCapacity);
    glm::vec3 goopBarScale(goopUsageRatio * maxGoopBarLength, 5.0f, 1.0f);

    // tints red if goop is over limit
    registry.patch<SpriteRenderer>(
        goopBar,
        [&goopUsageRatio, &goopBarScale](SpriteRenderer& sr)
        {
            sr.scale = goopBarScale;
            sr.tint  = goopUsageRatio > 1.0f ? glm::vec4(1.0f, 0.0f, 0.0f, 1.0f) : glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
        }
    );

    // Update health bar
    const Health& health = registry.get<Health>(registry.view<Hive>().front());
    const Hive&   hive   = registry.get<Hive>(registry.view<Hive>().front());
    registry.patch<TextRenderer>(
        healthBar,
        [&health](TextRenderer& tr)
        { tr.text = std::to_string(static_cast<int>(health.current / (health.max * 0.01))) + "%"; }
    );
    float     healthRatio = std::clamp(static_cast<float>(health.current) / static_cast<float>(health.max), 0.0f, 1.0f);
    glm::vec3 healthBarScale(healthRatio * maxHealthBarLength, 10.0f, 1.0f);
    registry.patch<SpriteRenderer>(healthBar, [&healthBarScale](SpriteRenderer& sr) { sr.scale = healthBarScale; });
    registry.patch<TextRenderer>(
        hiveLevel, [&hive, gi](TextRenderer& tr) { tr.text = "Lvl: " + std::to_string(int(gi.goopCapacity / 100)); }
    );

    // update mineral count
    const int mineralCount = registry.get<GameInfo>(registry.view<GameInfo>().front()).mineralCount;
    registry.patch<TextRenderer>(
        mineralCounter, [mineralCount](TextRenderer& tr) { tr.text = std::to_string(mineralCount); }
    );

    // player text
    const entt::entity playerEntity = registry.view<Player>().front();
    TextRenderer&      tr           = registry.get<TextRenderer>(playerEntity);
    // timer that hides backpack count after two seconds
    if (tr.visible)
    {
        registry.patch<TextRenderer>(playerEntity, [dt](TextRenderer& tr) { tr.timer += dt; });
        if (tr.timer > 2)
        {
            registry.patch<TextRenderer>(
                playerEntity,
                [dt](TextRenderer& tr)
                {
                    tr.visible = false;
                    tr.timer   = 0.0f;
                }
            );
        }
    }

    // update info box
    const auto& player = registry.get<Player>(registry.view<Player>().front());
    const auto& item   = player.lookingAt != entt::null ? player.lookingAt : player.heldItem;

    std::string newInfo = "";
    registry.patch<SpriteRenderer>(infoBox, [](SpriteRenderer& tr) { tr.visible = false; });
    if (item != entt::null)
    {
        if (registry.any_of<Tower>(item))
        {
            std::stringstream ssTower{};
            Health const&     hp = registry.get<Health>(item);
            Tower const&      t  = registry.get<Tower>(item);
            ssTower
                << "Tower ("
                << t.currentModule->getModuleName()
                << "): "
                << hp.current
                << "/"
                << hp.max
                << std::endl
                << "@e_key@: Toggle on ("
                << Module::getGoopCostOn(registry, item)
                << ") / Off (0)"
                << std::endl
                << "@q_key@: Destroy";
            newInfo = ssTower.str();
        }
        else
        {
            const auto& itemInfo = registry.get<Interactable>(item);
            newInfo              = itemInfo.interactableText;
        }

        registry.patch<TextRenderer>(infoBox, [&newInfo](TextRenderer& tr) { tr.text = newInfo; });
        registry.patch<SpriteRenderer>(infoBox, [](SpriteRenderer& tr) { tr.visible = true; });
    }
    registry.patch<TextRenderer>(infoBox, [&newInfo](TextRenderer& tr) { tr.text = newInfo; });

    // update fps - only update twice per second when visible
    fpsUpdateTimer += dt;
    const TextRenderer& fpsRenderer = registry.get<TextRenderer>(fps);
    if (fpsRenderer.visible && fpsUpdateTimer >= 0.25f)
    {
        registry.patch<TextRenderer>(fps, [dt](TextRenderer& tr) { tr.text = std::to_string(int(1 / dt)) + " fps"; });
        fpsUpdateTimer = 0.0f;
    }

    if (health.current <= 0)
    {
        auto gameEntity = registry.view<GameInfo>().front();
        if (!registry.any_of<GameEnd>(gameEntity))
        {
            registry.emplace<GameEnd>(gameEntity, "GAME OVER", glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), true);
        }
    }

    // win game if level 10 is reached
    if (int(gi.goopCapacity / 100) >= 10)
    {
        auto gameEntity = registry.view<GameInfo>().front();
        if (!registry.any_of<GameEnd>(gameEntity))
        {
            registry.emplace<GameEnd>(gameEntity, "YOU WIN!", glm::vec4(155.0f / 255.0f, 1.0f, 0.0f, 1.0f), true);
        }
    }

    // highlight
    highlightEntity(player.lookingAt);

    // highlight selected button
    for (int i = 0; i < pauseButtonEntities.size(); i++)
    {
        if (i == selected)
        {
            registry.patch<SpriteRenderer>(
                pauseButtonEntities[selected], [](SpriteRenderer& sr) { sr.opacity = 1.0f; }
            );
        }
        else
        {
            registry.patch<SpriteRenderer>(pauseButtonEntities[i], [](SpriteRenderer& sr) { sr.opacity = 0.5f; });
        }
    }
}

void UISystem::updateInfoBox(std::string_view text)
{
    registry.patch<TextRenderer>(infoBox, [text](TextRenderer& tr) { tr.text = text; });
}

void UISystem::displayGameEnd()
{
    entt::entity e    = registry.view<GameEnd>().front();
    GameEnd      ge   = registry.get<GameEnd>(e);
    entt::entity over = registry.create();
    registry.emplace<IsUI>(over);
    registry.emplace<TextRenderer>(over, TextRenderer{ge.text, 48.f, ge.color});
    registry.emplace<Position>(over, 200.0f, 150.f);
    registry.emplace<RenderLayer<RenderLayer_UI>>(over);

    entt::entity over2 = registry.create();
    registry.emplace<IsUI>(over2);
    registry.emplace<TextRenderer>(
        over2, TextRenderer{"Press any key to continue", 24.f, glm::vec4(1.f, 1.f, 1.f, 1.f)}
    );
    registry.emplace<Position>(over2, 150.0f, 220.f);
    registry.emplace<RenderLayer<RenderLayer_UI>>(over2);
}

void UISystem::displayPauseMenu()
{
    registry.patch<SpriteRenderer>(pause, [](SpriteRenderer& sr) { sr.visible = true; });
    for (int i = 0; i < pauseButtonEntities.size(); i++)
    {
        registry.patch<SpriteRenderer>(pauseButtonEntities[i], [](SpriteRenderer& sr) { sr.visible = true; });
        registry.patch<TextRenderer>(pauseButtonEntities[i], [](TextRenderer& tr) { tr.visible = true; });
    }
}

void UISystem::hidePauseMenu()
{
    registry.ctx().erase<GamePaused>();
    registry.patch<SpriteRenderer>(pause, [](SpriteRenderer& sr) { sr.visible = false; });
    for (int i = 0; i < pauseButtonEntities.size(); i++)
    {
        registry.patch<SpriteRenderer>(pauseButtonEntities[i], [](SpriteRenderer& sr) { sr.visible = false; });
        registry.patch<TextRenderer>(pauseButtonEntities[i], [](TextRenderer& tr) { tr.visible = false; });
    }
}

void UISystem::handleSelection()
{
    MenuSelection ms = pauseButtons[selected].action;
    switch (ms)
    {
        case MenuSelection::None:
        case MenuSelection::Multiplayer:
        case MenuSelection::Singleplayer:
        case MenuSelection::Tutorials:
        case MenuSelection::Resume:
            hidePauseMenu();
            break;
        case MenuSelection::MainMenu:
            registry.ctx().emplace<ReturnToMenu>();
            hidePauseMenu();
            break;
        case MenuSelection::Quit:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            exit(0);
            break;
    }
}
