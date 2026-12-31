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
        { 30, 656, 1048, 44 },     // staccionata fino al varco
        { 1166, 656, 108, 44 },    // staccionata dopo il varco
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
        y -= std::fabs(std::sin(t * 9.0f)) * 14.0f;
        frame = 7 + int(t * 10.0f) % 4;
        right = true;
    }
    static SDL_Texture* sheet = nullptr;
    if (!sheet) sheet = IMG_LoadTexture(r, "assets/art/ladro.png");
    const SDL_Rect src{ frame * 40, 0, 40, 36 };
    const SDL_Rect dst{ int(x) - 60, int(y) - 108, 120, 108 };
    SDL_RenderCopyEx(r, sheet, &src, &dst, 0.0, nullptr, right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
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
    const int down = int(560.0f * (1.0f - p * p * (3.0f - 2.0f * p)));
    draw::rect(r, 0, 0, 1280, 720, Col{ 14, 16, 48, 255 });
    for (int i = 0; i < 90; i++)
        circle(r, float((i * 233) % 1280), float((i * 97) % 640), i % 7 ? 1.5f : 3.0f, Col{ 255, 250, 220, 255 });
    const SDL_Rect view{ 0, down, 1280, 720 };
    SDL_RenderSetViewport(r, &view);
    renderWorld(r);
    SDL_RenderSetViewport(r, nullptr);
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

void HubScene::renderWorld(SDL_Renderer* r)
{
    const bool intro = !CoccodeGame::game()->progress.introSeen;
    // Tutto sprite: cielo, sole, nuvole, colline, prato tile,
    // sentiero, pollaio tile, staccionata e dettagli village.
    // Parallasse sprite: montagne, colline, casette/recinti,
    // poi prato vero senza righe diagonali.
    vGradient(r, 0, 0, 1280, 720, SKY, { 255, 224, 178, 255 });
    spr(r, "prop_0", 1060, 36, 120, 120);
    spr(r, "prop_1", 160, 54, 150, 80);
    spr(r, "prop_1", 700, 38, 180, 90);
    for (int i = 0; i < 5; i++)
        spr(r, "bg_0", i * 300 - 70 - _px * 0.02f, 118, 340, 340);
    for (int i = 0; i < 5; i++)
        spr(r, "bg_1", i * 300 - 120 - _px * 0.05f, 268, 340, 340);
    for (int i = 0; i < 6; i++)
        spr(r, "bg_2", i * 240 - 50 - _px * 0.09f, 386, 260, 260);
    // Prato a tinta piatta con il bordo nero, come il livello.
    draw::rect(r, 0, 336, 1280, 384, Col{ 24, 18, 14, 255 });
    draw::rect(r, 0, 340, 1280, 380, Col{ 126, 211, 33, 255 });
    for (int i = 0; i < 22; i++)
        art(r, "ciuffo", float((i * 241 + 40) % 1260), 380.0f + float((i * 89) % 330));
    const Col path{ 232, 204, 146, 255 };
    roundedRect(r, 560, 404, 128, 340, 28, path);
    roundedRect(r, 620, 500, 560, 64, 28, path);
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
    spr(r, "village_10", 350, 520, 56, 56);
    spr(r, "village_10", 880, 470, 56, 56);
    // Staccionata completa con pali di fine e varco in basso:
    // scendendo dal varco si va alla mappa.
    for (float x = 30; x < 1078; x += 64)
        spr(r, "village_0", x, 636, 64, 64);
    spr(r, "village_15", 1046, 636, 64, 64);
    roundedRect(r, 1096, 640, 92, 100, 20, path);
    spr(r, "village_15", 1166, 636, 64, 64);
    spr(r, "village_0", 1210, 636, 64, 64);
    // Animali vivi: cane utile, gatto e anatra si muovono.
    const bool night = intro || CoccodeGame::game()->progress.stage >= 2;
    const bool dogAsleep = intro || (night && CoccodeGame::game()->progress.stage == 2 && _line < 3);
    shadow(r, _dogX, _dogY, 30);
    coccode_actor::drawAnimal(r, _dogWalking ? "dog_walk" : "dog_idle", _dogX, _dogY, 96,
                              _dogDir, dogAsleep ? 0.0f : _time, 0.84f);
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
    renderThief(r);
    // Cespugli: il ladro ci passa in mezzo.
    const float rustle = intro && _introT > 6.0f && _introT < 14.0f ? std::sin(_time * 30.0f) * 3.0f : 0.0f;
    const float bushes[6][2] = { { 455, 446 }, { 590, 440 }, { 760, 448 }, { 930, 438 }, { 1150, 446 }, { 45, 450 } };
    for (int i = 0; i < 6; i++)
        art(r, "cespuglio", bushes[i][0] + (i < 5 ? rustle : 0.0f), bushes[i][1], 3);
    if (night)
    {
        draw::rect(r, 0, 0, 1280, 720, Col{ 18, 22, 72, 135 });
        for (int i = 0; i < 40; i++)
            circle(r, float((i * 233) % 1280), float(20 + (i * 97) % 190), 2, Col{ 255, 250, 220, 255 });
        draw::circle(r, 1120, 96, 46, Col{ 240, 240, 215, 255 });
        textCenter(r, 228, 170, "Z z z", WHITE, 2.4f);
        if (dogAsleep)
            textCenter(r, _dogX + 30, _dogY - 96 + std::sin(_time * 2.0f) * 4.0f, "Z z z", WHITE, 2.4f);
    }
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
