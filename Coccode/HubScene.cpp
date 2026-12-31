#include "HubScene.h"
#include "CoccodeActor.h"
#include "ForestScene.h"
#include "PlatformLevelScene.h"
#include "CoccodeGame.h"
#include "PauseMenu.h"
#include "SaveGame.h"
#include <SDL_image.h>
#include <map>
#include "Window.h"
#include <algorithm>
#include <cmath>
using namespace lordcambion;
using namespace draw;
namespace
{
    void spr(SDL_Renderer* r, const std::string& id,
             float x, float y, float w, float h)
    {
        Sprite* s = coccode_actor::sprite(id);
        if (s) s->render(r, RectF(x, y, w, h),
                         [](const Vec2Df& p) { return p; },
                         Point(1, 1), 0.0f, SDL_FLIP_NONE);
    }
    // Collidable dell'hub: pollaio, alberi, pozzo, casse,
    // abbeveratoio e staccionata. Non ci si cammina attraverso.
    struct Box { float x, y, w, h; };
    // Ogni collider segue il rettangolo disegnato: niente
    // blocchi nel vuoto e niente oggetti solidi attraversabili.
    // Impronte a terra complete, non una linea ai piedi:
    // il rettangolo debug e' esattamente l'area che blocca.
    const Box COLLIDERS[] = {
        { 76, 300, 304, 104 },     // pollaio intero
        { 486, 300, 18, 106 },     // tronco albero sinistra
        { 1036, 300, 18, 106 },    // tronco albero destra
        { 824, 340, 64, 62 },      // pozzo
        { 605, 586, 56, 55 },      // cassa
        { 674, 588, 36, 49 },      // barile
        { 256, 578, 84, 28 },      // abbeveratoio
        { 0, 656, 1078, 44 },     // staccionata fino al varco
        { 1166, 656, 114, 44 },    // staccionata dopo il varco
    };
    // Scene Object senza hitbox: fieno, nido, lampioni,
    // cartello, fiori, ciuffi e decorazioni piccole.
    // Hitbox diverse: Coccode vero 34x50, pollo piccolo
    // 28x40. I piedi restano il riferimento comune.
    bool hits(float px, float feetY, bool animal)
    {
        // Visto dall'alto conta solo l'impronta dei piedi.
        const float halfW = animal ? 14.0f : 17.0f;
        const float height = 14.0f;
        const float left = px - halfW, right = px + halfW;
        const float top = feetY - height, bottom = feetY;
        for (const Box& b : COLLIDERS)
            if (right > b.x && left < b.x + b.w &&
                bottom > b.y && top < b.y + b.h)
                return true;
        return false;
    }
    void art(SDL_Renderer* r, const std::string& name, float cx, float bottom, int k = 2)
    {
        static std::map<std::string, SDL_Texture*> cache;
        SDL_Texture*& t = cache[name];
        if (!t) t = IMG_LoadTexture(r, ("assets/art/" + name + ".png").c_str());
        int w = 0, h = 0;
        if (!t || SDL_QueryTexture(t, nullptr, nullptr, &w, &h)) return;
        const SDL_Rect d{ int(cx) - w * k / 2, int(bottom) - h * k, w * k, h * k };
        SDL_RenderCopy(r, t, nullptr, &d);
    }
    void shadow(SDL_Renderer* r, float cx, float cy, float rx)
    {
        draw::ellipse(r, cx, cy, rx, rx * 0.22f, Col{ 30, 60, 20, 70 });
    }
}
HubScene::HubScene() : Scene(RectF(0, 0, 1280, 720), Point(1, 1))
{
    setBlocking(true);
    _npcs = {
        { 520, 380, -1, "chicken_idle", 16, "NONNA CHIOCCIA",
          { "QUALCUNO HA RUBATO LE UOVA DEL VILLAGGIO.", "IERI SERA NE HO CONTATE SEI, UNA PER UNA.", "STAMATTINA NEL POLLAIO NON CE N'ERA NEMMENO UNA." }, 520, 380, 0.0f },
        { 760, 520, 1, "chicken_idle", 16, "PINA",
          { "DUE UOVA SONO AL SICURO IN CASA.", "LE ALTRE SONO SPARITE NELLA NOTTE.", "SEGUI LE IMPRONTE, MA NON FIDARTI DEI CONTI." }, 760, 520, 2.1f },
        { 980, 470, -1, "chicken_idle", 16, "IL GALLO VECCHIO",
          { "HO VISTO UN'OMBRA ANDARE VERSO IL MULINO.", "SEMPRE UN PASSO AVANTI, MAI A COMBATTERE.", "USA LA TESTA, COCCODE." }, 980, 470, 4.2f },
    };
}
void HubScene::update(float dt)
{
    if (_pause.open) return;
    _time += dt;
    _doneT = std::max(0.0f, _doneT - dt);
    auto& progress = CoccodeGame::game()->progress;
    const int key = progress.stage * 100 + progress.eggs * 10 + int(progress.introSeen);
    if (key != _savedKey)
    {
        _savedKey = key;
        save_game::write(progress);
    }
    // Hub ripreso da un salvataggio: le galline sanno gia' del bosco.
    if (progress.stage == 1 && !_npcs.empty() && _introT >= 0.0f)
    {
        hintForest();
        _introT = -1.0f;
    }
    if (!progress.introSeen)
    {
        _introT += dt;
        _dogX = 600.0f; _dogY = 480.0f; _dogDir = -1;
        _dogBarking = _dogWalking = false;
        if (_introT > 17.0f)
        {
            progress.introSeen = true;
            _introT = 0.0f;
        }
        return;
    }
    if (progress.stage == 2)
    {
        updateCutscene(dt);
        return;
    }
    if (progress.delivering)
    {
        if (_deliverStep == 0)
        {
            _deliverStep = 1;
            _px = 700.0f; _py = 450.0f;
            _talkNpc = -1;
        }
        // Coccode torna da solo al nido fuori dal pollaio.
        const float tx = _deliverStep == 1 ? 560.0f : 386.0f;
        const float ty = _deliverStep == 1 ? 390.0f : 374.0f;
        const float dx = tx - _px, dy = ty - _py, dl = std::hypot(dx, dy);
        const float step = 90.0f * dt;
        _dir = dx > 0 ? 1 : -1;
        _moving = true;
        _walk += dt * 5.0f;
        if (dl > step)
        {
            _px += dx / dl * step;
            _py += dy / dl * step;
        }
        else if (_deliverStep == 1)
            _deliverStep = 2;
        else
        {
            progress.delivering = false;
            progress.eggs = std::max(progress.eggs, 1);
            progress.stage = 1;
            hintForest();
            _deliverStep = 0;
            _moving = false;
            _doneT = 5.0f;
        }
        return;
    }
    if (_talkNpc >= 0) return;
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    float vx = 0, vy = 0;
    if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT])  vx -= 1;
    if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) vx += 1;
    if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP])    vy -= 1;
    if (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN])  vy += 1;
    _moving = (vx != 0 || vy != 0);
    if (_moving)
    {
        const float len = std::hypot(vx, vy);
        const float nx = _px + vx / len * 190.0f * dt;
        const float ny = _py + vy / len * 190.0f * dt;
        const float feet = _py + 52.0f;
        if (!hits(nx, feet, _animal)) _px = nx;
        if (!hits(_px, ny + 52.0f, _animal)) _py = ny;
        if (vx != 0) _dir = vx > 0 ? 1 : -1;
        _walk += dt * 8.0f;
    }
    _px = std::clamp(_px, 70.0f, 1220.0f);
    _py = std::clamp(_py, 300.0f, 665.0f);
    // Alla mappa si va scendendo dal varco in basso nella
    // staccionata, senza click o E su un cartello.
    if (_px > 1098.0f && _px < 1156.0f && _py > 640.0f)
    {
        // Niente mappa: si riprende dal punto dell'avventura.
        const int stage = CoccodeGame::game()->progress.stage;
        if (stage == 0)
            Game::instance()->pushScene(new PlatformLevelScene(0));
        else if (stage == 1)
            Game::instance()->pushScene(new ForestScene());
        else
        {
            _py = 590.0f;
            _dogLine = "Di notte non si va da nessuna parte... (continua)";
            _talkNpc = 90;
        }
    }
    for (auto& n : _npcs)
    {
        // Avanti e indietro con una pausa agli estremi: cammina solo
        // quando si sposta davvero, altrimenti sta ferma.
        const float oldX = n.x;
        n.x = n.homeX + std::clamp(std::sin(_time * 0.45f + n.phase) * 1.8f, -1.0f, 1.0f) * 34.0f;
        n.walking = std::fabs(n.x - oldX) > 0.01f;
        if (n.walking)
            n.dir = n.x > oldX ? 1 : -1;
    }
    if (progress.stage >= 2) return;
    // Cane: da Coccode vero abbaia e lo segue, fermandosi vicino;
    // da pollo lo ignora e gironzola con delle pause.
    const float toPlayer = std::hypot(_px - _dogX, _py + 52 - _dogY);
    const bool wasBarking = _dogBarking;
    _dogBarking = !_animal && toPlayer < (wasBarking ? 260.0f : 230.0f);
    float tx = _dogTx, ty = _dogTy, speed = 55.0f;
    if (_dogBarking)
    {
        tx = _px; ty = _py + 52; speed = 135.0f;
        // Due soglie diverse: niente tremolio al limite.
        if (toPlayer > 130.0f) _dogWalking = true;
        if (toPlayer < 90.0f) _dogWalking = false;
        if (!_dogWalking && std::fabs(_px - _dogX) > 12.0f) _dogDir = _px > _dogX ? 1 : -1;
    }
    else
    {
        _dogPause -= dt;
        _dogWalking = _dogPause <= 0.0f;
    }
    if (_dogWalking)
    {
        const float dx = tx - _dogX, dy = ty - _dogY;
        const float dl = std::hypot(dx, dy);
        if (dl > 8.0f)
        {
            _dogX += dx / dl * speed * dt;
            _dogY += dy / dl * speed * dt;
            if (std::fabs(dx) > 6.0f) _dogDir = dx > 0 ? 1 : -1;
        }
        else if (!_dogBarking)
        {
            _dogPause = 2.5f;
            _dogWalking = false;
            _dogTx = 880.0f + float(int(_time * 37) % 240);
            _dogTy = 500.0f + float(int(_time * 53) % 110);
        }
    }
    const float oldCatX = _catX, oldDuckX = _duckX;
    _catX = 430.0f + std::sin(_time * 0.35f) * 55.0f;
    _catY = 580.0f + std::cos(_time * 0.28f) * 12.0f;
    _duckX = 660.0f + std::sin(_time * 0.5f + 2.0f) * 45.0f;
    _duckY = 430.0f + std::cos(_time * 0.4f) * 18.0f;
    if (std::fabs(_catX - oldCatX) > 0.01f) _catDir = _catX > oldCatX ? 1 : -1;
    if (std::fabs(_duckX - oldDuckX) > 0.01f) _duckDir = _duckX > oldDuckX ? 1 : -1;
}
bool HubScene::walkTo(float x, float y, float dt)
{
    const float dx = x - _px, dy = y - _py, dl = std::hypot(dx, dy), step = 100.0f * dt;
    _moving = dl > step;
    if (std::fabs(dx) > 1.0f) _dir = dx > 0 ? 1 : -1;
    if (_moving)
    {
        _px += dx / dl * step;
        _py += dy / dl * step;
        _walk += dt * 5.0f;
        return false;
    }
    _px = x; _py = y;
    return true;
}

// Sera: Coccode porta l'uovo, si accorge che ne manca un altro
// e va a svegliare il cane.
void HubScene::updateCutscene(float dt)
{
    if (_cut == 0)
    {
        _cut = 1; _line = 0; _talkNpc = -1; _animal = false;
        _px = 900.0f; _py = 470.0f;
        _dogX = 600.0f; _dogY = 480.0f; _dogDir = -1;
        _dogBarking = _dogWalking = false;
    }
    else if (_cut == 1 && walkTo(386.0f, 374.0f, dt))
    {
        CoccodeGame::game()->progress.eggs = 2;
        _cut = 2; _dir = -1;
    }
    else if (_cut == 3 && walkTo(528.0f, 428.0f, dt))
    {
        // Da pollo ci si capisce con gli animali.
        _cut = 4; _dir = 1; _animal = true;
    }
}

void HubScene::advanceCutscene()
{
    if (_cut == 2) { if (++_line == 2) _cut = 3; }
    else if (_cut == 4 && ++_line == 7)
    {
        CoccodeGame::game()->progress.stage = 3;
        _cut = 0; _animal = false;
    }
}

void HubScene::hintForest()
{
    for (auto& n : _npcs)
        n.lines = { "Un uovo e' tornato, ma ne mancano altri.",
                    "Prova nel bosco, prima che cali il sole." };
}

void HubScene::event(SDL_Event& evt)
{
    Scene::event(evt);
    PauseMenu::Action action;
    if (_pause.handle(Game::instance()->window()->renderer(), evt, action))
    {
        if (action == PauseMenu::MAIN_MENU) Game::instance()->popSceneLater();
        return;
    }
    const bool click = evt.type == SDL_MOUSEBUTTONDOWN && evt.button.button == SDL_BUTTON_LEFT;
    const bool key_ = evt.type == SDL_KEYDOWN && !evt.key.repeat;
    if (!CoccodeGame::game()->progress.introSeen)
    {
        const SDL_Keycode c = key_ ? evt.key.keysym.sym : 0;
        if (c == SDLK_ESCAPE) { _pause.open = true; _pause.sel = 0; }
        else if (c == SDLK_SPACE || c == SDLK_RETURN) _introT = 17.0f; // salta
        return;
    }
    if (CoccodeGame::game()->progress.stage == 2)
    {
        const SDL_Keycode c = key_ ? evt.key.keysym.sym : 0;
        if (c == SDLK_ESCAPE) { _pause.open = true; _pause.sel = 0; }
        else if (click || c == SDLK_e || c == SDLK_SPACE || c == SDLK_RETURN) advanceCutscene();
        return;
    }
    if (evt.type != SDL_KEYDOWN || evt.key.repeat) return;
    // Durante la consegna funziona solo Esc.
    if (CoccodeGame::game()->progress.delivering && evt.key.keysym.sym != SDLK_ESCAPE) return;
    SDL_Keycode key = evt.key.keysym.sym;
    if (_talkNpc >= 0)
    {
        if (key == SDLK_e || key == SDLK_ESCAPE || key == SDLK_RETURN) _talkNpc = -1;
        return;
    }
    if (key == SDLK_ESCAPE) { _pause.open = true; _pause.sel = 0; return; }
#ifdef DEBUG
    if (key == SDLK_c) _collidersVisible = !_collidersVisible;
#endif
    if (key == SDLK_e)
    {
        // Parla con l'animale piu' vicino davanti a Coccode:
        // il cane non ruba piu' la priorita' agli NPC.
        const float feet = _py + 52.0f;
        int bestNpc = -1;
        float bestDist = 105.0f;
        const bool night = CoccodeGame::game()->progress.stage >= 2;
        if (night) // dormono tutti: resta sveglio solo il cane
        {
            if (std::hypot(_px - _dogX, feet - _dogY) < 120.0f)
            {
                _dogLine = "Qui resto di guardia. A domattina.";
                _talkNpc = 90;
            }
            return;
        }
        for (int i = 0; i < int(_npcs.size()); i++)
        {
            const float d = std::hypot(_px - _npcs[i].x,
                                       feet - (_npcs[i].y + 44.0f));
            if (d < bestDist) { bestDist = d; bestNpc = i; }
        }
        const float dogDist = std::hypot(_px - _dogX, feet - _dogY);
        const float catDist = std::hypot(_px - _catX, feet - _catY);
        const float duckDist = std::hypot(_px - _duckX, feet - _duckY);
        if (dogDist < bestDist && dogDist <= catDist && dogDist <= duckDist)
        {
            _dogLine = _animal
                ? "BAU! (Da pollo ti capisco: l'ombra e' andata verso il mulino.)"
                : "BAU BAU! (Non sei un pollo normale!)";
            _talkNpc = 90;
        }
        else if (catDist < bestDist && catDist <= duckDist)
        {
            _dogLine = _animal ? "MIAO. (Le impronte girano intorno alla casa.)"
                               : "MIAO? (Tu non sei un pollo normale.)";
            _talkNpc = 91;
        }
        else if (duckDist < bestDist)
        {
            _dogLine = _animal ? "QUA. (Due uova sono rimaste in casa.)"
                               : "QUA QUA! (Non capisci le anatre.)";
            _talkNpc = 92;
        }
        else if (bestNpc >= 0)
            _talkNpc = bestNpc;
    }
    if (key == SDLK_t) _animal = !_animal;
}
// Il ladro: sempre e solo una sagoma, non si capisce chi sia.
void HubScene::renderThief(SDL_Renderer* r)
{
    const float t = _introT;
    if (t < 6.5f || t > 14.5f) return;
    float x = 385.0f, y = 436.0f;
    int frame;
    bool right = false;
    if (t < 8.0f) // arriva furtivo
    {
        x = 500.0f - (t - 6.5f) / 1.5f * 115.0f;
        frame = int(t * 6.0f) % 4;
    }
    else if (t < 10.4f) // due uova nel sacco
    {
        frame = 4 + int((t - 8.0f) / 0.3f) % 3;
    }
    else // scappa col sacco
    {
        x = 385.0f + (t - 10.4f) * 230.0f;
        y -= std::fabs(std::sin(t * 9.0f)) * 5.0f;
        frame = 7 + int(t * 10.0f) % 4;
        right = true;
    }
    static SDL_Texture* sheet = nullptr;
    if (!sheet) sheet = IMG_LoadTexture(r, "assets/art/ladro.png");
    const SDL_Rect src{ frame * 40, 0, 40, 36 };
    const SDL_Rect dst{ int(x) - 60, int(y) - 108, 120, 108 };
    SDL_RenderCopyEx(r, sheet, &src, &dst, 0.0, nullptr, right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
}

// Cielo notturno fermo sullo schermo: luna dipinta, stelle che
// ogni tanto si accendono, sfumano e ricompaiono altrove.
static void nightSky(SDL_Renderer* r, float time)
{
    static SDL_Texture* sky = nullptr;
    if (!sky) sky = IMG_LoadTexture(r, "assets/art/cielo_notte.png");
    SDL_RenderCopy(r, sky, nullptr, nullptr);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < 34; i++)
    {
        const float period = 3.0f + float(i * 37 % 50) / 10.0f;
        const float t = time / period + float(i * 61 % 100) / 100.0f;
        const int turn = int(t);
        const float phase = (t - turn) / 0.65f; // il resto del giro e' spenta
        if (phase >= 1.0f) continue;
        const unsigned h = (i * 2654435761u) ^ (turn * 2246822519u);
        const float x = float(h % 1280), y = float((h >> 11) % 330);
        if (std::hypot(x - 1085.0f, y - 108.0f) < 80.0f) continue;
        const float glow = std::pow(std::sin(phase * 3.14159f), 2.0f);
        SDL_SetRenderDrawColor(r, 255, 250, 228, Uint8(255 * glow));
        const SDL_FRect dot{ x - 1, y - 1, 3, 3 };
        SDL_RenderFillRectF(r, &dot);
        if (i % 5 == 0) // qualcuna brilla a croce
        {
            SDL_SetRenderDrawColor(r, 255, 250, 228, Uint8(120 * glow));
            SDL_RenderDrawLineF(r, x - 6, y, x + 6, y);
            SDL_RenderDrawLineF(r, x, y - 6, x, y + 6);
        }
    }
}

void HubScene::render()
{
    SDL_Renderer* r = Game::instance()->window()->renderer();
    const bool intro = !CoccodeGame::game()->progress.introSeen;
    if (!intro)
    {
        renderWorld(r);
        _pause.render(r);
        return;
    }
    // Si parte dal cielo stellato e si scende sul pollaio.
    const float p = std::clamp(_introT / 4.5f, 0.0f, 1.0f);
    const int down = int(240.0f * (1.0f - p * p * (3.0f - 2.0f * p)));
    nightSky(r, _time);
    renderWorld(r, down);
    const char* caption = _introT > 14.0f ? "QUELLA NOTTE, LE UOVA SPARIRONO..."
                          : _introT > 6.0f && _introT < 9.5f ? "FRUSH... FRUSH..." : "";
    if (*caption)
    {
        draw::rect(r, 0, 640, 1280, 80, Col{ 0, 0, 0, 200 });
        textCenter(r, 640, 668, caption, Col{ 248, 232, 196, 255 }, 2.6f);
    }
    text(r, 1040, 20, "SPAZIO SALTA", GREY, 1.6f);
    if (_introT > 15.8f)
        draw::rect(r, 0, 0, 1280, 720, Col{ 0, 0, 0, Uint8(std::min(255.0f, (_introT - 15.8f) * 220.0f)) });
    _pause.render(r);
}

// Nebbia che scorre piano: la stessa immagine ripetuta senza cuciture.
static void fog(SDL_Renderer* r, float time, float speed, int y, int h, Uint8 alpha)
{
    static SDL_Texture* mist = nullptr;
    if (!mist)
    {
        mist = IMG_LoadTexture(r, "assets/art/nebbia.png");
        SDL_SetTextureScaleMode(mist, SDL_ScaleModeLinear); // morbida
    }
    SDL_SetTextureAlphaMod(mist, alpha);
    const float w = 1024.0f;
    float x = std::fmod(time * speed, w);
    if (x > 0) x -= w;
    for (; x < 1280.0f; x += w)
    {
        // Pixel interi: posizioni frazionarie lasciano una riga tra le copie.
        const SDL_Rect d{ int(std::floor(x)), y, int(w), h };
        SDL_RenderCopy(r, mist, nullptr, &d);
    }
}

// Nebbia di terra: fitta verso l'orizzonte, il cielo resta libero e
// il primo piano limpido. Sopra, pochi filamenti lentissimi.
static void lowFog(SDL_Renderer* r, float time, int down)
{
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const float peak = 372.0f + down;
    for (int y = 180 + down; y < 640 + down && y < 720; y += 2)
    {
        const float d = (y - peak) / (y < peak ? 62.0f : 95.0f);
        const float breath = 1.0f + 0.04f * std::sin(time * 0.5f);
        SDL_SetRenderDrawColor(r, 112, 126, 164, Uint8(165.0f * breath * std::exp(-d * d)));
        const SDL_Rect row{ 0, y, 1280, 2 };
        SDL_RenderFillRect(r, &row);
    }
    for (int y = 560 + down; y < 720; y += 2) // banco sul varco
    {
        const float d = (y - 668.0f - down) / 52.0f;
        SDL_SetRenderDrawColor(r, 112, 126, 164, Uint8(125.0f * std::exp(-d * d)));
        const SDL_Rect row{ 0, y, 1280, 2 };
        SDL_RenderFillRect(r, &row);
    }
    fog(r, time + 30.0f, 6.0f, 600 + down, 130, 70);
    fog(r, time, 7.0f, 290 + down, 130, 75);
    fog(r, time + 90.0f, -5.0f, 350 + down, 160, 60);
}

// Tre lettere che si alternano zZz / ZzZ salendo un poco.
static void snore(SDL_Renderer* r, float x, float y, float time)
{
    const int beat = int(time * 2.5f);
    for (int i = 0; i < 3; i++)
    {
        const bool big = (i + beat) % 2 == 1;
        textCenter(r, x + (i - 1) * 20.0f,
                   y - i * 7.0f + std::sin(time * 3.0f - i * 0.9f) * 3.0f - (big ? 4.0f : 0.0f),
                   "Z", WHITE, big ? 2.8f : 1.7f);
    }
}

void HubScene::renderWorld(SDL_Renderer* r, int down)
{
    const bool intro = !CoccodeGame::game()->progress.introSeen;
    // Tutto sprite: cielo, sole, nuvole, colline, prato tile,
    // sentiero, pollaio tile, staccionata e dettagli village.
    // Parallasse sprite: montagne, colline, casette/recinti,
    // poi prato vero senza righe diagonali.
    const bool night = intro || CoccodeGame::game()->progress.stage >= 2;
    static SDL_Texture* layer = nullptr;
    if (night)
    {
        if (!layer)
        {
            layer = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 1280, 720);
            SDL_SetTextureBlendMode(layer, SDL_BLENDMODE_BLEND);
            SDL_SetTextureColorMod(layer, 118, 128, 185);
        }
        if (!intro) nightSky(r, _time);
        SDL_SetRenderTarget(r, layer);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
        SDL_RenderClear(r);
    }
    else
    {
        vGradient(r, 0, 0, 1280, 720, SKY, { 255, 224, 178, 255 });
        spr(r, "prop_0", 1060, 36, 120, 120);
        spr(r, "prop_1", 160, 54, 150, 80);
        spr(r, "prop_1", 700, 38, 180, 90);
    }
    static SDL_Texture* peaks = nullptr;
    if (!peaks) peaks = IMG_LoadTexture(r, "assets/fx/mountains.png");
    for (int i = 0; i < 2; i++)
    {
        const SDL_Rect d{ i * 1023, 80 + down * 7 / 20, 1024, 400 };
        SDL_RenderCopy(r, peaks, nullptr, &d);
    }
    static SDL_Texture* hills = nullptr;
    if (!hills) hills = IMG_LoadTexture(r, "assets/fx/hills.png");
    for (int i = 0; i < 2; i++)
    {
        const SDL_Rect d{ i * 1023, 170 + down * 13 / 20, 1024, 400 };
        SDL_RenderCopy(r, hills, nullptr, &d);
    }
    // Da qui in giu' tutto scende con la camera.
    const SDL_Rect ground{ 0, down, 1280, 720 };
    SDL_RenderSetViewport(r, &ground);
    // Prato a tinta piatta con il bordo nero, come il livello.
    draw::rect(r, 0, 336, 1280, 384, Col{ 24, 18, 14, 255 });
    draw::rect(r, 0, 340, 1280, 380, Col{ 126, 211, 33, 255 });
    for (int i = 0; i < 22; i++)
        art(r, "ciuffo", float((i * 241 + 40) % 1260), 380.0f + float((i * 89) % 330));
    const float way[9][2] = { { 244, 398 }, { 244, 406 }, { 300, 486 }, { 470, 524 }, { 700, 522 },
                              { 940, 538 }, { 1096, 590 }, { 1130, 670 }, { 1130, 780 } };
    auto trail = [&](float radius, Col color) {
        for (int i = 1; i < 7; i++)
            for (int k = 0; k <= 40; k++)
            {
                const float t = k / 40.0f, t2 = t * t, t3 = t2 * t;
                auto spline = [&](int a) { // Catmull-Rom
                    const float p0 = way[i - 1][a], p1 = way[i][a], p2 = way[i + 1][a], p3 = way[i + 2][a];
                    return 0.5f * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 +
                                   (3 * p1 - p0 - 3 * p2 + p3) * t3);
                };
                circle(r, spline(0), spline(1), radius, color);
            }
    };
    trail(37.0f, Col{ 150, 116, 72, 255 });   // bordo
    trail(32.0f, Col{ 214, 180, 120, 255 });  // terra battuta
    for (int i = 0; i < 46; i++)              // sassolini lungo il tratto piano
    {
        const float x = 330.0f + i * 16.0f;
        draw::rect(r, x, 508.0f + float((i * 37) % 34), 4, 3, Col{ 170, 136, 90, 255 });
    }
    art(r, "hub_pollaio", 228, 408);
    // Il nido parte vuoto: l'uovo compare dopo la consegna.
    if (CoccodeGame::game()->progress.eggs > 0 || (intro && _introT < 9.9f))
        spr(r, "interior_14", 306, 356, 40, 40);
    if (intro && _introT < 9.0f)
        spr(r, "interior_14", 330, 360, 40, 40);
    if (CoccodeGame::game()->progress.eggs > 1)
        spr(r, "interior_14", 330, 360, 40, 40);
    art(r, "hub_albero", 495, 408);
    art(r, "hub_albero", 1045, 408);
    spr(r, "village_7", 820, 330, 72, 72);
    spr(r, "village_8", 600, 578, 64, 64);
    spr(r, "village_9", 664, 584, 56, 56);
    spr(r, "village_4", 250, 552, 96, 56);
    spr(r, "village_3", 450, 610, 84, 56);
    spr(r, "village_5", 760, 620, 72, 48);
    spr(r, "village_14", 500, 430, 56, 56);
    spr(r, "village_6", 720, 350, 56, 56);
    spr(r, "village_6", 160, 470, 56, 56);
    spr(r, "village_11", 930, 600, 96, 56);
    spr(r, "village_10", 350, 588, 56, 56);
    spr(r, "village_10", 880, 436, 56, 56);
    // Staccionata completa con pali di fine e varco in basso:
    // scendendo dal varco si va alla mappa.
    for (float x = -34; x < 1040; x += 64)
        spr(r, "village_0", x, 636, 64, 64);
    spr(r, "village_15", 1046, 636, 64, 64);
    spr(r, "village_15", 1166, 636, 64, 64);
    spr(r, "village_0", 1214, 636, 64, 64);
    spr(r, "village_0", 1278, 636, 64, 64);
    // Animali vivi: cane utile, gatto e anatra si muovono.
    const bool dogAsleep = intro || (night && CoccodeGame::game()->progress.stage == 2 && _line < 3);
    shadow(r, _dogX, _dogY, 30);
    if (dogAsleep)
    {
        static SDL_Texture* lying = nullptr;
        if (!lying) lying = IMG_LoadTexture(r, "assets/art/cane_dorme.png");
        const SDL_Rect src{ (int(_time * 1.2f) % 2) * 32, 0, 32, 32 };
        // Stessa scala e stesso appoggio del cane in piedi.
        const SDL_Rect dst{ int(_dogX) - 48, int(_dogY) - 81, 96, 96 };
        SDL_RenderCopyEx(r, lying, &src, &dst, 0.0, nullptr,
                         _dogDir < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }
    else
        coccode_actor::drawAnimal(r, _dogWalking ? "dog_walk" : "dog_idle", _dogX, _dogY, 96,
                                  _dogDir, _time, 0.84f);
    if (_dogBarking)
        textCenter(r, _dogX, _dogY - 112, "BAU BAU!", YELLOW, 2.4f);
if (!night)
    {
    shadow(r, _catX, _catY, 26);
    coccode_actor::drawAnimal(r, "cat_walk", _catX, _catY, 84, _catDir,
                              _time, 0.84f);
    shadow(r, _duckX, _duckY, 20);
    coccode_actor::drawAnimal(r, "duck_walk", _duckX, _duckY, 62, _duckDir,
                              _time, 0.875f);
    for (auto& n : _npcs)
    {
        shadow(r, n.x, n.y + 44, 24);
        coccode_actor::drawAnimal(r, n.walking ? "chicken_walk" : "chicken_idle", n.x, n.y + 44,
                                  78, n.dir, _time);
        if (std::hypot(_px - n.x, _py - n.y) < 82 && _talkNpc < 0 && !CoccodeGame::game()->progress.delivering && std::hypot(_px - _dogX, _py + 50 - _dogY) > std::hypot(_px - n.x, _py - n.y))
            textCenter(r, n.x, n.y - 34, "E", YELLOW, 3);
    }
    }
    if (!intro) shadow(r, _px, _py + 52, 24);
    coccode_actor::State actor;
    actor.time = _time; actor.walk = _walk; actor.dir = _dir;
    actor.run = _moving ? 0.55f : 0.0f; actor.animal = _animal;
    if (CoccodeGame::game()->progress.delivering) actor.time = _time * 0.5f; // passo lento
    if (!intro) coccode_actor::drawCoccode(r, _px, _py + 52,
                               coccode_actor::HUB_COCCODE_H, actor,
                               coccode_actor::HUB_POLLO_H);
    renderThief(r); // prima dei cespugli: passa dietro
    const float thiefX = !intro || _introT < 6.5f || _introT > 14.5f ? -999.0f
                       : _introT < 8.0f ? 500.0f - (_introT - 6.5f) / 1.5f * 115.0f
                       : _introT < 10.4f ? 385.0f : 385.0f + (_introT - 10.4f) * 230.0f;
    const float bushes[6][2] = { { 455, 446 }, { 590, 446 }, { 760, 448 }, { 930, 446 }, { 1150, 448 }, { 45, 450 } };
    for (const auto& b : bushes)
    {
        const bool near = std::fabs(thiefX - b[0]) < 70.0f;
        art(r, "cespuglio", b[0] + (near ? std::sin(_time * 30.0f) * 3.0f : 0.0f), b[1], 4);
    }
    if (night)
    {
        SDL_SetRenderTarget(r, nullptr);
        const SDL_Rect where{ 0, down, 1280, 720 };
        SDL_RenderCopy(r, layer, nullptr, nullptr);
        lowFog(r, _time, down);
        // Le scritte sopra il mondo scendono insieme a lui.
        SDL_RenderSetViewport(r, &where);
        snore(r, 228, 180, _time);
        if (dogAsleep)
            snore(r, _dogX + 30, _dogY - 50, _time + 0.4f);
    }
    SDL_RenderSetViewport(r, nullptr);
    if (_collidersVisible)
    {
        for (const Box& b : COLLIDERS)
        {
            rectOutline(r, b.x, b.y, b.w, b.h,
                        Col{ 255, 235, 0, 255 }, 6);
            rectOutline(r, b.x + 8, b.y + 8, b.w - 16, b.h - 16,
                        Col{ 255, 235, 0, 255 }, 2);
        }
        // Hitbox vera di Coccode, attorno al corpo visibile.
        const float hw = _animal ? 14.0f : 17.0f;
        const float hh = 14.0f;
        rectOutline(r, _px - hw, _py + 52 - hh, hw * 2, hh,
                    Col{ 0, 220, 255, 255 }, 5);
    }
    if (intro) return;
    // HUD piccolo sprite: uovo + numero, niente barra nera.
    spr(r, "interior_14", 22, 18, 42, 42);
    text(r, 70, 30, "x " + std::to_string(CoccodeGame::game()->progress.eggs), DBROWN, 3);
    if (CoccodeGame::game()->progress.stage == 2 && (_cut == 2 || _cut == 4))
    {
        static const char* nest[2][2] = {
            { "COCCODE", "Ecco, l'uovo e' al suo posto." },
            { "COCCODE", "Un momento... ne manca un altro! Era qui poco fa." } };
        static const char* dog[7][2] = {
            { "COCCODE", "Ehi! Svegliati!" },
            { "COCCODE", "Svegliati, dai!" },
            { "IL CANE", "Zzz... uff... che succede?" },
            { "COCCODE", "Guarda che manca un uovo!" },
            { "IL CANE", "Cosa?! Mi ero appisolato solo un attimo..." },
            { "IL CANE", "Chiunque sia stato, non puo' essere lontano." },
            { "COCCODE", "Domattina si riparte." } };
        const char* const* line = _cut == 2 ? nest[_line] : dog[_line];
        roundedRect(r, 190, 540, 900, 140, 22, Col{ 255, 250, 238, 245 });
        text(r, 230, 562, line[0], PETROL, 3);
        text(r, 230, 610, line[1], DARK, 2);
        text(r, 930, 646, "E AVANTI", GREY, 2);
    }
    if (_talkNpc >= 0)
    {
        roundedRect(r, 190, 500, 900, 180, 22, Col{ 255, 250, 238, 245 });
        if (_talkNpc >= 90)
        {
            text(r, 230, 526, _talkNpc == 90 ? "IL CANE" : (_talkNpc == 91 ? "IL GATTO" : "L'ANATRA"), PETROL, 3);
            text(r, 230, 576, _dogLine, DARK, 2);
        }
        else
        {
            auto& n = _npcs[_talkNpc];
            text(r, 230, 526, n.name, PETROL, 3);
            float y = 576;
            for (auto& lineText : n.lines) { text(r, 230, y, lineText, DARK, 2); y += 30; }
        }
        text(r, 950, 640, "E CHIUDI", GREY, 2);
    }
    if (CoccodeGame::game()->progress.delivering)
        spr(r, "interior_14", _px - 16, _py - 36, 32, 32);
    if (_doneT > 0.0f)
    {
        roundedRect(r, 340, 90, 600, 60, 14, Col{ 248, 232, 196, 245 });
        textCenter(r, 640, 110, "UOVO NEL NIDO! SENTI LE GALLINE", DBROWN, 2.4f);
    }
}
