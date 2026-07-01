#pragma once
#include "game.hpp"
#include "runtime.hpp"
#include "components.hpp"

class TutorialRuntime : public Runtime
{
protected:
    Game         mGame;
    entt::entity mTutorialEntity;
    bool         inTextMode;

    // is set and will always persist until space key pressed
    inline void setTutorialTextBox(std::string str, glm::vec2 pos, float fontSize = 8.f)
    {
        mGame.registry.emplace_or_replace<TextRenderer>(
            mTutorialEntity,
            std::move(
                TextRenderer{
                    .text      = str,
                    .fontScale = fontSize,
                    .color     = {1.f, 1.f, 1.f, 1.f},
                    .startPos  = {-90.f, -35.f},
                    .visible   = true
        }
            )
        );
        mGame.registry.emplace_or_replace<IsUI>(mTutorialEntity);
        mGame.registry.emplace_or_replace<RenderLayer<RenderLayer_UI>>(mTutorialEntity);
        // TODO: fix magic numbers -- maybe center-top of screen, or flush center
        mGame.registry.emplace_or_replace<Position>(
            mTutorialEntity,
            std::move(
                Position{
                    .pos = pos,
                }
            )
        );
        inTextMode = true;
    }

    inline bool checkTutorialContinued()
    {
        if (!inTextMode)
            return true;

        if (mGame.registry.get<Player>(mGame.registry.view<Player>().front()).tutorialNextPressed)
        {
            inTextMode = false;
            mGame.registry.remove<TextRenderer>(mTutorialEntity);
            mGame.registry.remove<IsUI>(mTutorialEntity);
            mGame.registry.remove<RenderLayer<RenderLayer_UI>>(mTutorialEntity);
            mGame.registry.remove<Position>(mTutorialEntity);
            return true;
        }

        return false;
    }

    inline void addKeyPrompt(entt::entity e, std::string key)
    {
        mGame.registry.patch<TextRenderer>(
            e,
            [key](TextRenderer& tr)
            {
                tr.text    = "@" + key + "@" + "\n^";
                tr.visible = true;
            }
        );
        mGame.registry.emplace<Highlight>(e);
    }

    inline void removeKeyPrompt(entt::entity e)
    {
        mGame.registry.patch<TextRenderer>(
            e,
            [](TextRenderer& tr)
            {
                tr.text    = "";
                tr.visible = false;
            }
        );
        mGame.registry.remove<Highlight>(e);
    }

public:
    TutorialRuntime(GLFWwindow* window, std::string mapName = "tutorial_map")
        : Runtime(window)
        , mGame(window, mapName)
        , inTextMode(false)
    {
    }

    virtual ~TutorialRuntime() = default;

    virtual void tick(double dt) override
    {
        [[unlikely]]
        if (mGame.registry.ctx().contains<ReturnToMenu>())
        {
            isDone = true;
        }

        // only update input system if in text mode to handle space and esc
        if (inTextMode)
            mGame.inputSystem.update(dt);
        else
            mGame.tick(dt);
    }

    virtual void render() override { mGame.render(); };

    virtual void init() override
    {
        mTutorialEntity = mGame.registry.create();
        mGame.registry.emplace<Tutorial>(mTutorialEntity);
        mGame.init();
        mGame.registry.emplace<SpriteRenderer>(mTutorialEntity, "tutorialBox", true);
    }
};
