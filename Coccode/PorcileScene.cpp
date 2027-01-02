#include "PorcileScene.h"
#include "Physics/PlatformDebugDraw.h"
#include "PuzzleUI.h"
#include "Controllers/PlatformController.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "Window.h"
#include <SDL_image.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <vector>

using namespace lordcambion;
using namespace draw;
namespace pp = pig_puzzle;

namespace
{
    Col colorFromHex(const std::string& value)
    {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    }

    constexpr int T = 32;                // tile 16x16 disegnato x2
    constexpr float PHYSICS_PPM = PlatformController::PIXELS_PER_METER;
    constexpr float WORLD_HEIGHT = 720.0f;
    constexpr float GROUND_DEPTH = 900.0f;

    struct FormSpec
    {
        float halfH;
        float radius;
        float centerOffset;
    };
    // Stesse capsule del Mulino. Il suo zoom 1.6 con 40 px/m
    // equivale ai 64 px/m usati dal Porcile.
    constexpr FormSpec COCCODE_FORM = { 0.36f, 0.17f, 0.19f };
    constexpr FormSpec POLLO_FORM = { 0.24f, 0.13f, 0.11f };

    FormSpec formSpec(bool animal)
    {
        return animal ? POLLO_FORM : COCCODE_FORM;
    }

    // Livello a scorrimento, y verso il basso. Salite di mezzo
    // tile per tile, cosi' i tile combaciano.
    enum Spot { SIGN, SETOLA, BRUNILDE, PIPPO, LINE, PUDDLE, CARROTS, HAY, TROUGH, CRATE, PENGATE, SPOTS };

    // Tutto quello che si vede e' un'immagine: qui stanno le texture.
    SDL_Texture* texture(SDL_Renderer* r, const std::string& name)
    {
        static std::map<std::string, SDL_Texture*> cache;
        SDL_Texture*& t = cache[name];
        if (!t) t = IMG_LoadTexture(r, ("assets/" + name + ".png").c_str());
        return t;
    }

    void image(SDL_Renderer* r, const std::string& name, float x, float y, float w, float h,
               double angle = 0.0, bool flip = false)
    {
        const SDL_FRect d{ x, y, w, h };
        if (SDL_Texture* t = texture(r, name))
            SDL_RenderCopyExF(r, t, nullptr, &d, angle, nullptr,
                              flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }

    // Sprite ingrandita k volte, centrata in cx e appoggiata a bottom.
    void art(SDL_Renderer* r, const std::string& name, float cx, float bottom,
             float scale = 2.0f, double angle = 0.0, bool flip = false)
    {
        int w = 0, h = 0;
        SDL_Texture* t = texture(r, "art/" + name);
        if (t && !SDL_QueryTexture(t, nullptr, nullptr, &w, &h))
            image(r, "art/" + name, std::floor(cx) - w * scale * 0.5f,
                  bottom - h * scale, float(w) * scale, float(h) * scale, angle, flip);
    }

    // Riempie un rettangolo ripetendo un tile 16x16.
    void tiles(SDL_Renderer* r, const std::string& name, float x, float y,
               int cols, int rows, float size)
    {
        for (int i = 0; i < cols; i++)
            for (int j = 0; j < rows; j++)
                image(r, "art/porcile/" + name, x + i * size, y + j * size, size, size);
    }

    // Riquadro a nove tasselli: angoli fissi, lati e centro stirati.
    void panel(SDL_Renderer* r, const std::string& name, float x, float y, float w, float h)
    {
        SDL_Texture* t = texture(r, "art/porcile/" + name);
        if (!t) return;
        const int sx[4] = { 0, 8, 16, 24 };
        const float dx[4] = { x, x + 16, x + w - 16, x + w }, dy[4] = { y, y + 16, y + h - 16, y + h };
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++)
            {
                const SDL_Rect src{ sx[i], sx[j], 8, 8 };
                const SDL_FRect dst{ dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j] };
                SDL_RenderCopyF(r, t, &src, &dst);
            }
    }

    void beast(SDL_Renderer* r, const std::string& id, const std::string& shadowAsset,
               float x, float feet, float size, int dir, float time, float opacity,
               float shadowOffsetX, float shadowOffsetY, float shadowWidth, float shadowHeight)
    {
        if (!shadowAsset.empty())
            image(r, shadowAsset, x + size * shadowOffsetX, feet + size * shadowOffsetY,
                  size * shadowWidth, size * shadowHeight);
        coccode_actor::drawAnimal(r, id, x, feet, size, dir, time, opacity);
    }

    // Staccionata in qualsiasi direzione: traverse ripetute e ruotate.
    void fence(SDL_Renderer* r, const std::string& asset,
               float x1, float y1, float x2, float y2,
               float spacing, float thickness, float offsetY)
    {
        const float len = std::hypot(x2 - x1, y2 - y1);
        const double angle = std::atan2(y2 - y1, x2 - x1) * 180.0 / 3.14159265;
        const int n = std::max(1, int(len / std::max(1.0f, spacing) + 0.5f));
        for (int i = 0; i < n; i++)
        {
            const float f = (i + 0.5f) / n;
            image(r, asset, x1 + (x2 - x1) * f - len / n / 2 - 1,
                  y1 + (y2 - y1) * f - offsetY, len / n + 2, thickness, angle);
        }
    }

    bool inside(float x, float y, const SDL_FRect& b)
    {
        return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h;
    }

    int interactionIndex(const std::string& id)
    {
        if (id == "SIGN") return SIGN;
        if (id == "SETOLA") return SETOLA;
        if (id == "BRUNILDE") return BRUNILDE;
        if (id == "PIPPO") return PIPPO;
        if (id == "LINE") return LINE;
        if (id == "PUDDLE") return PUDDLE;
        if (id == "CARROTS") return CARROTS;
        if (id == "HAY") return HAY;
        if (id == "TROUGH") return TROUGH;
        if (id == "CRATE") return CRATE;
        if (id == "PENGATE") return PENGATE;
        return -1;
    }


    // Layout e asset dei controlli dell'enigma provengono dal JSON.
}

PorcileScene::PorcileScene()
    : Scene(RectF(0, 0, 1280, 720), Point(1, 1)),
      _levelData(LevelData::loadById("porcile"))
{
    _x = _levelData.spawnX;
    _y = _levelData.spawnFeetY;

    buildPhysics();
    createPlayerBody(_x, _y, { 0.0f, 0.0f });

    setBlocking(true);
    for (const auto& object : _levelData.objects)
        if (object.id == "scene_intro_dialogue")
        {
            say(object.dialogueTitle, object.dialogueLine1, object.dialogueLine2);
            break;
        }
}

PorcileScene::~PorcileScene() = default;

void PorcileScene::buildPhysics()
{
    // Il terreno segue gli stessi punti di superficie del JSON.
    // Ogni tratto diventa un solido Box2D sotto la superficie;
    // i segmenti condividono esattamente i vertici: nessuna sovrapposizione
    // che possa creare piccoli gradini/pareti invisibili ai cambi di pendenza.
    for (std::size_t i = 1; i < _levelData.ground.size(); ++i)
    {
        const auto& a = _levelData.ground[i - 1];
        const auto& b = _levelData.ground[i];
        const float dx = b[0] - a[0];
        if (dx <= 0.0f)
            continue;
        const float x1 = a[0];
        const float x2 = b[0];
        const float y1 = a[1];
        const float y2 = b[1];
        _physics.addStaticPolygon({
            { x1 / PHYSICS_PPM, (WORLD_HEIGHT - GROUND_DEPTH) / PHYSICS_PPM },
            { x2 / PHYSICS_PPM, (WORLD_HEIGHT - GROUND_DEPTH) / PHYSICS_PPM },
            { x2 / PHYSICS_PPM, (WORLD_HEIGHT - y2) / PHYSICS_PPM },
            { x1 / PHYSICS_PPM, (WORLD_HEIGHT - y1) / PHYSICS_PPM }
        });
    }

    // Le piattaforme del Porcile sono oggetti JSON: il bordo
    // superiore e' la superficie di appoggio, altezza e larghezza
    // provengono dall'oggetto grafico.
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || object.type != "platform" ||
            !object.visible || object.width <= 0.0f)
            continue;
        _physics.addOneWayPlatform(
            object.x / PHYSICS_PPM,
            (object.x + object.width) / PHYSICS_PPM,
            (WORLD_HEIGHT - object.y) / PHYSICS_PPM);
    }

    // Limiti laterali fisici del livello.
    constexpr float WALL_HALF_WIDTH = 8.0f;
    const float top = -100.0f;
    const float bottom = GROUND_DEPTH;
    for (const float x : { 0.0f, _levelData.length })
    {
        _physics.addStaticPolygon({
            { (x - WALL_HALF_WIDTH) / PHYSICS_PPM, (WORLD_HEIGHT - bottom) / PHYSICS_PPM },
            { (x + WALL_HALF_WIDTH) / PHYSICS_PPM, (WORLD_HEIGHT - bottom) / PHYSICS_PPM },
            { (x + WALL_HALF_WIDTH) / PHYSICS_PPM, (WORLD_HEIGHT - top) / PHYSICS_PPM },
            { (x - WALL_HALF_WIDTH) / PHYSICS_PPM, (WORLD_HEIGHT - top) / PHYSICS_PPM }
        });
    }
}

void PorcileScene::createPlayerBody(float feetX, float feetY, PlatformPhysics::Vec2 velocity)
{
    const FormSpec form = formSpec(_animal);
    _physics.createPlayer(
        { feetX / PHYSICS_PPM, (WORLD_HEIGHT - feetY) / PHYSICS_PPM },
        { form.halfH, form.radius, form.centerOffset }, velocity);
}

void PorcileScene::transformPlayer()
{
    if (!_physics.hasPlayer())
        return;

    const FormSpec oldForm = formSpec(_animal);
    const PlatformPhysics::Vec2 position = _physics.playerPosition();
    const PlatformPhysics::Vec2 velocity = _physics.playerVelocity();
    const float feetX = position.x * PHYSICS_PPM;
    const float feetY = WORLD_HEIGHT -
        (position.y - oldForm.halfH) * PHYSICS_PPM;

    _physics.destroyPlayer();
    _animal = !_animal;
    if (_animal)
        _gliding = false;
    createPlayerBody(feetX, feetY, velocity);
    _x = feetX;
    _y = feetY;
    _vx = velocity.x * PHYSICS_PPM;
    _vy = -velocity.y * PHYSICS_PPM;
}

void PorcileScene::say(const std::string& name, const std::string& a, const std::string& b)
{
    _name = name; _line1 = a; _line2 = b;
}

float PorcileScene::groundY(float x) const
{
    const auto& points = _levelData.ground;
    for (std::size_t i = 1; i < points.size(); ++i)
        if (x <= points[i][0])
        {
            const float span = points[i][0] - points[i - 1][0];
            return points[i - 1][1] + (points[i][1] - points[i - 1][1]) * (x - points[i - 1][0]) / span;
        }
    return points.back()[1];
}

float PorcileScene::penOriginX() const
{
    return _levelData.penViewport[0];
}

float PorcileScene::penOriginY() const
{
    return _levelData.penViewport[1];
}

float PorcileScene::penWidth() const
{
    return _levelData.penViewport[2];
}

float PorcileScene::penHeight() const
{
    return _levelData.penViewport[3];
}


int PorcileScene::nearest() const
{
    int best = -1;
    float bestDistance = 1.0e9f;
    for (const auto& object : _levelData.objects)
    {
        // I trigger sono logica di gioco: la loro attivazione non dipende
        // dalla visibilita' del relativo elemento grafico.
        if (object.type != "interaction")
            continue;

        const int index = interactionIndex(object.interaction);
        if (index < 0) continue;

        const float dx = std::fabs(_x - object.x);
        const float dy = std::fabs(_y - object.y);
        const float range = object.interactionRange > 0.0f
            ? object.interactionRange : 70.0f;
        const float verticalRange = object.interactionVerticalRange > 0.0f
            ? object.interactionVerticalRange : 40.0f;
        if (dx >= range || dy >= verticalRange) continue;

        if (dx < bestDistance)
        {
            bestDistance = dx;
            best = index;
        }
    }
    return best;
}

float PorcileScene::resolveGroundPenetration(float previousX,
                                                   float previousFeetY,
                                                   float previousVelocityY)
{
    // Correzione di sicurezza condivisa con il Mulino: Box2D risolve
    // il contatto, questo passaggio elimina soltanto la penetrazione
    // residua quando il personaggio stava cadendo sopra il terreno.
    const FormSpec form = formSpec(_animal);
    PlatformPhysics::Vec2 pos = _physics.playerPosition();
    PlatformPhysics::Vec2 vel = _physics.playerVelocity();
    const float feet = pos.y - form.halfH;
    const float surfaceY = (WORLD_HEIGHT - groundY(pos.x * PHYSICS_PPM)) /
                           PHYSICS_PPM;
    const float previousSurfaceY =
        (WORLD_HEIGHT - groundY(previousX * PHYSICS_PPM)) / PHYSICS_PPM;
    const bool cameFromAbove = previousFeetY >= previousSurfaceY - 0.04f;
    const bool fallingOrResting =
        previousVelocityY <= 0.6f && vel.y <= 0.6f;
    const float penetration = surfaceY - feet;

    if (!cameFromAbove || !fallingOrResting ||
        penetration <= 0.001f || penetration > 0.60f)
        return 0.0f;

    pos.y = surfaceY + form.halfH + 0.002f;
    if (vel.y < 0.0f)
        vel.y = 0.0f;
    _physics.setPlayerPosition(pos);
    _physics.setPlayerVelocity(vel);
    return penetration;
}

// Movimento deciso dal controller condiviso; gravita', contatti e
// risoluzione delle collisioni sono gestiti interamente da Box2D.
void PorcileScene::step(float dt, const PlatformInput& input)
{
    const FormSpec form = formSpec(_animal);
    PlatformPhysics::Vec2 velocity = _physics.playerVelocity();

    PlatformMotion motion{
        velocity.x, velocity.y, _coyote, _dir, _gliding
    };
    const PlatformJump jump = PlatformController::apply(
        motion, input, _animal, _grounded, 0, dt);
    if (jump == PlatformJump::GROUND)
        _grounded = false;

    velocity = { motion.vx, motion.vy };
    _physics.setPlayerVelocity(velocity);
    
    _coyote = motion.coyote;
    _dir = motion.dir;
    _gliding = motion.gliding;
    _jumpWas = input.jumpHeld;

    _physics.advance(dt, PlatformController::MAX_FALL_SPEED,
        [this](PlatformPhysics::Vec2 previousPosition,
               PlatformPhysics::Vec2 previousVelocity) {
            const FormSpec currentForm = formSpec(_animal);
            resolveGroundPenetration(
                previousPosition.x,
                previousPosition.y - currentForm.halfH,
                previousVelocity.y);
        });

    const PlatformPhysics::Vec2 position = _physics.playerPosition();
    velocity = _physics.playerVelocity();
    _x = position.x * PHYSICS_PPM;
    _y = WORLD_HEIGHT -
        (position.y - form.halfH) * PHYSICS_PPM;
    _vx = velocity.x * PHYSICS_PPM;
    _vy = -velocity.y * PHYSICS_PPM;

    // Grounded e coyote time usano la superficie reale configurata
    // nel JSON, ma la posizione e' risolta dal solver Box2D.
    float floor = groundY(_x);
    const float radiusPixels = form.radius * PHYSICS_PPM;
    for (const auto& platform : _levelData.platforms)
    {
        if (_x > platform[0] - radiusPixels &&
            _x < platform[0] + platform[1] + radiusPixels &&
            _y <= platform[2] + 3.0f &&
            platform[2] < floor)
            floor = platform[2];
    }
    _grounded = std::fabs(_y - floor) <= 3.0f && velocity.y <= 0.6f;
    if (_grounded && std::fabs(_vx) > 5.0f)
        _walk += dt * 10.0f;
}

// Gli animali si capiscono solo in forma di pollo, come all'hub.
// I dialoghi sono dati di scena: il codice decide soltanto quale ramo mostrare.
void PorcileScene::examine(int s)
{
    const LevelObjectData* source = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.type == "interaction" &&
            interactionIndex(object.interaction) == s)
        {
            source = &object;
            break;
        }
    if (!source) return;

    auto sayConfigured = [&](bool alternate = false) {
        const std::string& line1 = alternate && !source->dialogueAltLine1.empty()
            ? source->dialogueAltLine1 : source->dialogueLine1;
        const std::string& line2 = alternate && !source->dialogueAltLine2.empty()
            ? source->dialogueAltLine2 : source->dialogueLine2;
        say(source->dialogueTitle, line1, line2);
    };
    if ((s == SETOLA || s == BRUNILDE || s == PIPPO) && !_animal)
    {
        say(source->dialogueTitle, source->dialogueHumanLine1,
             source->dialogueHumanLine2);
        return;
    }
    auto feather = [&](int i) {
        if (_feather[i]) return false;
        _feather[i] = true;
        say(source->dialogueTitle, source->dialogueFoundLine1,
             source->dialogueFoundLine2);
        return true;
    };
    switch (s)
    {
    case SIGN:
        _clue[0] = true;
        sayConfigured();
        break;
    case SETOLA:
        _clue[1] = true;
        sayConfigured();
        break;
    case BRUNILDE:
        sayConfigured();
        break;
    case PIPPO:
        sayConfigured();
        break;
    case LINE:
        _clue[2] = true;
        sayConfigured();
        break;
    case PUDDLE:
        _clue[3] = true;
        sayConfigured();
        break;
    case CARROTS:
        _clue[4] = true;
        sayConfigured();
        break;
    case HAY:
        if (!_hammer)
        {
            _hammer = true;
            sayConfigured();
        }
        else if (!feather(0))
            sayConfigured(true);
        break;
    case TROUGH:
        if (!feather(1))
            sayConfigured(true);
        break;
    case CRATE:
        if (!feather(2))
            sayConfigured(true);
        break;
    case PENGATE:
        _puzzleOpen = true;
        _first = -1;
        _msg.clear();
        break;
    default:
        _puzzleOpen = true;
        _first = -1;
        _msg.clear();
        break;
    }
}

void PorcileScene::puzzleClick(float mx, float my)
{
    auto showMessage = [&](const char* id) {
        for (const auto& object : _levelData.objects)
            if (object.scope == "puzzle_ui" && object.type == "ui-message" && object.id == id)
            {
                message(object.label);
                return;
            }
        _msg.clear();
        _msgTime = 0.0f;
    };
    auto hitButton = [&](const char* id) {
        for (const auto& object : _levelData.objects)
            if (object.scope == "puzzle_ui" && object.type == "ui-button" && object.id == id)
                return inside(mx, my, { object.x, object.y, object.width, object.height });
        return false;
    };
    if (hitButton("puzzle_notebook_tab_clues")) { _notebookTab = 0; return; }
    if (hitButton("puzzle_notebook_tab_hints")) { _notebookTab = 1; return; }
    if (hitButton("puzzle_exit")) { _puzzleOpen = false; return; }
    if (hitButton("puzzle_clear")) { _count = 0; _first = -1; return; }
    static const char* hintButtonIds[] = {
        "puzzle_hint_button_1", "puzzle_hint_button_2", "puzzle_hint_button_3"
    };
    for (int i = 0; i < 3; ++i)
    {
        if (!hitButton(hintButtonIds[i])) continue;
        // I suggerimenti si sbloccano in ordine e ogni pulsante si usa una sola volta.
        if (i < _hints) return;
        if (i > _hints) return;
        const int found = int(_feather[0]) + int(_feather[1]) + int(_feather[2]);
        if (_hints >= found) showMessage("puzzle_msg_need_hint");
        else ++_hints;
        return;
    }
    if (hitButton("puzzle_confirm"))
    {
        static const char* messageIds[] = {
            "", "puzzle_msg_missing_fences", "puzzle_msg_pigs_together",
            "puzzle_msg_frog_wrong", "puzzle_msg_sheep_wrong", "puzzle_msg_rabbit_wrong"
        };
        const pp::Result res = pp::check(_fences, _count, _levelData.penAnimals, _levelData.penPosts);
        if (res == pp::OK)
        {
            _solved = true;
            _puzzleOpen = false;
            for (const auto& object : _levelData.objects)
                if (object.id == "puzzle_solved_dialogue")
                {
                    say(object.dialogueTitle, object.dialogueLine1, object.dialogueLine2);
                    break;
                }
        }
        else showMessage(messageIds[res]);
        return;
    }
    if (!_hammer) { showMessage("puzzle_msg_need_hammer"); return; }
    for (int i = 0; i < static_cast<int>(_levelData.penPosts.size()); i++)
    {
        const auto& p = _levelData.penPosts[i];
        float radius = 22.0f;
        for (const auto& post : _levelData.objects)
            if (post.scope == "pen" && post.type == "post" &&
                post.stateIndex == i)
            {
                if (post.range > 0.0f) radius = post.range;
                break;
            }
        if (std::hypot(mx - penOriginX() - p[0], my - penOriginY() - p[1]) > radius) continue;
        if (_first < 0 || _first == i) _first = _first == i ? -1 : i;
        else if (_count == 3) { showMessage("puzzle_msg_three_fences"); _first = -1; }
        else
        {
            if (!pp::allowed({ _first, i }, _levelData.penAnimals, _levelData.penPosts)) showMessage("puzzle_msg_invalid_fence");
            else { _fences[_count++] = { _first, i }; _msgTime = 0; }
            _first = -1;
        }
        return;
    }
    // Click su una staccionata gia' piantata: la si toglie.
    for (int j = 0; j < _count; j++)
        if (std::fabs(pp::side(_fences[j], mx - penOriginX(), my - penOriginY(), _levelData.penPosts)) < 10 &&
            inside(mx, my, { penOriginX(), penOriginY(), penWidth(), penHeight() }))
        {
            _fences[j] = _fences[--_count];
            return;
        }
}

void PorcileScene::event(SDL_Event& evt)
{
    Scene::event(evt);
    PauseMenu::Action action;
    if (_pause.handle(Game::instance()->window()->renderer(), evt, action))
    {
        if (action == PauseMenu::MAIN_MENU) // porcile, pollaio
            CoccodeGame::game()->popGameplaySceneLater(2);
        return;
    }
    const bool click = evt.type == SDL_MOUSEBUTTONDOWN && evt.button.button == SDL_BUTTON_LEFT;
    const SDL_Keycode k = evt.type == SDL_KEYDOWN && !evt.key.repeat ? evt.key.keysym.sym : 0;
    if (!_name.empty())
    {
        if (click || k == SDLK_e || k == SDLK_RETURN || k == SDLK_ESCAPE) _name.clear();
        return;
    }
    if (_puzzleOpen)
    {
        if (k == SDLK_ESCAPE) _puzzleOpen = false;
        else if (click) puzzleClick(float(evt.button.x), float(evt.button.y));
        return;
    }
    if (k == SDLK_ESCAPE) { _pause.open = true; _pause.sel = 0; }
#ifdef DEBUG
    else if (k == SDLK_c) _collidersVisible = !_collidersVisible;
#endif
    else if (_solved) return;
    else if (k == SDLK_t) transformPlayer();
    else if (k == SDLK_e && nearest() >= 0) examine(nearest());
}

void PorcileScene::update(float dt)
{
    _levelData.updateObjects(dt);
    if (_pause.open) return;
    dt = std::min(dt, 0.033f);
    _time += dt;
    _msgTime = std::max(0.0f, _msgTime - dt);
    if (_solved && _name.empty())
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
    if (_puzzleOpen || !_name.empty()) return;
    const PlatformInput controls = PlatformController::read(false, _jumpWas);
    step(dt, controls);
    _camX += (std::clamp(_x - 640.0f + _dir * 80.0f, 0.0f, _levelData.length - 1280.0f) - _camX) *
             std::min(1.0f, dt * 5.0f);
}

void PorcileScene::renderWorld(SDL_Renderer* r)
{
    const float cam = std::floor(_camX);
    const float tileSize = _levelData.terrainStyle.tileSize;
    // Catalogo ordinato per profondita': gli elementi con depth < 0
    // vengono disegnati dietro al terreno, gli altri davanti.
    std::vector<const LevelObjectData*> orderedObjects;
    orderedObjects.reserve(_levelData.objects.size());
    for (const auto& object : _levelData.objects)
        if (object.scope == "world" && object.visible)
            orderedObjects.push_back(&object);
    std::stable_sort(orderedObjects.begin(), orderedObjects.end(),
        [](const LevelObjectData* a, const LevelObjectData* b) {
            return a->depth < b->depth;
        });

    auto renderLevelObject = [&](const LevelObjectData& object) {
        if (object.condition == "solved" && !_solved) return;
        const float worldX = object.x;
        const float parallaxX = worldX - cam * object.parallax;
        if (object.type == "art")
        {
            if (object.behavior == "drift")
            {
                const float wrapWidth = object.range > 0.0f ? object.range : 1600.0f;
                const float margin = object.offsetX != 0.0f ? object.offsetX : 160.0f;
                const float x = std::fmod(worldX + _time * object.speed -
                    cam * object.parallax + wrapWidth + margin, wrapWidth) - margin;
                art(r, object.asset, x, object.y, object.scale,
                    object.rotation, object.flipX);
            }
            else if (object.width > 0.0f && object.height > 0.0f)
                image(r, "art/" + object.asset, parallaxX - object.width * 0.5f,
                      object.y - object.height, object.width, object.height,
                      object.rotation, object.flipX);
            else
                art(r, object.asset, parallaxX, object.y, object.scale,
                    object.rotation, object.flipX);
        }
        else if (object.type == "image")
        {
            image(r, object.asset, parallaxX - object.width * 0.5f,
                  object.y, object.width, object.height,
                  object.rotation, object.flipX);
        }
        else if (object.type == "parallax-layer")
        {
            const float width = object.width;
            const float offset = std::fmod(cam * object.parallax, width);
            for (float x = -offset; x < 1280.0f; x += width - 1.0f)
                image(r, object.asset, x, object.y, width, object.height);
        }
        else if (object.type == "bird")
        {
            const float x = std::fmod(worldX + _time * object.speed -
                cam * object.parallax + 1560.0f, 1560.0f) - 140.0f;
            const float y = object.y + std::sin(_time *
                (object.speedY > 0.0f ? object.speedY : 1.4f) + object.phase) *
                (object.rangeY > 0.0f ? object.rangeY : 5.0f);
            const int framesPerDirection = object.frameCount > 0 ? object.frameCount : 3;
            const int directionCount = object.stateIndex > 0 ? object.stateIndex : 2;
            const int frame = (static_cast<int>(object.phase) % directionCount) * framesPerDirection +
                static_cast<int>(_time * (object.frameRate > 0.0f ? object.frameRate : 7.0f) +
                                 object.phase) % framesPerDirection;
            Sprite* bird = coccode_actor::sprite(object.asset + "_" + std::to_string(frame));
            if (bird)
                bird->render(r, RectF(x, y, object.width, object.height),
                    [](const Vec2Df& p) { return p; }, Point(1, 1), 0.0f, SDL_FLIP_NONE);
        }
        else if (object.type == "rect")
        {
            const char* hex = object.color.c_str();
            unsigned long rgb = std::strtoul(
                object.color.size() && object.color[0] == '#' ? hex + 1 : hex,
                nullptr, 16);
            draw::rect(r, parallaxX, object.y, object.width, object.height,
                Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                     Uint8(rgb & 255), 255 });
        }
        else if (object.type == "animal")
        {
            float x = worldX;
            float feet = object.y;
            int direction = object.direction;
            if (object.behavior == "patrol" && object.range > 0.0f)
            {
                const float phase = _time * 0.5f + object.phase;
                x += std::sin(phase) * object.range;
                direction = std::cos(phase) >= 0.0f ? 1 : -1;
                feet = groundY(x);
            }
            std::string animation = object.animation.empty() ? "idle" : object.animation;
            if (!object.solvedAnimation.empty() && _solved)
                animation = object.solvedAnimation;
            beast(r, object.asset + "_" + animation, object.shadowAsset,
                  x - cam, feet, object.width > 0.0f ? object.width : 72.0f,
                  direction, _time, object.opacity, object.shadowOffsetX, object.shadowOffsetY,
                  object.shadowWidth, object.shadowHeight);
        }
        else if (object.type == "fence")
        {
            fence(r, object.asset, worldX - cam, object.y,
                  worldX + object.width - cam, object.y + object.height,
                  object.spacing, object.thickness, object.offsetY);
        }
        else if (object.type == "tile-strip")
        {
            const int columns = std::max(1, static_cast<int>(std::ceil(object.width / tileSize)));
            const int rows = std::max(1, static_cast<int>(std::ceil(object.height / tileSize)));
            tiles(r, object.asset, worldX - cam, object.y, columns, rows, tileSize);
        }
        else if (object.type == "platform")
        {
            for (float offset = 0.0f; offset < object.width; offset += tileSize)
            {
                const float drawWidth = std::min(tileSize, object.width - offset);
                image(r, "art/" + object.asset, worldX - cam + offset,
                      object.y, drawWidth, object.height);
            }
        }

    };
    for (const LevelObjectData* object : orderedObjects)
        if (object->depth < 0.0f) renderLevelObject(*object);

    // Terreno procedurale: profilo, materiali e offset arrivano dal JSON.
    const auto& terrain = _levelData.terrainStyle;
    const int first = int(cam / tileSize);
    const int visibleTiles = static_cast<int>(std::ceil(1280.0f / tileSize)) + 2;
    for (int c = first; c <= first + visibleTiles; c++)
    {
        const float x = c * tileSize - cam;
        const float left = groundY(float(c * tileSize));
        const float right = groundY(float((c + 1) * tileSize));
        const float top = std::min(left, right);
        for (float y = std::max(left, right) + terrain.soilOffset; y < 720; y += tileSize)
            tiles(r, y > terrain.deepSoilY ? terrain.deepSoil : terrain.soil, x, y, 1, 1, tileSize);
        tiles(r, terrain.base, x, terrain.baseY, 1, 1, tileSize);
        if (left == right)
        {
            const std::string& surface = c % 3 ? terrain.flatSurfaceA : terrain.flatSurfaceB;
            image(r, surface, x, top - terrain.surfaceOffset, tileSize, 64);
        }
        else
        {
            const float low = std::max(left, right);
            image(r, terrain.slopeSurface, x, low - terrain.surfaceOffset,
                  tileSize, 64, 0.0, right > left);
        }
    }
    for (const LevelObjectData* object : orderedObjects)
        if (object->depth >= 0.0f) renderLevelObject(*object);

    coccode_actor::State actor;
    actor.time = _time; actor.walk = _walk; actor.dir = _dir; actor.animal = _animal;
    actor.run = _grounded && std::fabs(_vx) > 5 ? 0.8f : 0.0f;
    actor.air = _grounded ? 0.0f : 1.0f;
    actor.vy = -_vy / 64.0f;
    actor.glide = _gliding ? 1.0f : 0.0f;
    coccode_actor::drawCoccode(r, _x - cam, _y, coccode_actor::COCCODE_H * 1.6f, actor);
    const int n = nearest();
    if (n >= 0 && _name.empty() && !_solved)
    {
        const LevelObjectData* trigger = nullptr;
        for (const auto& object : _levelData.objects)
            if (object.type == "interaction" &&
                interactionIndex(object.interaction) == n)
            {
                trigger = &object;
                break;
            }

        if (trigger)
        {
            const LevelObjectData* promptPanel = nullptr;
            const LevelObjectData* promptKey = nullptr;
            for (const auto& object : _levelData.objects)
            {
                if (object.scope != "world_ui" || !object.visible)
                    continue;
                if (object.type == "ui-panel" &&
                    object.behavior == "interaction-prompt")
                    promptPanel = &object;
                else if (object.type == "ui-text" &&
                         object.behavior == "interaction-key")
                    promptKey = &object;
            }

            if (promptPanel && promptKey)
            {
                _outlinedTextStyle.render(
                    r, promptKey->label,
                    trigger->x - cam + promptPanel->offsetX,
                    trigger->y + promptPanel->offsetY,
                    promptPanel->width, promptPanel->height, 1.8f, YELLOW,
                    promptKey->offsetX - promptPanel->offsetX -
                        promptPanel->width * 0.5f,
                    promptKey->offsetY - promptPanel->offsetY);
            }
        }
    }
    for (const auto& object : _levelData.objects)
    {
        if (object.scope == "world_ui" && object.type == "ui-panel" &&
            object.behavior == "center-label" && object.visible)
        {
            panel(r, object.asset, object.x, object.y, object.width, object.height);
            textCenter(r, object.x + object.width / 2.0f,
                       object.y + object.offsetY, object.label, DBROWN, 2.4f);
        }
        else if (object.scope == "world_ui" && object.type == "ui-text" &&
                 object.visible && object.behavior == "center-label")
            textCenter(r, object.x, object.y, object.label, WHITE, 1.6f);
    }
#ifdef DEBUG
    if (_collidersVisible)
    {
        const auto projectWorld = [cam](PlatformPhysics::Vec2 p) {
            return SDL_FPoint{ p.x * PHYSICS_PPM - cam,
                               WORLD_HEIGHT - p.y * PHYSICS_PPM };
        };

        // Stesso stile del Mulino: contorno giallo, superfici verdi,
        // capsula gialla con centro rosso, piedi verdi e vettori.
        const float terrainBottom = (WORLD_HEIGHT - GROUND_DEPTH) / PHYSICS_PPM;
        for (std::size_t i = 1; i < _levelData.ground.size(); ++i)
        {
            const auto& a = _levelData.ground[i - 1];
            const auto& b = _levelData.ground[i];
            const PlatformPhysics::Vec2 pa{
                a[0] / PHYSICS_PPM, (WORLD_HEIGHT - a[1]) / PHYSICS_PPM };
            const PlatformPhysics::Vec2 pb{
                b[0] / PHYSICS_PPM, (WORLD_HEIGHT - b[1]) / PHYSICS_PPM };
            const std::vector<PlatformPhysics::Vec2> groundPolygon{
                { a[0] / PHYSICS_PPM, terrainBottom },
                { b[0] / PHYSICS_PPM, terrainBottom },
                pb, pa
            };
            platform_debug_draw::polygon(r, groundPolygon, projectWorld);
            platform_debug_draw::segment(r, pa, pb, projectWorld,
                                         draw::GREEN, 4.0f);
        }

        // Anche i due muri di contenimento sono collider solidi Box2D.
        const float wallTop = (WORLD_HEIGHT + 100.0f) / PHYSICS_PPM;
        constexpr float wallHalfWidth = 8.0f / PHYSICS_PPM;
        for (const float wallX : { 0.0f, _levelData.length / PHYSICS_PPM })
        {
            const std::vector<PlatformPhysics::Vec2> wall{
                { wallX - wallHalfWidth, terrainBottom },
                { wallX + wallHalfWidth, terrainBottom },
                { wallX + wallHalfWidth, wallTop },
                { wallX - wallHalfWidth, wallTop }
            };
            platform_debug_draw::polygon(r, wall, projectWorld);
        }
        for (const auto& object : _levelData.objects)
        {
            if (object.scope != "world" || object.type != "platform" ||
                !object.visible || object.width <= 0.0f)
                continue;
            const float surfaceY = (WORLD_HEIGHT - object.y) / PHYSICS_PPM;
            platform_debug_draw::segment(r,
                { object.x / PHYSICS_PPM, surfaceY },
                { (object.x + object.width) / PHYSICS_PPM, surfaceY },
                projectWorld, draw::GREEN, 4.0f);
        }

        const PlatformPhysics::Vec2 pos = _physics.playerPosition();
        const PlatformPhysics::Vec2 vel = _physics.playerVelocity();
        const FormSpec form = formSpec(_animal);
        platform_debug_draw::capsule(r, pos, form.halfH, form.radius,
            form.centerOffset, projectWorld, _dir, vel);
        platform_debug_draw::cross(r,
            { _levelData.spawnX / PHYSICS_PPM,
              (WORLD_HEIGHT - _levelData.spawnFeetY) / PHYSICS_PPM + form.halfH },
            projectWorld, 12.0f, draw::SKY);
    }
#endif
}

void PorcileScene::renderPuzzle(SDL_Renderer* r)
{
    // Fondale, vegetazione e animali del recinto sono oggetti JSON
    // con scope "pen". Le tre staccionate restano stato di gioco:
    // i loro estremi fanno riferimento agli oggetti post del JSON.
    for (const auto& object : _levelData.objects)
        if (object.scope == "pen" && object.type == "tile-grid" && object.visible)
            tiles(r, object.asset, object.x, object.y,
                  static_cast<int>(object.width), static_cast<int>(object.height),
                  object.tileSize > 0.0f ? object.tileSize : float(T));

    for (const auto& object : _levelData.objects)
        if (object.scope == "pen" && object.type == "art" &&
            object.depth < 2.0f && object.visible)
            art(r, object.asset, penOriginX() + object.x, penOriginY() + object.y,
                object.scale, object.rotation, object.flipX);

    for (int j = 0; j < _count; j++)
    {
        const auto& a = _levelData.penPosts.at(_fences[j].first);
        const auto& b = _levelData.penPosts.at(_fences[j].second);
        fence(r, _levelData.penFenceAsset, penOriginX() + a[0], penOriginY() + a[1],
              penOriginX() + b[0], penOriginY() + b[1],
              _levelData.penFenceSpacing, _levelData.penFenceThickness, _levelData.penFenceOffsetY);
    }

    for (const auto& object : _levelData.objects)
        if (object.scope == "pen" && object.type == "animal" && object.visible)
            beast(r, object.asset + "_" + object.animation, object.shadowAsset,
                  penOriginX() + object.x + object.offsetX,
                  penOriginY() + object.y + object.offsetY,
                  object.width,
                  object.direction, _time, object.opacity, object.shadowOffsetX, object.shadowOffsetY,
                  object.shadowWidth, object.shadowHeight);

    std::vector<const LevelObjectData*> orderedPosts;
    for (const auto& object : _levelData.objects)
        if (object.scope == "pen" && object.type == "post" && object.visible)
            orderedPosts.push_back(&object);
    std::stable_sort(orderedPosts.begin(), orderedPosts.end(),
        [](const LevelObjectData* a, const LevelObjectData* b) {
            return a->stateIndex < b->stateIndex;
        });
    for (std::size_t postIndex = 0; postIndex < orderedPosts.size(); ++postIndex)
    {
        const auto& object = *orderedPosts[postIndex];
        const float x = penOriginX() + object.x + object.offsetX;
        const float y = penOriginY() + object.y;
        if (static_cast<int>(postIndex) == _first && !object.selectedAsset.empty())
            art(r, object.selectedAsset, x, y + object.selectedOffsetY, object.scale);
        art(r, object.asset, x, y + object.offsetY,
            object.scale, object.rotation, object.flipX);
    }

    for (const auto& object : _levelData.objects)
        if (object.scope == "pen" && object.type == "art" &&
            object.depth >= 2.0f && object.visible)
            art(r, object.asset, penOriginX() + object.x, penOriginY() + object.y,
                object.scale, object.rotation, object.flipX);

    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "ui-panel" &&
            object.id == "puzzle_controls_panel" && object.visible)
            _puzzleUI.renderPanel(r, object);

    const LevelObjectData* notebook = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "ui-panel" &&
            object.id == "puzzle_notebook" && object.visible)
        {
            notebook = &object;
            _puzzleUI.renderPanel(r, object);
            if (!object.label.empty())
                _puzzleUI.renderTextAt(r, object, object.label,
                                   object.x + object.offsetX, object.y + object.offsetY);
            break;
        }
    if (notebook && _notebookTab == 0)
    {
        for (int i = 0; i < 5; i++)
        {
            const LevelObjectData* clue = nullptr;
            for (const auto& object : _levelData.objects)
                if (object.stateIndex == i && !object.clueLine1.empty())
                { clue = &object; break; }
            const std::string line1 = clue ? clue->clueLine1 : std::string{};
            const std::string line2 = clue ? clue->clueLine2 : std::string{};
            const float x = notebook->x + notebook->offsetX;
            const float y = notebook->y + notebook->offsetY +
                notebook->promptHeight + i * notebook->spacing;
            if (clue)
            {
                const char* hex = clue->color.c_str();
                const unsigned long rgb = std::strtoul(
                    clue->color.size() && clue->color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                const Col color{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                                 Uint8(rgb & 255), 255 };
                text(r, x, y, _clue[i] && !line1.empty() ? line1 : clue->label,
                     color, clue->scale);
            }
            if (_clue[i] && !line2.empty())
                text(r, x, y + notebook->range, line2,
                     clue ? colorFromHex(clue->color) : DBROWN,
                     clue ? clue->scale : 1.8f);
        }
    }
    // Le due linguette condividono il taccuino: gli indizi non invadono la zona dei comandi.
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "puzzle_ui" || object.type != "ui-button" ||
            (object.id != "puzzle_notebook_tab_clues" &&
             object.id != "puzzle_notebook_tab_hints") || !object.visible)
            continue;
        const bool active = (object.id == "puzzle_notebook_tab_clues" && _notebookTab == 0) ||
                            (object.id == "puzzle_notebook_tab_hints" && _notebookTab == 1);
        _puzzleUI.renderButton(r, object, {}, active ? 1.0f : 0.72f);
    }
    if (notebook && _notebookTab == 1)
    {
        const int found = int(_feather[0]) + int(_feather[1]) + int(_feather[2]);
        const int available = std::max(0, found - _hints);
        text(r, notebook->x + 20, notebook->y + 112,
             "PIUME DISPONIBILI: " + std::to_string(available), DBROWN, 1.45f);
        for (int i = 0; i < 3; ++i)
        {
            const float y = notebook->y + 150.0f + i * 145.0f;
            const std::string heading = "INDIZIO " + std::to_string(i + 1);
            text(r, notebook->x + 20, y, heading,
                 i < _hints ? DBROWN : Col{ 135, 120, 98, 255 }, 1.5f);
            if (i < _hints)
            {
                const std::string firstId = "hint_" + std::to_string(i + 1) + "_line_1";
                const std::string secondId = "hint_" + std::to_string(i + 1) + "_line_2";
                for (const auto& hint : _levelData.objects)
                {
                    if (hint.id == firstId) text(r, notebook->x + 20, y + 28, hint.label, DBROWN, 1.15f);
                    else if (hint.id == secondId) text(r, notebook->x + 20, y + 50, hint.label, DBROWN, 1.15f);
                }
            }
            else
                text(r, notebook->x + 20, y + 30, "BLOCCATO", Col{ 135, 120, 98, 255 }, 1.15f);
        }
    }
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "puzzle_ui" || object.type != "ui-button" || !object.visible ||
            object.id == "puzzle_notebook_tab_clues" ||
            object.id == "puzzle_notebook_tab_hints")
            continue;
        const bool consumedHint = object.id == "puzzle_hint_button_1" ||
            object.id == "puzzle_hint_button_2" || object.id == "puzzle_hint_button_3";
        const float buttonOpacity = consumedHint && object.stateIndex < _hints ? 0.22f : 1.0f;
        _puzzleUI.renderButton(r, object, {}, buttonOpacity);
    }
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "puzzle_ui" || object.type != "ui-text" || !object.visible)
            continue;
        if (object.id.rfind("hint_", 0) == 0 || object.id == "puzzle_hint_label")
            continue;
        if (_hints >= object.requiredHints)
            _puzzleUI.renderText(r, object);
    }
    if (_msgTime > 0)
    {
        for (const auto& object : _levelData.objects)
            if (object.scope == "puzzle_ui" && object.type == "ui-panel" &&
                object.id == "puzzle_message_panel" && object.visible)
                _puzzleUI.renderPanel(r, object);
        for (const auto& object : _levelData.objects)
            if (object.scope == "puzzle_ui" && object.type == "ui-text" &&
                object.behavior == "runtime-message" && object.visible)
                _puzzleUI.renderTextCentered(r, object, _msg);
    }
}

void PorcileScene::render()
{
    const int feathers = int(_feather[0]) + int(_feather[1]) + int(_feather[2]);
    auto& hud = CoccodeGame::game()->hud;
    hud.eggs = CoccodeGame::game()->progress.eggs;
    hud.feathers = feathers;
    hud.showFeathers = true;
    hud.objective = "RISOLVI L ENIGMA DEL RECINTO";
    hud.showMatchProgress = false;
    hud.visible = !_pause.open && !_puzzleOpen && _name.empty();

    SDL_Renderer* r = Game::instance()->window()->renderer();
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (_puzzleOpen) renderPuzzle(r);
    else renderWorld(r);
    if (!_name.empty())
    {
        for (const auto& object : _levelData.objects)
        {
            if (object.scope != "world_ui" || !object.visible) continue;
            if (object.type == "ui-panel" && object.behavior == "dialogue-panel")
                panel(r, object.asset, object.x, object.y, object.width, object.height);
            else if (object.type == "ui-text")
            {
                if (object.behavior == "dialogue-title")
                    text(r, object.x, object.y, _name, colorFromHex(object.color), object.scale);
                else if (object.behavior == "dialogue-line1")
                    text(r, object.x, object.y, _line1, colorFromHex(object.color), object.scale);
                else if (object.behavior == "dialogue-line2")
                    text(r, object.x, object.y, _line2, colorFromHex(object.color), object.scale);
                else if (object.behavior == "dialogue-advance")
                    text(r, object.x, object.y, object.label, colorFromHex(object.color), object.scale);
            }
        }
    }
    if (_endT > 0)
    {
        for (const auto& fade : _levelData.objects)
            if (fade.scope == "world_ui" && fade.type == "ui-panel" &&
                fade.behavior == "end-fade" && fade.visible)
            {
                const char* hex = fade.color.c_str();
                const unsigned long rgb = std::strtoul(
                    fade.color.size() && fade.color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                draw::rect(r, fade.x, fade.y, fade.width, fade.height,
                    { Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                      Uint8(rgb & 255), Uint8(std::min(255.0f,
                          _endT * (fade.speed > 0.0f ? fade.speed : 100.0f))) });
            }
        for (const auto& object : _levelData.objects)
            if (object.scope == "world_ui" && object.type == "ui-text" &&
                object.behavior == "end-message" && object.visible)
            {
                const char* hex = object.color.c_str();
                const unsigned long rgb = std::strtoul(
                    object.color.size() && object.color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                textCenter(r, object.x, object.y, object.label,
                    object.color.empty() ? CREAM : Col{
                        Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                        Uint8(rgb & 255), 255 },
                    object.scale > 0.0f ? object.scale : 2.6f);
            }
    }
    _pause.render(r);
}
