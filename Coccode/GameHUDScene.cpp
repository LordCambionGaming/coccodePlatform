#include "GameHUDScene.h"
#include "CoccodeGame.h"
#include "Draw.h"
#include "SpriteFactory.h"
#include "Sprite.h"
#include "Game.h"
#include "Window.h"
#include <algorithm>
#include <string>

using namespace lordcambion;

namespace
{
    constexpr draw::Col INK{73, 52, 38, 255};
    constexpr draw::Col CREAM{248, 232, 196, 255};
    constexpr draw::Col MATCH_PANEL{40, 30, 26, 255};
    constexpr draw::Col MATCH_EMPTY{100, 88, 80, 255};
    constexpr draw::Col MATCH_FILLED{232, 182, 108, 255};
    constexpr draw::Col MATCH_MARK{214, 62, 44, 255};

    Sprite* hudSprite(bool egg)
    {
        static Sprite* eggSprite = SpriteFactory::instance()->get("interior_14");
        static Sprite* featherSprite = SpriteFactory::instance()->get("interior_13");
        return egg ? eggSprite : featherSprite;
    }

    void sprite(SDL_Renderer* renderer, Sprite* image,
                float x, float y, float width, float height)
    {
        if (!image) return;
        image->render(renderer, RectF(x, y, width, height),
            [](const Vec2Df& p) { return p; }, Point(1, 1), 0.0f,
            SDL_FLIP_NONE);
    }
}

GameHUDScene::GameHUDScene()
    : Scene(RectF(0, 0, 1280, 720), Point(1, 1))
{
    setBlocking(false);
}

void GameHUDScene::render()
{
    const auto* game = CoccodeGame::game();
    if (!game || !game->hud.visible) return;
    SDL_Renderer* renderer = Game::instance()->window()->renderer();
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const auto& data = game->hud;

    sprite(renderer, hudSprite(true), 18, 14, 38, 38);
    draw::text(renderer, 60, 26, "x " + std::to_string(std::max(0, data.eggs)), INK, 2.4f);
    sprite(renderer, hudSprite(false), 115, 16, 34, 34);
    draw::text(renderer, 154, 26, "x " + std::to_string(std::max(0, data.feathers)), INK, 2.4f);
    draw::text(renderer, 214, 26, "PUNTI " + std::to_string(std::max(0, data.points)), INK, 2.0f);

    if (data.showMatchProgress)
    {
        draw::roundedRect(renderer, 14, 56, 148, 44, 10, MATCH_PANEL);
        constexpr float x[] = {36, 70, 104, 138};
        for (int i = 0; i < 4; ++i)
        {
            draw::line(renderer, x[i], 92, x[i] + 6, 66,
                data.matchesFound[i] ? MATCH_FILLED : MATCH_EMPTY, 6);
            if (data.matchesFound[i])
                draw::roundedRect(renderer, x[i], 60, 13, 13, 6, MATCH_MARK);
        }
    }

    if (!data.objective.empty())
    {
        const float width = draw::textWidth(data.objective, 1.6f) + 32.0f;
        draw::roundedRect(renderer, 640.0f - width * 0.5f, 14, width, 38, 10, CREAM);
        draw::textCenter(renderer, 640, 25, data.objective, INK, 1.6f);
    }
}
