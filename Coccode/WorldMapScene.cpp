#include "WorldMapScene.h"
#include "CoccodeActor.h"
#include "PlatformLevelScene.h"
#include "CoccodeGame.h"
#include "Window.h"
#include "Draw.h"
#include <cmath>

using namespace lordcambion;
using namespace draw;

// Posizioni dei nodi sulla mappa (pixel logici). Sentiero a serpentina.
static const float NODE_X[6] = { 190, 380, 570, 760, 950, 1130 };
static const float NODE_Y[6] = { 520, 400, 520, 400, 520, 380 };

WorldMapScene::WorldMapScene() : Scene(RectF(0, 0, 1280, 720), Point(1, 1))
{
    setBlocking(true);
    _sel = std::min(CoccodeGame::game()->progress.unlocked - 1,
                    int(CoccodeGame::game()->levels.size()) - 1);
    if (_sel < 0) _sel = 0;
}

void WorldMapScene::update(float dt)
{
    _time += dt;
    _enterAnim = std::min(1.0f, _enterAnim + dt * 2.2f);
}

static void enterLevel(int idx)
{
    CoccodeGame::game()->pushGameplayScene(new PlatformLevelScene(idx, "mulino", true));
}

void WorldMapScene::event(SDL_Event& evt)
{
    Scene::event(evt);
    auto& prog = CoccodeGame::game()->progress;
    int count = int(CoccodeGame::game()->levels.size());

    if (evt.type == SDL_KEYDOWN && !evt.key.repeat)
    {
        SDL_Keycode key = evt.key.keysym.sym;
        if (key == SDLK_ESCAPE) Game::instance()->popSceneLater();
        if ((key == SDLK_RIGHT || key == SDLK_d) && _sel + 1 < count && _sel + 1 < prog.unlocked) _sel++;
        if ((key == SDLK_LEFT || key == SDLK_a) && _sel > 0) _sel--;
        if (key == SDLK_RETURN || key == SDLK_SPACE) enterLevel(_sel);
    }
    if (evt.type == SDL_MOUSEBUTTONDOWN && evt.button.button == SDL_BUTTON_LEFT)
    {
        float mx, my;
        draw::mouseLogical(Game::instance()->window()->renderer(),
                                  evt.button.x, evt.button.y, &mx, &my);
        for (int i = 0; i < count && i < prog.unlocked; i++)
            if (std::hypot(mx - NODE_X[i], my - NODE_Y[i]) < 52)
            {
                if (_sel == i) enterLevel(i);
                else _sel = i;
            }
    }
}

void WorldMapScene::render()
{
    SDL_Renderer* r = Game::instance()->window()->renderer();
    auto& game = *CoccodeGame::game();
    float slide = (1.0f - easeOutCubic(_enterAnim)) * 60.0f;   // transizione entrata

    vGradient(r, 0, 0, 1280, 720, { 255, 214, 170, 255 }, SKY);
    circle(r, 150, 105, 48, YELLOW);
    // colline parallasse (due livelli, si muovono piano col tempo)
    float drift = std::sin(_time * 0.15f) * 12.0f;
    ellipse(r, 300 + drift, 560, 560, 220, { 150, 205, 120, 255 });
    ellipse(r, 1020 - drift, 580, 620, 240, { 125, 190, 105, 255 });
    vGradient(r, 0, 560, 1280, 160, GREEN, DGREEN);

    textCenter(r, 640, 46 - slide, "MAPPA DELLE UOVA RUBATE", DBROWN, 4);
    textCenter(r, 640, 96 - slide, "SCEGLI UN LIVELLO", PETROL, 2);

    // sentiero tra i nodi
    for (int i = 0; i + 1 < int(game.levels.size()); i++)
        for (int s = 0; s <= 20; s++)
        {
            float t = s / 20.0f;
            float x = NODE_X[i] + (NODE_X[i + 1] - NODE_X[i]) * t;
            float y = NODE_Y[i] + (NODE_Y[i + 1] - NODE_Y[i]) * t - std::sin(t * 3.14159f) * 26;
            circle(r, x, y + slide, 7, CREAM);
        }

    for (int i = 0; i < int(game.levels.size()); i++)
    {
        bool unlocked = i < game.progress.unlocked;
        bool done = game.progress.completed[i];
        float bob = (i == _sel) ? std::sin(_time * 4.0f) * 6.0f : 0.0f;
        float x = NODE_X[i], y = NODE_Y[i] + slide + bob;
        softShadow(r, x, NODE_Y[i] + 52 + slide, 34, 9);
        circle(r, x, y, 46, unlocked ? CREAM : GREY);
        circle(r, x, y, 38, unlocked ? (done ? YELLOW : ORANGE) : Col{ 120, 120, 125, 255 });
        if (done) egg(r, x, y, 22, true);
        else if (unlocked) textCenter(r, x, y - 14, std::to_string(i + 1), WHITE, 4);
        else textCenter(r, x, y - 10, "?", WHITE, 3);
        if (i == _sel)
        {
            // anello di selezione pulsante
            float rad = 56 + std::sin(_time * 5.0f) * 4.0f;
            for (int a = 0; a < 40; a++)
            {
                float ang = a / 40.0f * 6.28318f;
                circle(r, x + std::cos(ang) * rad, y + std::sin(ang) * rad, 4, PETROL);
            }
            coccode_actor::State actor;
            actor.time = _time;
            actor.walk = _time * 8.0f;
            actor.run = 0.45f;
            coccode_actor::drawCoccode(r, x, y - 38, coccode_actor::COCCODE_H, actor);
        }
        textCenter(r, x, NODE_Y[i] + 66 + slide, game.levels[i].world, DBROWN, 2);
    }

    // pannello livello selezionato
    auto& lv = game.levels[_sel];
    roundedRect(r, 340, 618, 600, 76, 18, { 40, 28, 20, 185 });
    textCenter(r, 640, 632, lv.name, CREAM, 3);
    textCenter(r, 640, 664, lv.chain, YELLOW, 2);
}
