#include "InventoryScene.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "Draw.h"
#include "Notebook/NotebookAssets.h"
#include "Notebook/NotebookScene.h"
#include "Window.h"

using namespace lordcambion;

namespace
{
    const draw::Col INK{ 73, 52, 38, 255 };
    const draw::Col CREAM{ 248, 232, 196, 255 };
    const draw::Col LEATHER{ 150, 90, 48, 255 };
    const draw::Col DARK_LEATHER{ 96, 56, 30, 255 };
    const draw::Col GOLD{ 240, 194, 86, 255 };
    const SDL_FRect CLOSE{ 530, 500, 220, 52 };
    constexpr int SLOTS = 4;

    SDL_FRect slot(int i) { return { 362.0f + i * 142.0f, 280, 130, 150 }; }

    bool hit(const SDL_FRect& r, float x, float y)
    {
        return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
    }
}

InventoryScene::InventoryScene()
    : Scene(RectF(0, 0, 1280, 720), Point(1, 1)),
      _notebookAssets(Game::instance()->window()->renderer())
{
    setBlocking(true);
}

void InventoryScene::close()
{
    _closing = true;
    Game::instance()->popSceneLater();
}

void InventoryScene::use(const std::string& item)
{
    if (item == NOTEBOOK_ITEM)
        Game::instance()->pushScene(new NotebookScene());
}

void InventoryScene::event(SDL_Event& evt)
{
    if (_closing) return;
    const auto& items = CoccodeGame::game()->backpack.items;
    const int count = std::min(int(items.size()), SLOTS);
    if (evt.type == SDL_MOUSEMOTION)
    {
        _mouseX = float(evt.motion.x);
        _mouseY = float(evt.motion.y);
    }
    else if (evt.type == SDL_MOUSEBUTTONDOWN && evt.button.button == SDL_BUTTON_LEFT)
    {
        const float x = float(evt.button.x), y = float(evt.button.y);
        if (hit(CLOSE, x, y)) close();
        else
            for (int i = 0; i < count; ++i)
                if (hit(slot(i), x, y))
                {
                    _selected = i;
                    use(items[i]);
                    return;
                }
    }
    else if (evt.type == SDL_KEYDOWN && !evt.key.repeat)
    {
        const SDL_Keycode k = evt.key.keysym.sym;
        if (k == SDLK_ESCAPE || k == SDLK_i) close();
        else if ((k == SDLK_LEFT || k == SDLK_a) && _selected > 0) --_selected;
        else if ((k == SDLK_RIGHT || k == SDLK_d) && _selected + 1 < count) ++_selected;
        else if ((k == SDLK_RETURN || k == SDLK_e) && _selected < count) use(items[_selected]);
    }
}

void InventoryScene::render()
{
    SDL_Renderer* r = Game::instance()->window()->renderer();
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    draw::rect(r, 0, 0, 1280, 720, { 24, 18, 14, 160 });
    draw::roundedRect(r, 330, 160, 620, 420, 34, DARK_LEATHER);
    draw::roundedRect(r, 340, 168, 600, 400, 28, LEATHER);
    draw::textCenter(r, 640, 198, "ZAINO", CREAM, 5.0f);
    draw::textCenter(r, 640, 248, "SCEGLI UN OGGETTO", GOLD, 1.8f);

    const auto& items = CoccodeGame::game()->backpack.items;
    for (int i = 0; i < SLOTS; ++i)
    {
        const SDL_FRect s = slot(i);
        const bool used = i < int(items.size());
        draw::roundedRect(r, s.x - 4, s.y - 4, s.w + 8, s.h + 8, 18,
                          used && (i == _selected || hit(s, _mouseX, _mouseY)) ? GOLD : DARK_LEATHER);
        draw::roundedRect(r, s.x, s.y, s.w, s.h, 15, used ? CREAM : draw::Col{ 190, 150, 105, 255 });
        if (!used || items[i] != NOTEBOOK_ITEM) continue;

        // Usa la stessa copertina PNG del taccuino: niente icone o libri disegnati via codice.
        const SDL_FRect cover{ s.x + 23, s.y + 10, s.w - 46, 108 };
        _notebookAssets.stretch(notebook::Art::Cover, cover);

        // La stessa sprite di Coccode presente sulla copertina del taccuino aperto.
        // Coordinate e dimensioni mantengono le proporzioni della copertina originale.
        coccode_actor::drawSprite(r, "coccode_cover",
                                  cover.x + cover.w * 0.79f,
                                  cover.y + cover.h * 0.71f,
                                  cover.w * (144.0f / 440.0f), 1, 0.0f);
        draw::textCenter(r, s.x + s.w * 0.5f, s.y + 128, "TACCUINO", INK, 1.8f);
    }

    draw::roundedRect(r, CLOSE.x, CLOSE.y, CLOSE.w, CLOSE.h, 14, CREAM);
    draw::textCenter(r, 640, CLOSE.y + 19, "CHIUDI (ESC)", INK, 2.0f);
}
