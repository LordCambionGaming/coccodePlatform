#include "ForestScene.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "Window.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <SDL_image.h>

using namespace lordcambion;
using draw::Col;

namespace
{
    const Col INK{ 24, 18, 14, 255 };
    const Col CREAM_T{ 248, 232, 196, 255 };
    constexpr float GATE_X = 156 * 40.0f;
}

ForestScene::ForestScene() : Scene(RectF(0, 0, 1280, 720), Point(1, 1))
{
    setBlocking(true);
    std::memset(_map, ' ', sizeof(_map));
    auto fill = [&](int c0, int c1, int r0, int r1, char ch) {
        for (int r = r0; r <= r1; r++)
            for (int c = c0; c <= c1; c++)
                _map[r][c] = ch;
    };
    auto ground = [&](int c0, int c1, int top) { fill(c0, c1, top, ROWS - 1, '#'); };
    auto log = [&](int c, int r, int w) { fill(c, c + w - 1, r, r, '='); };
    auto enemy = [&](int c, int r, int from, int to) {
        _enemies.push_back({ c * 40.0f, r * 40.0f, from * 40.0f, to * 40.0f, 70.0f });
    };

    // 1. Ingresso: si impara a saltare.
    ground(0, 17, 14);
    ground(21, 33, 14);
    ground(28, 33, 12);
    enemy(25, 14, 22, 27);
    // 2. Burrone con i tronchi.
    log(36, 12, 3); log(41, 10, 3); log(46, 12, 3);
    ground(51, 64, 14);
    enemy(57, 14, 53, 63);
    // 3. Tana bassa: ci passa solo il pollo.
    ground(65, 80, 14);
    fill(68, 76, 0, 12, '#');
    // 4. Spine e rami alti.
    ground(81, 108, 14);
    fill(85, 89, 13, 13, '^');
    log(84, 11, 3); log(89, 10, 2);
    fill(97, 101, 13, 13, '^');
    log(95, 11, 2); log(100, 10, 2); log(104, 12, 2);
    enemy(93, 14, 91, 96);
    // 5. La radura delle campane e il muro di radici.
    ground(112, 175, 14);
    log(118, 11, 3); log(124, 9, 3);
    log(140, 11, 3); log(146, 9, 3); log(151, 7, 3);
    enemy(132, 14, 128, 138);
    _bells = { { 125.5f * 40, 7.6f * 40, 1 },    // media
               { 133.0f * 40, 12.6f * 40, 2 },   // grande
               { 152.5f * 40, 5.6f * 40, 0 } };  // piccola
    // 6. Oltre le radici, verso il buio.
    ground(179, 188, 12);
    log(191, 10, 2); log(196, 9, 2);
    ground(200, 219, 14);
    enemy(183, 12, 180, 187);
    enemy(207, 14, 203, 211);

    _lanterns = { 53 * 40.0f, 114 * 40.0f, 160 * 40.0f };
}

bool ForestScene::solid(int c, int r) const
{
    if (c < 0 || c >= COLS) return true;
    if (r < 0 || r >= ROWS) return false;
    if (!_gateOpen && c == 156 && r < 14) return true;
    return _map[r][c] == '#';
}

bool ForestScene::blocked(float x, float feet, float w, float h) const
{
    for (int r = int(std::floor((feet - h) / T)); r <= int(std::floor((feet - 0.1f) / T)); r++)
        for (int c = int(std::floor((x - w / 2) / T)); c <= int(std::floor((x + w / 2) / T)); c++)
            if (solid(c, r)) return true;
    return false;
}

void ForestScene::damage(bool fell)
{
    _hurt = 1.2f;
    if (--_hearts <= 0 || fell)
    {
        if (_hearts <= 0) _hearts = 3;
        _x = _spawnX; _y = _spawnY; _vx = _vy = 0;
        toast("SI RIPARTE DALLA LANTERNA");
    }
    else
        _vy = -420.0f;
}

void ForestScene::interact()
{
    if (std::fabs(_x - 115 * 40.0f) < 60 && std::fabs(_y - 560) < 60)
    {
        toast("PRIMA LA VOCE SOTTILE, POI QUELLA GROSSA. L'ALTRA ASPETTA.");
        return;
    }
    if (_gateOpen) return;
    for (auto& b : _bells)
        if (std::fabs(_x - b.x) < 60 && std::fabs((_y - 30) - b.y) < 80)
        {
            b.swing = 1.0f;
            const int order[3] = { 0, 2, 1 }; // piccola, grande, media
            if (b.size != order[_bellStep])
            {
                _bellStep = 0;
                toast("STONATO... SI RICOMINCIA");
            }
            else if (++_bellStep == 3)
            {
                _gateOpen = true;
                toast("LE RADICI SI RITIRANO!");
            }
            else
                toast(b.size == 0 ? "DIN!" : b.size == 2 ? "DOOON!" : "DAN!");
            return;
        }
}

void ForestScene::event(SDL_Event& evt)
{
    Scene::event(evt);
    PauseMenu::Action action;
    if (_pause.handle(Game::instance()->window()->renderer(), evt, action))
    {
        if (action == PauseMenu::MAIN_MENU) // bosco, pollaio
            CoccodeGame::game()->popGameplaySceneLater(2);
        return;
    }
    if (evt.type != SDL_KEYDOWN || evt.key.repeat) return;
    const SDL_Keycode k = evt.key.keysym.sym;
    if (k == SDLK_ESCAPE) { _pause.open = true; _pause.sel = 0; }
    else if (k == SDLK_e) interact();
    else if (k == SDLK_j && !_animal && _peck <= 0.0f) _peck = 0.28f;
    else if (k == SDLK_t)
    {
        if (_animal && blocked(_x, _y, 30, 56))
            toast("QUI NON C'E' SPAZIO");
        else
            _animal = !_animal;
    }
}

void ForestScene::update(float dt)
{
    if (_pause.open) return;
    dt = std::min(dt, 0.033f);
    _time += dt;
    _toastTime = std::max(0.0f, _toastTime - dt);
    _hurt = std::max(0.0f, _hurt - dt);
    _peck = std::max(0.0f, _peck - dt);
    for (auto& b : _bells) b.swing = std::max(0.0f, b.swing - dt);
    if (_finished)
    {
        // Uovo preso: dissolvenza e ritorno al pollaio, di sera.
        _endT += dt;
        if (_endT > 3.0f && !_leaving)
        {
            _leaving = true;
            CoccodeGame::game()->progress.stage = 2;
            CoccodeGame::game()->popGameplaySceneLater();
        }
        return;
    }

    const Uint8* k = SDL_GetKeyboardState(nullptr);
    float move = 0;
    if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT]) move -= 1;
    if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) move += 1;
    const bool jump = k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP];
    if (move != 0) _dir = move > 0 ? 1 : -1;

    const float w = _animal ? 22.0f : 30.0f, h = _animal ? 32.0f : 56.0f;
    _vx = move * (_animal ? 170.0f : 260.0f);
    if (jump && !_jumpWasHeld && _grounded) _vy = _animal ? -520.0f : -660.0f;
    if (!jump && _vy < -220.0f) _vy = -220.0f; // salto corto
    _jumpWasHeld = jump;
    _vy = std::min(_vy + 1700.0f * dt, jump && !_animal ? 170.0f : 800.0f); // tenendo, plana

    if (!blocked(_x + _vx * dt, _y, w, h)) _x += _vx * dt;
    const float prevY = _y;
    float ny = _y + _vy * dt;
    _grounded = false;
    if (blocked(_x, ny, w, h))
    {
        if (_vy > 0) { ny = std::floor(ny / T) * T; _grounded = true; }
        else ny = _y;
        _vy = 0;
    }
    else if (_vy > 0) // i tronchi reggono solo da sopra
        for (int c = int((_x - w / 2) / T); c <= int((_x + w / 2) / T); c++)
        {
            const int r = int(ny / T);
            if (r >= 0 && r < ROWS && c >= 0 && c < COLS && _map[r][c] == '=' && prevY <= r * T + 0.5f)
            {
                ny = float(r * T); _vy = 0; _grounded = true;
            }
        }
    _y = ny;
    if (_grounded && move != 0) _walk += dt * 10.0f;

    for (auto& e : _enemies)
    {
        if (!e.alive) continue;
        e.x += e.v * dt;
        if (e.x < e.minX || e.x > e.maxX) { e.v = -e.v; e.x = std::clamp(e.x, e.minX, e.maxX); }
        // Beccata davanti a se'.
        if (_peck > 0.1f && std::fabs(e.x - (_x + _dir * 36)) < 34 && std::fabs(e.y - _y) < 50)
            e.alive = false;
        else if (std::fabs(e.x - _x) < 32 && std::fabs((e.y - 16) - (_y - h / 2)) < h / 2 + 12)
        {
            // Saltandoci sopra si rimbalza, come nei vecchi platform.
            if (_vy > 0 && prevY <= e.y - 20) { e.alive = false; _vy = jump ? -720.0f : -460.0f; }
            else if (_hurt <= 0) damage(false);
        }
    }

    const int cc = int(_x / T), cr = int((_y - 4) / T);
    if (cr >= 0 && cr < ROWS && cc >= 0 && cc < COLS && _map[cr][cc] == '^' && _hurt <= 0)
        damage(false);
    if (_y > ROWS * T + 80) damage(true);

    for (float lx : _lanterns)
        if (_grounded && std::fabs(_x - lx) < 30 && lx > _spawnX)
        {
            _spawnX = lx; _spawnY = _y; _hearts = 3;
            toast("LANTERNA ACCESA");
        }
    if (_x > 213.5f * T) _finished = true;
    _camX += (std::clamp(_x - 560.0f + _dir * 90.0f, 0.0f, float(COLS * T - 1280)) - _camX) *
             std::min(1.0f, dt * 6.0f);
}

void ForestScene::render()
{
    auto& hud = CoccodeGame::game()->hud;
    hud.eggs = CoccodeGame::game()->progress.eggs;
    hud.feathers = 0;
    hud.showFeathers = true;
    hud.objective = "RAGGIUNGI L UOVO DORATO";
    hud.showMatchProgress = false;
    hud.visible = !_pause.open;

    SDL_Renderer* r = Game::instance()->window()->renderer();
    const float cam = std::floor(_camX);
    // Piu' si va avanti, piu' il bosco si fa scuro.
    const float dark = std::clamp(_camX / (COLS * T - 1280.0f), 0.0f, 1.0f);
    auto mix = [&](int a, int b) { return Uint8(a + (b - a) * dark); };
    // Tramonto: dall'arancio al viola.
    draw::vGradient(r, 0, 0, 1280, 720, Col{ mix(122, 40), mix(92, 30), mix(150, 80), 255 },
                    Col{ 255, mix(170, 110), mix(96, 100), 255 });
    draw::circle(r, 1040, 190 + 190 * dark, 70, Col{ 255, 208, 96, 255 });
    for (int layer = 0; layer < 2; layer++)
    {
        const float par = layer ? 0.55f : 0.25f, gap = layer ? 230.0f : 170.0f;
        const Col leaf = layer ? Col{ mix(54, 20), mix(132, 52), mix(84, 60), 255 }
                               : Col{ mix(104, 34), mix(172, 62), mix(140, 84), 255 };
        for (int i = 0; i < 60; i++)
        {
            const float x = i * gap - cam * par, y = 250.0f + layer * 90 + (i * 53) % 70;
            if (x < -150 || x > 1430) continue;
            draw::rect(r, x - 12, y, 24, 720 - y, Col{ mix(92, 34), mix(70, 28), mix(62, 40), 255 });
            draw::circle(r, x, y, 76, leaf);
            draw::circle(r, x - 50, y + 36, 50, leaf);
            draw::circle(r, x + 52, y + 30, 54, leaf);
        }
    }

    const int c0 = std::max(0, int(cam / T)), c1 = std::min(COLS - 1, c0 + 33);
    for (int row = 0; row < ROWS; row++)
        for (int c = c0; c <= c1; c++)
        {
            const float x = c * T - cam, y = float(row * T);
            const char m = _map[row][c];
            if (m == '#')
            {
                draw::rect(r, x, y, T, T, Col{ 150, 102, 70, 255 });
                if (row == 0 || _map[row - 1][c] != '#')
                {
                    draw::rect(r, x, y, T, 16, Col{ 126, 211, 33, 255 });
                    draw::circle(r, x + 20, y + 14, 10, Col{ 126, 211, 33, 255 });
                    draw::rect(r, x, y, T, 4, INK);
                }
                if (c == 0 || _map[row][c - 1] != '#') draw::rect(r, x, y, 4, T, INK);
                if (c == COLS - 1 || _map[row][c + 1] != '#') draw::rect(r, x + T - 4, y, 4, T, INK);
                if (row + 1 < ROWS && _map[row + 1][c] != '#') draw::rect(r, x, y + T - 4, T, 4, INK);
            }
            else if (m == '=')
            {
                draw::rect(r, x, y, T, 18, INK);
                draw::rect(r, x, y + 3, T, 12, Col{ 188, 132, 76, 255 });
            }
            else if (m == '^')
                for (int s = 0; s < 2; s++)
                    for (int l = 0; l < 22; l += 2)
                        draw::rect(r, x + s * 20 + 10 - l * 0.4f, y + 18 + l, l * 0.8f + 2, 2,
                                   l < 5 ? INK : Col{ 210, 214, 222, 255 });
        }

    // Cespugli lungo il sentiero.
    for (float bx : { 300.0f, 1150.0f, 2250.0f, 3650.0f, 4750.0f, 5300.0f, 6500.0f, 8200.0f })
    {
        const float x = bx - cam;
        draw::circle(r, x - 22, 548, 22, INK); draw::circle(r, x + 22, 548, 22, INK); draw::circle(r, x, 536, 29, INK);
        draw::circle(r, x - 22, 548, 18, Col{ 58, 138, 70, 255 }); draw::circle(r, x + 22, 548, 18, Col{ 58, 138, 70, 255 });
        draw::circle(r, x, 536, 25, Col{ 78, 164, 78, 255 });
    }
    if (!_gateOpen)
        for (int i = 0; i < 3; i++)
            draw::rect(r, GATE_X - cam + i * 14, 0, 11, 14 * T, Col{ 96, 62, 40, 255 });

    for (float lx : _lanterns)
    {
        draw::rect(r, lx - cam - 3, 500, 6, 60, INK);
        draw::circle(r, lx - cam, 498, 14, INK);
        draw::circle(r, lx - cam, 498, 10, lx <= _spawnX ? Col{ 255, 214, 90, 255 } : Col{ 90, 90, 100, 255 });
    }
    // Cartello dell'enigma.
    draw::rect(r, 115 * T - cam - 4, 525, 8, 35, INK);
    draw::roundedRect(r, 115 * T - cam - 26, 500, 52, 32, 5, Col{ 170, 112, 62, 255 });
    for (const auto& b : _bells)
    {
        const float rad = b.size == 0 ? 12.0f : b.size == 1 ? 18.0f : 27.0f;
        const float x = b.x - cam + std::sin(_time * 30) * b.swing * 8;
        draw::rect(r, x - 2, b.y - rad - 16, 4, 16, INK);
        draw::circle(r, x, b.y, rad + 3, INK);
        draw::circle(r, x, b.y, rad, Col{ 240, 190, 60, 255 });
        draw::rect(r, x - rad - 3, b.y + rad * 0.5f, rad * 2 + 6, 6, INK);
    }
    for (const auto& e : _enemies)
        if (e.alive)
        {
            const float x = e.x - cam;
            draw::circle(r, x, e.y - 17, 19, INK);
            draw::circle(r, x, e.y - 17, 15, Col{ 168, 92, 168, 255 });
            const float face = e.v > 0 ? 7.0f : -7.0f;
            draw::circle(r, x + face, e.y - 20, 5, CREAM_T);
            draw::circle(r, x + face * 1.2f, e.y - 20, 2, INK);
        }

    if (!_finished)
    {
        const float ex = 214 * T - cam;
        draw::circle(r, ex, 540, 19, INK);
        draw::circle(r, ex, 540, 15, Col{ 255, 246, 220, 255 });
    }

    coccode_actor::State actor;
    actor.time = _time; actor.walk = _walk; actor.dir = _dir; actor.animal = _animal;
    actor.run = _vx != 0 && _grounded ? 0.8f : 0.0f;
    actor.air = _grounded ? 0.0f : 1.0f;
    actor.vy = -_vy / 100.0f;
    actor.glide = !_grounded && _vy > 0 && _jumpWasHeld ? 1.0f : 0.0f;
    if (_hurt <= 0 || int(_time * 14) % 2)
        coccode_actor::drawCoccode(r, _x - cam, _y, 48.0f, actor, 40.0f);
    if (_peck > 0.1f)
        draw::circle(r, _x - cam + _dir * 34, _y - 30, 9, CREAM_T);

    for (int i = 0; i < 3; i++)
        draw::circle(r, 34.0f + i * 34, 32, 12, i < _hearts ? Col{ 222, 70, 60, 255 } : Col{ 70, 50, 50, 255 });
    if (_toastTime > 0)
    {
        draw::roundedRect(r, 240, 70, 800, 46, 12, Col{ 24, 24, 28, 215 });
        draw::textCenter(r, 640, 85, _toast, CREAM_T, 1.7f);
    }
    if (_finished)
    {
        draw::rect(r, 0, 0, 1280, 720, Col{ 10, 8, 16, Uint8(std::min(255.0f, _endT * 100.0f)) });
        draw::textCenter(r, 640, 340, "UN ALTRO UOVO! SI TORNA AL POLLAIO...", CREAM_T, 2.6f);
    }
    _pause.render(r);
}
