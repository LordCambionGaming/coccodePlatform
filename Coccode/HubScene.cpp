#include "HubScene.h"
#include "CoccodeActor.h"
#include "WorldMapScene.h"
#include "CoccodeGame.h"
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
        { 104, 356, 272, 50 },     // impronta base pollaio
        { 486, 366, 18, 40 },      // tronco albero sinistra
        { 1036, 366, 18, 40 },     // tronco albero destra
        { 832, 366, 48, 36 },      // pozzo
        { 606, 612, 52, 30 },      // cassa
        { 672, 612, 40, 28 },      // barile
        { 258, 580, 80, 28 },      // abbeveratoio
        { 30, 656, 1048, 44 },     // staccionata fino al varco
        { 1166, 656, 108, 44 },    // staccionata dopo il varco
    };
    // Scene Object senza hitbox: fieno, nido, lampioni,
    // cartello, fiori, ciuffi e decorazioni piccole.
    // Hitbox diverse: Coccode vero 34x50, pollo piccolo
    // 28x40. I piedi restano il riferimento comune.
    bool hits(float px, float feetY, bool animal)
    {
        const float halfW = animal ? 14.0f : 17.0f;
        const float height = animal ? 40.0f : 50.0f;
        const float left = px - halfW, right = px + halfW;
        const float top = feetY - height, bottom = feetY;
        for (const Box& b : COLLIDERS)
            if (right > b.x && left < b.x + b.w &&
                bottom > b.y && top < b.y + b.h)
                return true;
        return false;
    }
    float playerHeight(bool animal) { return animal ? 40.0f : 50.0f; }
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
    _time += dt;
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
        Game::instance()->pushScene(new WorldMapScene());
        _py = 600.0f;
        return;
    }
    for (auto& n : _npcs)
    {
        const float oldX = n.x;
        n.x = n.homeX + std::sin(_time * 0.45f + n.phase) * 34.0f;
        n.y = n.homeY + std::cos(_time * 0.32f + n.phase) * 10.0f;
        if (std::fabs(n.x - oldX) > 0.01f)
            n.dir = n.x > oldX ? 1 : -1;
    }
    // Cane: da Coccode vero abbaia e segue a distanza; da
    // pollo lo ignora e torna a gironzolare.
    const float dogDist = std::hypot(_px - _dogX, _py + 52 - _dogY);
    _dogBarking = !_animal && dogDist < 230.0f;
    float tx = _dogTx, ty = _dogTy, speed = 55.0f;
    if (_dogBarking && dogDist > 95.0f)
    {
        tx = _px; ty = _py + 52; speed = 135.0f;
    }
    const float dx = tx - _dogX, dy = ty - _dogY;
    const float dl = std::hypot(dx, dy);
    if (dl > 8.0f)
    {
        _dogX += dx / dl * speed * dt;
        _dogY += dy / dl * speed * dt;
        if (dx != 0) _dogDir = dx > 0 ? 1 : -1;
    }
    else if (!_dogBarking)
    {
        _dogTx = 880.0f + float(int(_time * 7) % 240);
        _dogTy = 500.0f + float(int(_time * 11) % 110);
    }
    const float oldCatX = _catX, oldDuckX = _duckX;
    _catX = 430.0f + std::sin(_time * 0.35f) * 55.0f;
    _catY = 580.0f + std::cos(_time * 0.28f) * 12.0f;
    _duckX = 660.0f + std::sin(_time * 0.5f + 2.0f) * 45.0f;
    _duckY = 430.0f + std::cos(_time * 0.4f) * 18.0f;
    if (std::fabs(_catX - oldCatX) > 0.01f) _catDir = _catX > oldCatX ? 1 : -1;
    if (std::fabs(_duckX - oldDuckX) > 0.01f) _duckDir = _duckX > oldDuckX ? 1 : -1;
}
void HubScene::event(SDL_Event& evt)
{
    Scene::event(evt);
    if (evt.type != SDL_KEYDOWN || evt.key.repeat) return;
    SDL_Keycode key = evt.key.keysym.sym;
    if (_talkNpc >= 0)
    {
        if (key == SDLK_e || key == SDLK_ESCAPE || key == SDLK_RETURN) _talkNpc = -1;
        return;
    }
    if (key == SDLK_c) _collidersVisible = !_collidersVisible;
    if (key == SDLK_e)
    {
        // Parla con l'animale piu' vicino davanti a Coccode:
        // il cane non ruba piu' la priorita' agli NPC.
        const float feet = _py + 52.0f;
        int bestNpc = -1;
        float bestDist = 105.0f;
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
void HubScene::render()
{
    SDL_Renderer* r = Game::instance()->window()->renderer();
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
    for (float y = 340; y < 720; y += 64)
        for (float x = 0; x < 1280; x += 64)
            spr(r, "bg_4", x, y, 64, 64);
    for (float y = 404; y < 700; y += 64)
        spr(r, "bg_11", 560, y, 128, 64);
    for (float x = 620; x < 1160; x += 64)
        spr(r, "bg_11", x, 500, 64, 64);
    // Pollaio/stalla un unico sprite: tetto continuo, niente
    // triangoli separati. Collider = corpo disegnato.
    spr(r, "bg_7", 70, 185, 340, 220);
    // Dettagli sprite con hitbox dove serve.
    spr(r, "bg_5", 390, 170, 210, 235);
    spr(r, "bg_5", 940, 170, 210, 235);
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
    for (int i = 0; i < 14; i++)
        spr(r, "village_12", float((i * 173) % 1220),
            400.0f + float((i * 97) % 260), 44, 44);
    // Staccionata completa con pali di fine e varco in basso:
    // scendendo dal varco si va alla mappa.
    for (float x = 30; x < 1078; x += 64)
        spr(r, "village_0", x, 636, 64, 64);
    spr(r, "village_15", 1046, 636, 64, 64);
    spr(r, "bg_11", 1090, 636, 108, 84);
    spr(r, "village_15", 1166, 636, 64, 64);
    spr(r, "village_0", 1210, 636, 64, 64);
    // Animali vivi: cane utile, gatto e anatra si muovono.
    spr(r, "object_1", _dogX - 42, _dogY - 8, 84, 21);
    coccode_actor::drawAnimal(r, _dogBarking || std::hypot(_dogTx - _dogX, _dogTy - _dogY) > 8.0f ? "dog_walk" : "dog_idle", _dogX, _dogY, 96,
                              _dogDir, _time, 0.84f);
    if (_dogBarking)
        textCenter(r, _dogX, _dogY - 112, "BAU BAU!", YELLOW, 2.4f);
    spr(r, "object_1", _catX - 38, _catY - 7, 76, 19);
    coccode_actor::drawAnimal(r, "cat_walk", _catX, _catY, 84, _catDir,
                              _time, 0.84f);
    spr(r, "object_1", _duckX - 30, _duckY - 6, 60, 15);
    coccode_actor::drawAnimal(r, "duck_walk", _duckX, _duckY, 62, _duckDir,
                              _time, 0.875f);
    for (auto& n : _npcs)
    {
        const float bob = std::sin(_time * 2.0f + n.x) * 3.0f;
        spr(r, "object_1", n.x - 38, n.y + 38, 76, 19);
        coccode_actor::drawAnimal(r, "chicken_walk", n.x, n.y + 44 + bob,
                                  78, n.dir, _time);
        if (std::hypot(_px - n.x, _py - n.y) < 82 && _talkNpc < 0 && std::hypot(_px - _dogX, _py + 50 - _dogY) > std::hypot(_px - n.x, _py - n.y))
            textCenter(r, n.x, n.y - 58, "E", YELLOW, 3);
    }
    spr(r, "object_1", _px - 36, _py + 46, 72, 18);
    coccode_actor::State actor;
    actor.time = _time; actor.walk = _walk; actor.dir = _dir;
    actor.run = _moving ? 0.55f : 0.0f; actor.animal = _animal;
    coccode_actor::drawCoccode(r, _px, _py + 52,
                               coccode_actor::HUB_COCCODE_H, actor,
                               coccode_actor::HUB_POLLO_H);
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
        const float hh = playerHeight(_animal);
        rectOutline(r, _px - hw, _py + 52 - hh, hw * 2, hh,
                    Col{ 0, 220, 255, 255 }, 5);
    }
    // HUD piccolo sprite: uovo + numero, niente barra nera.
    spr(r, "interior_14", 22, 18, 42, 42);
    text(r, 70, 30, "x " + std::to_string(CoccodeGame::game()->progress.eggs), DBROWN, 3);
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
}
