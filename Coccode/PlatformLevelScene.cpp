#include <SDL_image.h>
#include <map>
#include "PlatformLevelScene.h"
#include "Controllers/PlatformController.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "DebugMacros.h"
#include "LevelData.h"
#include "SpriteFactory.h"
#include "Window.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <stdexcept>

using namespace lordcambion;
using namespace draw;

namespace
{
    constexpr float PPM = 40.0f;          // pixel per metro a zoom 1
    constexpr float SPRITE_H = coccode_actor::COCCODE_H; // 32 px = 1,6 tile
    // Porta della casa sul layer front: colonna 22, grass a
    // quota 3 m. Da qui si entra con E.
    
    // Hitbox diversa per forma. I piedi restano il riferimento
    // comune: trasformando cambia il centro, non dove appoggia.
    struct FormSpec
    {
        float halfH;
        float radius;
        float centerOffset; // centri capsula a +- questo valore
    };
    // Capsule sul corpo visibile: sprite Coccode 32 px, corpo
    // circa 30x16 px a zoom 1; pollo visibile circa 21x13 px.
    constexpr FormSpec COCCODE_FORM = { 0.36f, 0.17f, 0.19f };
    constexpr FormSpec POLLO_FORM = { 0.24f, 0.13f, 0.11f };

    constexpr float GROUND_SKIN = 0.01f;
    // Fisica lenta e controllabile (v27): prima corsa 8,5,
    // salto 12,5 (alto 2,79 m), planata 9,6, caduta max 18.
    // Ora corsa circa meta', salto alto circa 1,38 m: sale le
    // colline a piedi e arriva alla gronda del tetto (1 m
    // sopra il grass), poi cammina sulla falda.
    constexpr float RUN_SPEED = 4.2f;
    constexpr float POLLO_SPEED = 2.6f;   // il pollo zampetta piu' piano
    constexpr float RETURN_TRIGGER_X = 4.0f;
    constexpr float RETURN_END_X = 0.5f;
    constexpr float GROUND_ACCEL = 18.0f;
    constexpr float AIR_ACCEL = 10.0f;
    constexpr float JUMP_SPEED = 8.8f;
    constexpr float WALL_JUMP_SPEED = 8.2f;
    constexpr float WALL_JUMP_PUSH = 3.8f;
    constexpr float JUMP_CUT_SPEED = 3.2f;
    constexpr float GLIDE_SPEED = 4.6f;
    constexpr float GLIDE_BRAKE_SPEED = 1.8f;
    constexpr float GLIDE_SINK_SPEED = -1.4f;
    constexpr float MAX_FALL_SPEED = 10.0f;
    constexpr float PHYSICS_STEP = 1.0f / 240.0f;

    FormSpec formSpec(bool animal)
    {
        return animal ? POLLO_FORM : COCCODE_FORM;
    }

    const Col DEBUG_YELLOW = { 255, 235, 0, 255 };
    const Col DEBUG_CYAN = { 0, 220, 255, 255 };
    const Col DEBUG_GREEN = { 60, 255, 90, 255 };
    const Col DEBUG_RED = { 255, 60, 60, 255 };

    float hash01(int i)
    {
        unsigned int n = unsigned(i) * 2654435761u;
        n ^= n >> 13;
        n *= 1274126177u;
        n ^= n >> 16;
        return float(n % 1000) / 1000.0f;
    }

    // Sprite chieste alla factory e tenute qui, una per nome.
    Sprite* cachedSprite(const std::string& id)
    {
        static std::map<std::string, std::unique_ptr<Sprite>> cache;
        auto it = cache.find(id);
        if (it != cache.end())
            return it->second.get();
        Sprite* s = SpriteFactory::instance()->get(id);
        cache[id].reset(s);
        return s;
    }

    void blit(SDL_Renderer* r, Sprite* s, float x, float y,
              float w, float h, bool flip = false)
    {
        if (!s)
            return;
        s->render(r, RectF(x, y, w, h),
                  [](const Vec2Df& p) { return p; },
                  Point(1, 1), 0.0f,
                  flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }

    // Sprite interno/oggetti da foglio 64x64 via SpriteFactory.
    void interiorSprite(SDL_Renderer* r, int n, float x, float y,
                        float w, float h)
    {
        blit(r, cachedSprite("interior_" + std::to_string(n)),
             x, y, w, h);
    }
    void objectSprite(SDL_Renderer* r, int n, float x, float y,
                      float w, float h)
    {
        blit(r, cachedSprite("object_" + std::to_string(n)),
             x, y, w, h);
    }
    void shadowSprite(SDL_Renderer* r, float cx, float cy,
                      float w)
    {
        for (int i = -4; i <= 4; i++)
        {
            const float half = w / 2 * std::sqrt(1.0f - i * i / 25.0f);
            draw::rect(r, cx - half, cy + i * w / 40, half * 2, w / 40 + 0.5f, Col{ 30, 18, 12, 55 });
        }
    }
    void bgSprite(SDL_Renderer* r, int n, float x, float y,
                  float w, float h)
    {
        blit(r, cachedSprite("bg_" + std::to_string(n)), x, y, w, h);
    }
    void tile(SDL_Renderer* r, int n, float x, float y, float size)
    {
        blit(r, cachedSprite("tile_" + std::to_string(n)), x, y, size, size);
    }

    // Contorno di cerchio a segmenti, per la capsula del player.
    void circleOutline(SDL_Renderer* r, float cx, float cy, float rad, Col c)
    {
        constexpr int SEGMENTS = 28;
        for (int i = 0; i < SEGMENTS; i++)
        {
            float a1 = float(i) / SEGMENTS * 6.2831853f;
            float a2 = float(i + 1) / SEGMENTS * 6.2831853f;
            line(r, cx + std::cos(a1) * rad, cy + std::sin(a1) * rad,
                    cx + std::cos(a2) * rad, cy + std::sin(a2) * rad, c, 3.0f);
        }
    }

    void cross(SDL_Renderer* r, float x, float y, float size, Col c)
    {
        line(r, x - size, y, x + size, y, c, 3.0f);
        line(r, x, y - size, x, y + size, c, 3.0f);
    }

    std::string fmt(const char* pattern, double a, double b = 0.0)
    {
        char buf[96];
        std::snprintf(buf, sizeof(buf), pattern, a, b);
        return buf;
    }
}

PlatformLevelScene::PlatformLevelScene(int levelIndex)
    : Scene(RectF(0, 0, 1280, 720), Point(1, 1)), _levelIndex(levelIndex),
      _levelData(LevelData::load("assets/levels/mulino.json"))
{
    setBlocking(true);
    std::array<int, 4> puzzleStart{};
    for (int i = 0; i < 4; ++i)
    {
        const auto start = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [i](const LevelObjectData& object) {
                return object.scope == "puzzle_ui" && object.type == "match-start" &&
                       object.stateIndex == i;
            });
        if (start == _levelData.objects.end())
            throw std::runtime_error("match-start mancante nel JSON");
        puzzleStart[i] = static_cast<int>(start->targetX);
    }
    _puzzle.setStartSlots(puzzleStart);
    std::array<int, 4> solutionA{}, solutionB{};
    std::array<bool, 4> hasSolutionA{}, hasSolutionB{};
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "match-solution")
        {
            if (object.condition == "solution-a")
            {
                solutionA[object.stateIndex] = static_cast<int>(object.targetX);
                hasSolutionA[object.stateIndex] = true;
            }
            else if (object.condition == "solution-b")
            {
                solutionB[object.stateIndex] = static_cast<int>(object.targetX);
                hasSolutionB[object.stateIndex] = true;
            }
        }
    if (!std::all_of(hasSolutionA.begin(), hasSolutionA.end(), [](bool v) { return v; }) ||
        !std::all_of(hasSolutionB.begin(), hasSolutionB.end(), [](bool v) { return v; }))
        throw std::runtime_error("Soluzioni match puzzle incomplete nel JSON");
    _puzzle.setSolutionSlots(solutionA, solutionB);

    // La camera deve partire centrata sullo spawn reale. Il valore
    // predefinito 10.0 mostrava il personaggio vicino al bordo sinistro
    // e inquadrava in anticipo una porzione molto piu' avanti del livello.
    _camX = _levelData.spawnX;
    const LevelObjectData* initialCamera = findObject("mulino_camera");
    if (!initialCamera) throw std::runtime_error("mulino_camera mancante nel JSON");
    _camY = initialCamera->y + initialCamera->height * 0.5f;
    _zoom = initialCamera->scale;

    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = { 0.0f, -28.0f };
    _world = b2CreateWorld(&worldDef);

    buildLevel();
    createPlayerBody(_levelData.spawnX, _levelData.spawnFeetY, { 0.0f, 0.0f });

    LOG_INFO(false, "Livello JSON: spawn piedi x=", _levelData.spawnX,
             " y=", _levelData.spawnFeetY,
             " collider ON (C), griglia ON (G), pannello ON (F1)");
}

PlatformLevelScene::~PlatformLevelScene()
{
    if (B2_IS_NON_NULL(_world))
        b2DestroyWorld(_world);
}

float PlatformLevelScene::surfaceYAt(const Solid& solid, float x) const
{
    const float clampedX = std::clamp(x, solid.minX, solid.maxX);
    const float t = solid.maxX > solid.minX
        ? (clampedX - solid.minX) / (solid.maxX - solid.minX) : 0.0f;
    return solid.surfaceLeftY +
           (solid.surfaceRightY - solid.surfaceLeftY) * t;
}

void PlatformLevelScene::addSolid(const Solid& solid)
{
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.position = { 0.0f, 0.0f };
    b2BodyId body = b2CreateBody(_world, &bodyDef);

    b2Hull hull = b2ComputeHull(solid.vertices.data(),
                                int(solid.vertices.size()));
    b2Polygon polygon = b2MakePolygon(&hull, 0.0f);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    // Pendenze con attrito: si cammina senza scivolare via.
    shapeDef.material.friction = solid.collision == 1 ? 0.6f : 0.9f;
    shapeDef.material.restitution = 0.0f;
    b2CreatePolygonShape(body, &shapeDef, &polygon);
    Solid stored = solid;
    stored.body = body;
    _solids.push_back(stored);
}

void PlatformLevelScene::buildLevel()
{
    const float TILE = _levelData.tileMeters;
    // Dati dal JSON dell'editor: origine in alto a sinistra.
    // Solo le collisioni del layer terrain diventano Collidable,
    // tetto della casa compreso.
    // un tile vale mezzo metro. Le celle piene vicine vengono
    // unite in rettangoli grandi, cosi' niente cuciture interne
    // dove la capsula puo' incastrarsi. Le pendenze restano
    // poligoni singoli con la superficie obliqua vera.
    struct RectRun { int x, y, w, h; };
    std::vector<RectRun> active;
    std::vector<RectRun> finished;

    auto flushRun = [&](const RectRun& run) { finished.push_back(run); };

    for (int row = 0; row < _levelData.height; row++)
    {
        std::vector<RectRun> next;
        int col = 0;
        while (col < _levelData.width)
        {
            const int cell = row * _levelData.width + col;
            if (_levelData.collision[cell] != 1)
            {
                col++;
                continue;
            }
            const int startCol = col;
            while (col < _levelData.width &&
                   _levelData.collision[row * _levelData.width + col] == 1)
                col++;
            RectRun run = { startCol, row, col - startCol, 1 };

            bool merged = false;
            for (RectRun& old : active)
            {
                if (old.x == run.x && old.w == run.w &&
                    old.y + old.h == row)
                {
                    old.h++;
                    next.push_back(old);
                    merged = true;
                    break;
                }
            }
            if (!merged)
                next.push_back(run);
        }
        for (const RectRun& old : active)
        {
            bool stillActive = false;
            for (const RectRun& run : next)
                if (run.x == old.x && run.y == old.y && run.w == old.w)
                    stillActive = true;
            if (!stillActive)
                flushRun(old);
        }
        active = next;
    }
    for (const RectRun& run : active)
        flushRun(run);

    for (const RectRun& run : finished)
    {
        const float x = run.x * TILE;
        const float top = (_levelData.height - run.y) * TILE;
        const float y = top - run.h * TILE;
        const float w = run.w * TILE;
        Solid solid;
        solid.vertices = { { x, y }, { x + w, y },
                           { x + w, top }, { x, top } };
        solid.minX = x;
        solid.maxX = x + w;
        solid.minY = y;
        solid.maxY = top;
        solid.surfaceLeftY = top;
        solid.surfaceRightY = top;
        solid.collision = 1;
        solid.label = "PIENO";
        for (int cx = run.x; cx < run.x + run.w; cx++)
        {
            const int tileId =
                _levelData.terrain[run.y * _levelData.width + cx];
            if (tileId == 9 || tileId == 10 || tileId == 32 ||
                tileId == 33 || (tileId >= 43 && tileId <= 46))
                solid.label = "TETTO CASA";
        }
        addSolid(solid);
    }

    // Altezze superficie ai bordi, in frazioni di tile.
    // 2: 0->meta, 3: meta->1, 4: 1->meta, 5: meta->0,
    // 6: 0->1 ripida, 7: 1->0 ripida. Raccordi curvi:
    // 8 T52 cima salita meta->1, 9 T53 cima discesa 1->meta,
    // 10 T54 piede salita 0->meta, 11 T55 piede discesa
    // meta->0. Il bordo destro di un pezzo e' il bordo
    // sinistro del successivo: niente salti.
    auto slopeHeights = [](int collision, float& left, float& right) {
        switch (collision)
        {
        case 2: left = 0.0f; right = 0.5f; break;
        case 3: left = 0.5f; right = 1.0f; break;
        case 4: left = 1.0f; right = 0.5f; break;
        case 5: left = 0.5f; right = 0.0f; break;
        case 6: left = 0.0f; right = 1.0f; break;
        case 7: left = 1.0f; right = 0.0f; break;
        case 8: left = 0.5f; right = 1.0f; break;
        case 9: left = 1.0f; right = 0.5f; break;
        case 10: left = 0.0f; right = 0.5f; break;
        default: left = 0.5f; right = 0.0f; break;
        }
    };

    // Altezza curva dei raccordi, stessa formula dei tile
    // T52-T55: pendenza zero sul lato piatto, pendenza dolce
    // sul lato verso la collina.
    auto connectorHeight = [](int collision, float t) {
        const float foot = 2.0f * t * t - t * t * t;
        const float top = t + t * t - t * t * t;
        switch (collision)
        {
        case 8: return 0.5f + 0.5f * top;
        case 9: return 1.0f - 0.5f * foot;
        case 10: return 0.5f * foot;
        default: return 0.5f - 0.5f * top;
        }
    };

    for (int row = 0; row < _levelData.height; row++)
    {
        for (int col = 0; col < _levelData.width; col++)
        {
            const int collision =
                _levelData.collision[row * _levelData.width + col];
            if (collision < 2 || collision > 11)
                continue;

            const float x = col * TILE;
            const float y = (_levelData.height - row - 1) * TILE;
            float leftH = 0.0f, rightH = 0.0f;
            slopeHeights(collision, leftH, rightH);

            if (collision >= 8)
            {
                // Quattro segmenti convessi seguono la curva:
                // Box2D e grounded vedono la stessa superficie
                // disegnata nel tile, senza angolo tagliato.
                constexpr int SEGMENTS = 4;
                for (int i = 0; i < SEGMENTS; i++)
                {
                    const float t0 = float(i) / SEGMENTS;
                    const float t1 = float(i + 1) / SEGMENTS;
                    const float h0 = connectorHeight(collision, t0);
                    const float h1 = connectorHeight(collision, t1);
                    Solid solid;
                    solid.vertices.push_back({ x + t0 * TILE, y });
                    solid.vertices.push_back({ x + t1 * TILE, y });
                    if (h1 > 0.0f)
                        solid.vertices.push_back(
                            { x + t1 * TILE, y + h1 * TILE });
                    if (h0 > 0.0f)
                        solid.vertices.push_back(
                            { x + t0 * TILE, y + h0 * TILE });
                    solid.minX = x + t0 * TILE;
                    solid.maxX = x + t1 * TILE;
                    solid.minY = y;
                    solid.maxY = y + std::max(h0, h1) * TILE;
                    solid.surfaceLeftY = y + h0 * TILE;
                    solid.surfaceRightY = y + h1 * TILE;
                    solid.collision = collision;
                    solid.kind = ObjectKind::Collidable;
                    solid.label = "RACCORDO";
                    addSolid(solid);
                }
                continue;
            }

            Solid solid;
            solid.vertices.push_back({ x, y });
            solid.vertices.push_back({ x + TILE, y });
            if (rightH > 0.0f)
                solid.vertices.push_back({ x + TILE, y + rightH * TILE });
            if (leftH > 0.0f)
                solid.vertices.push_back({ x, y + leftH * TILE });
            solid.minX = x;
            solid.maxX = x + TILE;
            solid.minY = y;
            solid.maxY = y + std::max(leftH, rightH) * TILE;
            solid.surfaceLeftY = y + leftH * TILE;
            solid.surfaceRightY = y + rightH * TILE;
            solid.collision = collision;
            solid.kind = ObjectKind::Collidable;
            const int tileId =
                _levelData.terrain[row * _levelData.width + col];
            const bool roofTile = tileId == 9 || tileId == 10 ||
                tileId == 32 || tileId == 33 ||
                (tileId >= 43 && tileId <= 46);
            solid.label = roofTile ? "TETTO CASA"
                : (collision >= 6 ? "PENDENZA RIPIDA"
                                  : "PENDENZA DOLCE");
            addSolid(solid);
        }
    }

    // Bordi invisibili del livello: non si esce dalla mappa.
    for (float edgeX : { -1.0f, _levelData.width * TILE })
    {
        Solid wall;
        wall.vertices = { { edgeX, 0.0f }, { edgeX + 1.0f, 0.0f },
                          { edgeX + 1.0f, 9.0f }, { edgeX, 9.0f } };
        wall.minX = edgeX;
        wall.maxX = edgeX + 1.0f;
        wall.minY = 0.0f;
        wall.maxY = 9.0f;
        wall.surfaceLeftY = 9.0f;
        wall.surfaceRightY = 9.0f;
        wall.collision = 1;
        wall.label = "BORDO LIVELLO";
        addSolid(wall);
    }

    // Collider speciali (porte, cancelli, muri interattivi) configurati nel JSON.
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || object.type != "collision-box" ||
            !object.visible || object.width <= 0.0f || object.height <= 0.0f)
            continue;
        Solid solid;
        solid.vertices = {
            { object.x, object.y },
            { object.x + object.width, object.y },
            { object.x + object.width, object.y + object.height },
            { object.x, object.y + object.height }
        };
        solid.minX = object.x;
        solid.maxX = object.x + object.width;
        solid.minY = object.y;
        solid.maxY = object.y + object.height;
        solid.surfaceLeftY = solid.maxY;
        solid.surfaceRightY = solid.maxY;
        solid.collision = 99;
        solid.kind = ObjectKind::Collidable;
        solid.label = object.label.empty() ? object.id : object.label;
        addSolid(solid);
    }

    // Pezzi del grande enigma, sparsi lungo il percorso: prima
    // esplori e raccogli, poi ragionamenti al mulino.

    LOG_INFO(false, "Livello JSON caricato: solidi=", _solids.size(),
             " tile=", _levelData.width, "x", _levelData.height);
}

void PlatformLevelScene::createPlayerBody(float feetX, float feetY,
                                          b2Vec2 velocity)
{
    // Capsula dinamica, attrito zero cosi' non si incastra ai muri.
    // Resta dritto azzerando la velocita' angolare a ogni update:
    // questa versione di Box2D non ha il campo per bloccarla.
    const FormSpec form = formSpec(_animal);
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = { feetX, feetY + form.halfH };
    _player = b2CreateBody(_world, &bodyDef);

    b2Capsule capsule;
    capsule.center1 = { 0.0f, form.centerOffset };
    capsule.center2 = { 0.0f, -form.centerOffset };
    capsule.radius = form.radius;
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 1.0f;
    shapeDef.material.friction = 0.0f;
    shapeDef.material.restitution = 0.0f;
    b2CreateCapsuleShape(_player, &shapeDef, &capsule);

    b2Body_SetLinearVelocity(_player, velocity);
    b2Body_SetAngularVelocity(_player, 0.0f);
}

bool PlatformLevelScene::tryTransform()
{
    const bool targetAnimal = !_animal;
    const FormSpec oldForm = formSpec(_animal);
    const FormSpec newForm = formSpec(targetAnimal);
    const b2Vec2 pos = b2Body_GetPosition(_player);
    const b2Vec2 vel = b2Body_GetLinearVelocity(_player);
    const float feetY = pos.y - oldForm.halfH;

    // Tornare Coccode sotto una piattaforma non deve incastrarlo:
    // se la nuova capsula toccherebbe un solido, resto pollo.
    // Il pavimento sotto i piedi non conta, i piedi non si muovono.
    if (!targetAnimal)
    {
        const float left = pos.x - newForm.radius;
        const float right = pos.x + newForm.radius;
        const float headY = feetY + newForm.halfH * 2.0f;
        for (const Solid& p : _solids)
        {
            const bool overlapX = right > p.minX + 0.01f && left < p.maxX - 0.01f;
            if (!overlapX || headY <= p.minY + 0.01f)
                continue;
            const float top = surfaceYAt(p, std::clamp(pos.x, p.minX, p.maxX));
            if (top > feetY + 0.3f)
            {
                toastConfigured("toast_no_space");
                LOG_WARNING(false, "Trasformazione rimandata, blocco=", p.label);
                return false;
            }
        }
    }

    b2DestroyBody(_player);
    _animal = targetAnimal;
    b2Vec2 newVel = vel;
    if (_animal) // il salto in corso si interrompe
    {
        newVel.y = std::min(newVel.y, 0.0f);
        _coyote = 0.0f;
        _gliding = false;
    }
    createPlayerBody(pos.x, feetY, newVel);
    _penetration = 0.0f;
    _particles.burst(pos.x * PPM, -pos.y * PPM, 26, CREAM, 170, 4, 200);
    toastConfigured(_animal ? "toast_form_chicken" : "toast_form_coccode");
    LOG_INFO(false, "Forma ", _animal ? "POLLO" : "COCCODE",
             " halfH=", newForm.halfH, " raggio=", newForm.radius,
             " piedi=(", pos.x, ",", feetY, ")");
    return true;
}

void PlatformLevelScene::refreshGroundState(b2Vec2 pos, b2Vec2 vel)
{
    const FormSpec form = formSpec(_animal);
    const float feet = pos.y - form.halfH;
    _grounded = false;
    _wallDir = 0;

    for (const Solid& p : _solids)
    {
        const bool overlapX = pos.x > p.minX - form.radius * 0.35f &&
                              pos.x < p.maxX + form.radius * 0.35f;
        if (overlapX)
        {
            const float surfaceY = surfaceYAt(p, pos.x);
            if (feet >= surfaceY - 0.01f &&
                feet <= surfaceY + GROUND_SKIN + 0.04f && vel.y <= 0.6f)
                _grounded = true;
        }

        // Wall-jump solo contro pareti piene, non sulle pendenze.
        if (p.collision != 1)
            continue;
        const bool overlapY = pos.y + form.halfH > p.minY + 0.05f &&
                              feet < p.maxY - 0.05f;
        if (overlapY && std::fabs(pos.x + form.radius - p.minX) < 0.12f)
            _wallDir = 1;
        if (overlapY &&
            std::fabs(pos.x - form.radius - p.maxX) < 0.12f)
            _wallDir = -1;
    }
}

float PlatformLevelScene::resolveGroundPenetration(float previousX,
                                                   float previousFeetY,
                                                   float previousVelY)
{
    // Garanzia visiva: i piedi non stanno mai sotto la superficie
    // su cui Coccode stava cadendo o appoggiando, anche obliqua.
    // Il confronto usa la superficie alla x precedente, cosi'
    // salendo una collina non viene scambiato per compenetrazione.
    const FormSpec form = formSpec(_animal);
    b2Vec2 pos = b2Body_GetPosition(_player);
    b2Vec2 vel = b2Body_GetLinearVelocity(_player);
    const float feet = pos.y - form.halfH;

    const Solid* best = nullptr;
    float bestSurfaceY = 0.0f;
    float bestPenetration = 0.0f;
    for (const Solid& p : _solids)
    {
        const bool overlapX = pos.x > p.minX - form.radius * 0.35f &&
                              pos.x < p.maxX + form.radius * 0.35f;
        if (!overlapX)
            continue;
        const float surfaceY = surfaceYAt(p, pos.x);
        const float previousSurfaceY = surfaceYAt(p, previousX);
        const bool cameFromAbove =
            previousFeetY >= previousSurfaceY - 0.04f;
        const bool fallingOrResting = previousVelY <= 0.6f && vel.y <= 0.6f;
        const float penetration = surfaceY - feet;
        if (cameFromAbove && fallingOrResting &&
            penetration > 0.001f && penetration <= 0.60f &&
            penetration > bestPenetration)
        {
            best = &p;
            bestSurfaceY = surfaceY;
            bestPenetration = penetration;
        }
    }

    if (!best)
        return 0.0f;

    pos.y = bestSurfaceY + form.halfH + GROUND_SKIN;
    b2Body_SetTransform(_player, pos, b2Body_GetRotation(_player));
    if (vel.y < 0.0f)
        vel.y = 0.0f;
    b2Body_SetLinearVelocity(_player, vel);
    b2Body_SetAngularVelocity(_player, 0.0f);

    if (bestPenetration > 0.05f)
        LOG_WARNING(false, "Compenetrazione corretta: profondita=",
                    bestPenetration, " superficie=", best->label,
                    " forma=", _animal ? "POLLO" : "COCCODE");
    return bestPenetration;
}

void PlatformLevelScene::respawn(const char* why)
{
    const FormSpec form = formSpec(_animal);
    b2Body_SetTransform(_player,
                        { _respawnX, _respawnFeetY + form.halfH },
                        b2Body_GetRotation(_player));
    b2Body_SetLinearVelocity(_player, { 0.0f, 0.0f });
    b2Body_SetAngularVelocity(_player, 0.0f);
    _camX = std::clamp(_respawnX, 0.0f, 22.0f);
    _camY = 4.5f;
    _gliding = false;
    _airBlend = 0.0f;
    _glideBlend = 0.0f;
    _squash = 0.0f;
    _coyote = 0.0f;
    _grounded = false;
    _wasGrounded = false;
    _penetration = 0.0f;
    LOG_INFO(false, "Respawn (", why, ") piedi x=", _respawnX,
             " y=", _respawnFeetY,
             _checkpointActive ? " checkpoint" : " spawn");
}

// --- Scena esplorabile + grande enigma a fiammiferi ---
// Ogni livello funziona cosi': scena del villaggio da
// esplorare, hotspot da esaminare con E o click, dialoghi,
// piume indizio nascoste, obiettivo sempre visibile e un solo
// grande enigma matematico a fiammiferi, coerente con la
// storia delle uova rubate. Niente minigiochi tecnici.
namespace
{
    // Schermata enigma: testo a sinistra, fiammiferi a destra,
    // bottoni in alto. Stessi rettangoli per disegno e mouse.
    float boardX(float u, float centerX, float size) { return centerX + (u - 0.5f) * size; }
    float boardY(float v, float topY, float size) { return topY - v * size; }

    bool inside(float mx, float my, float x, float y, float w, float h)
    {
        return mx >= x && mx <= x + w && my >= y && my <= y + h;
    }

    // Bottone nostro: legno, ottone e colori del villaggio.
    void puzzleButton(SDL_Renderer* r, float x, float y, float w, float h,
                      const std::string& label, Col fill, Col ink,
                      float radius, float textScale, float textOffsetY,
                      float shadowOffsetX, float shadowOffsetY,
                      float borderWidth, float innerInset, float innerBorderWidth,
                      Col shadowColor, Col borderColor, Col innerColor,
                      float shadowOpacity, float innerOpacity, bool hover = false)
    {
        if (hover)
            fill = mix(fill, WHITE, 0.22f);
        shadowColor.a = Uint8(std::clamp(shadowOpacity, 0.0f, 1.0f) * 255.0f);
        innerColor.a = Uint8(std::clamp(innerOpacity, 0.0f, 1.0f) * 255.0f);
        roundedRect(r, x + shadowOffsetX, y + shadowOffsetY, w, h,
                    radius, shadowColor);
        roundedRect(r, x, y, w, h, radius, fill);
        rectOutline(r, x, y, w, h, borderColor,
                    hover ? borderWidth + 2.0f : borderWidth);
        rectOutline(r, x + innerInset, y + innerInset,
                    w - innerInset * 2.0f, h - innerInset * 2.0f,
                    innerColor, innerBorderWidth);
        textCenter(r, x + w / 2, y + h / 2 + textOffsetY, label, ink, textScale);
    }

    // Piuma indizio: piuma verde petrolio, come la coda di
    // Coccode. Si trova esaminando gli hotspot e si spende
    // per i suggerimenti dell'enigma.
    void featherIcon(SDL_Renderer* r, float cx, float cy, float s,
                     bool full)
    {
        (void)full;
        interiorSprite(r, 13, cx - s / 2, cy - s / 2, s, s);
    }

    // Un fiammifero: bastoncino di legno chiaro, testa rossa.
    struct MatchSeg { float x1, y1, x2, y2; };

    void drawMatch(SDL_Renderer* r, const MatchSeg& m, bool ghost,
                   bool lifted, bool highlighted = false)
    {
        // Fiammifero sprite PNG ruotato sul segmento: testa
        // rossa a (x1,y1), bastoncino verso (x2,y2).
        const float lift = lifted ? -8.0f : 0.0f;
        const float cx = (m.x1 + m.x2) / 2.0f;
        const float cy = (m.y1 + m.y2) / 2.0f + lift;
        const float len = std::hypot(m.x2 - m.x1, m.y2 - m.y1);
        const float angle = -std::atan2(m.y2 - m.y1, m.x2 - m.x1) *
                            57.29578f;
        auto drawSprite = [&](const char* id, float h) {
            Sprite* sp = cachedSprite(id);
            if (sp)
                sp->render(r, RectF(cx - len / 2, cy - h / 2, len, h),
                           [](const Vec2Df& p) { return p; },
                           Point(1, 1), angle, SDL_FLIP_NONE);
        };
        if (highlighted)
            drawSprite("match_glow", 42.0f);
        drawSprite(ghost ? "match_ghost" : "match", 32.0f);
    }

    float distToSeg(float px, float py, const MatchSeg& m)
    {
        return match_input::distanceToSeg(
            px, py, { m.x1, m.y1, m.x2, m.y2 });
    }





    int pickSlotAt(const std::vector<MatchSeg>& slots,
                   float centerX, float centerY)
    {
        std::vector<match_input::Seg> converted;
        converted.reserve(slots.size());
        for (const MatchSeg& m : slots)
            converted.push_back({ m.x1, m.y1, m.x2, m.y2 });
        return match_input::nearestSlot(converted, centerX, centerY);
    }

    void setPuzzleCursor(bool hand)
    {
        static SDL_Cursor* arrow =
            SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
        static SDL_Cursor* handCursor =
            SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND);
        SDL_SetCursor(hand && handCursor ? handCursor : arrow);
    }

    // Segmenti di una cifra, stile fiammiferi: 0 alto, 1 alto
    // destra, 2 basso destra, 3 basso, 4 basso sinistra,
    // 5 alto sinistra, 6 centro.
    MatchSeg digitSeg(float x, float y, int seg)
    {
        const float w = 92.0f, h = 176.0f, mid = y + h / 2;
        switch (seg)
        {
        case 0: return { x, y, x + w, y };
        case 1: return { x + w, y, x + w, mid };
        case 2: return { x + w, mid, x + w, y + h };
        case 3: return { x, y + h, x + w, y + h };
        case 4: return { x, mid, x, y + h };
        case 5: return { x, y, x, mid };
        default: return { x, mid, x + w, mid };
        }
    }

    bool digitHas(int digit, int seg)
    {
        static const int MASKS[10] = {
            0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
        };
        return (MASKS[digit] >> seg) & 1;
    }

    // Il conto unico. L'ordine dei fiammiferi e delle
    // posizioni fantasma e' quello di MatchPuzzle.h.

}

const LevelObjectData* PlatformLevelScene::findObject(const std::string& id) const
{
    for (const auto& object : _levelData.objects)
        if (object.id == id) return &object;
    return nullptr;
}

const LevelObjectData* PlatformLevelScene::findPuzzleSlot(int stateIndex) const
{
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "match-slot" &&
            object.stateIndex == stateIndex)
            return &object;
    return nullptr;
}

int PlatformLevelScene::puzzleSlotCount() const
{
    int count = 0;
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "match-slot")
            count = std::max(count, object.stateIndex + 1);
    return count;
}

const LevelObjectData* PlatformLevelScene::hotspotAt(int index) const
{
    if (index < 0) return nullptr;
    int current = 0;
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || object.type != "hotspot" || !object.visible)
            continue;
        if (current++ == index) return &object;
    }
    return nullptr;
}

float PlatformLevelScene::houseObjectX(const std::string& id) const
{
    const LevelObjectData* object = findObject(id);
    if (!object) throw std::runtime_error("Oggetto livello mancante: " + id);
    return object->x;
}

float PlatformLevelScene::houseObjectY(const std::string& id) const
{
    const LevelObjectData* object = findObject(id);
    if (!object) throw std::runtime_error("Oggetto livello mancante: " + id);
    return object->y;
}

bool PlatformLevelScene::nearPuzzleStation() const
{
    const LevelObjectData* station = findObject("puzzle_station");
    if (!station) return false;
    const b2Vec2 pos = b2Body_GetPosition(_player);
    const float feetY = pos.y - formSpec(_animal).halfH;
    return std::fabs(pos.x - station->x) < station->width &&
           std::fabs(feetY - station->y) < station->height;
}

int PlatformLevelScene::nearestHotspot() const
{
    const b2Vec2 pos = b2Body_GetPosition(_player);
    const float feetY = pos.y - formSpec(_animal).halfH;
    int best = -1;
    int index = 0;
    float bestDist = 1.05f;
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || object.type != "hotspot" || !object.visible)
            continue;
        const float d = std::fabs(pos.x - object.x);
        if (d < bestDist && std::fabs(feetY - object.y) < 1.1f)
        {
            bestDist = d;
            best = index;
        }
        ++index;
    }
    return best;
}

void PlatformLevelScene::openDialogue(const std::string& name,
                                      const std::string& line1,
                                      const std::string& line2)
{
    _dialogueName = name;
    _dialogueLine1 = line1;
    _dialogueLine2 = line2;
    _dialogueOpen = true;
    b2Body_SetLinearVelocity(_player, { 0.0f, 0.0f });
}

// Esaminare un hotspot: descrizione, indizio, dialogo con gli
// animali (capiti solo in forma pollo) e piume nascoste.
void PlatformLevelScene::examineHotspot(int index)
{
    const LevelObjectData* hotspot = hotspotAt(index);
    if (!hotspot || index >= 7) return;
    _examined[index] = true;

    std::string line1 = hotspot->dialogueLine1;
    std::string line2 = hotspot->dialogueLine2;
    if (_animal)
    {
        if (!hotspot->dialogueAltLine1.empty()) line1 = hotspot->dialogueAltLine1;
        if (!hotspot->dialogueAltLine2.empty()) line2 = hotspot->dialogueAltLine2;
    }

    if (hotspot->id == "hotspot_mill" && _hasKey && !hotspot->dialogueKeyLine2.empty())
        line2 = hotspot->dialogueKeyLine2;

    if (hotspot->id == "hotspot_gate")
    {
        if (_gateUnlocked)
        {
            line1 = hotspot->dialogueOpenLine1;
            line2 = hotspot->dialogueOpenLine2;
        }
        else if (_hasKey && !_animal && !hotspot->dialogueKeyLine2.empty())
            line2 = hotspot->dialogueKeyLine2;
        else if (_hasKey && _animal)
        {
            _gateUnlocked = true;
            _hasKey = false;
            for (auto it = _solids.begin(); it != _solids.end(); ++it)
                if (it->label == "CANCELLO MULINO")
                {
                    b2DestroyBody(it->body);
                    _solids.erase(it);
                    break;
                }
            toastConfigured("toast_gate_open");
            line1 = hotspot->dialogueFoundLine1;
            line2 = hotspot->dialogueFoundLine2;
        }
    }

    if (hotspot->id == "hotspot_duck" && _animal)
        _matchFound[2] = true;

    const int feather = hotspot->stateIndex;
    if (feather >= 0 && feather < 4 && _animal && !_piumaFound[feather])
    {
        _piumaFound[feather] = true;
        _piume++;
        if (!hotspot->dialogueFoundLine2.empty())
            line2 = hotspot->dialogueFoundLine2;
        LOG_INFO(false, "Piuma indizio trovata, totale=", _piume);
    }
    openDialogue(hotspot->label, line1, line2);
}

int PlatformLevelScene::cluesFound() const
{
    int n = 0;
    for (bool f : _matchFound) n += f;
    return n;
}


void PlatformLevelScene::openPuzzle()
{
    const LevelObjectData* station = findObject("puzzle_station");
    if (!station) throw std::runtime_error("Oggetto puzzle_station mancante nel JSON");
    if (!_animal)
    {
        openDialogue(station->dialogueTitle, station->dialogueLine1,
                     station->dialogueLine2);
        return;
    }
    int n = 0;
    for (bool f : _matchFound) n += f;
    if (!_puzzle.solved() && n < 4)
    {
        std::string progress = station->dialogueAltLine2;
        const std::string token = "{count}";
        const auto pos = progress.find(token);
        if (pos != std::string::npos) progress.replace(pos, token.size(), std::to_string(n));
        openDialogue(station->dialogueTitle, station->dialogueAltLine1, progress);
        return;
    }
    _puzzleOpen = true;
    _puzzleResult = 0;
    _dragMatch = -1;
}

void PlatformLevelScene::closePuzzle()
{
    _puzzleOpen = false;
    _dragMatch = -1;
    setPuzzleCursor(false);
}

void PlatformLevelScene::checkPuzzleAdvance()
{
    if (!_puzzle.advanceFree())
        return;
    if (_puzzle.solved())
    {
        _hasKey = true;
        toastConfigured("toast_key_obtained");
        LOG_INFO(false, "Enigma 001 risolto, chiave ottenuta, punti=", _punti);
    }
}
// Pulsante RISPONDI: giusto avanza, sbagliato costa punti.
void PlatformLevelScene::answerPuzzle()
{
    if (_puzzle.solved() || _puzzleResult != 0)
        return;
    if (_puzzle.correct())
    {
        _puzzleResult = 1;
        _puzzleResultTime = 0.8f;
    }
    else
    {
        _wrongAttempts++;
        _punti = std::max(15, _punti - 5);
        _puzzleResult = -1;
        _puzzleResultTime = 1.7f;
        LOG_INFO(false, "Risposta sbagliata, punti=", _punti);
    }
}





void PlatformLevelScene::puzzleMouseDown(float mx, float my, int)
{
    if (_puzzleResult != 0) return;
    const LevelObjectData* board = findObject("puzzle_board");
    if (!board) throw std::runtime_error("puzzle_board mancante nel JSON");
    auto hitButton = [&](const std::string& behavior, int stateIndex = -1) {
        for (const auto& object : _levelData.objects)
            if (object.scope == "puzzle_ui" && object.type == "ui-button" &&
                object.behavior == behavior &&
                (stateIndex < 0 || object.stateIndex == stateIndex) &&
                object.visible && inside(mx, my, object.x, object.y, object.width, object.height))
                return true;
        return false;
    };
    if (hitButton("puzzle-exit")) { closePuzzle(); return; }
    if (_puzzle.solved()) return;
    if (hitButton("puzzle-answer")) { answerPuzzle(); return; }
    if (hitButton("puzzle-reset")) { _puzzle.reset(); _moves = 0; return; }
    for (int i = 0; i < 3; i++)
        if (hitButton("puzzle-hint", i))
        {
            if (i < _hintLevel[0]) return;
            if (_piume > 0) { _piume--; _hintLevel[0]++; }
            else toastConfigured("toast_need_feather");
            return;
        }
    float best = board->interactionRange;
    for (int i = 0; i < 4; i++)
    {
        const LevelObjectData* slot = findPuzzleSlot(_puzzle.at[i]);
        if (!slot) continue;
        const float d = match_input::distanceToSeg(mx, my,
            { boardX(slot->x1, board->x, board->width), boardY(slot->y1, board->y, board->height),
              boardX(slot->x2, board->x, board->width), boardY(slot->y2, board->y, board->height) });
        if (d < best) { best = d; _dragMatch = i; }
    }
}
void PlatformLevelScene::puzzleMouseUp(float mx, float my)
{
    if (_dragMatch < 0) return;
    const LevelObjectData* board = findObject("puzzle_board");
    if (!board) throw std::runtime_error("puzzle_board mancante nel JSON");
    int target = -1;
    float best = board->interactionVerticalRange;
    for (int i = 0; i < puzzleSlotCount(); i++)
    {
        const LevelObjectData* slot = findPuzzleSlot(i);
        if (!slot) continue;
        const float d = std::hypot(mx - boardX((slot->x1 + slot->x2) / 2, board->x, board->width),
                                   my - boardY((slot->y1 + slot->y2) / 2, board->y, board->height));
        if (d < best && !_puzzle.used(i)) { best = d; target = i; }
    }
    if (target >= 0) { _puzzle.at[_dragMatch] = target; _moves++; }
    _dragMatch = -1;
}

bool PlatformLevelScene::nearHouseDoor() const
{
    const LevelObjectData* door = findObject("house_door_anchor");
    if (!door) return false;
    const b2Vec2 pos = b2Body_GetPosition(_player);
    return !_insideHouse && !_puzzleOpen &&
           std::fabs(pos.x - door->x) < door->width &&
           std::fabs((pos.y - formSpec(_animal).halfH) - door->y) < door->height;
}

void PlatformLevelScene::enterHouse()
{
    const b2Vec2 pos = b2Body_GetPosition(_player);
    const b2Vec2 vel = b2Body_GetLinearVelocity(_player);
    _outsideX = pos.x;
    _outsideFeetY = pos.y - formSpec(_animal).halfH;
    _outsideVelX = vel.x;
    _outsideVelY = vel.y;
    b2Body_SetLinearVelocity(_player, { 0.0f, 0.0f });
    _insideHouse = true;
    _houseX = houseObjectX("house_door");
    _houseFeetY = houseObjectY("house_floor_anchor");
    _houseVy = 0.0f;
    _houseGrounded = true;
        LOG_INFO(false, "Entrato in casa da x=", _outsideX,
             " piedi y=", _outsideFeetY);
}

void PlatformLevelScene::exitHouse()
{
    _insideHouse = false;
    // Ricreo il corpo: dentro casa potresti esserti trasformato.
    b2DestroyBody(_player);
    createPlayerBody(_outsideX, _outsideFeetY,
                     { _outsideVelX, _outsideVelY });
        LOG_INFO(false, "Uscito dalla casa, torno x=", _outsideX,
             " piedi y=", _outsideFeetY);
}

void PlatformLevelScene::updateHouse(float dt)
{
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    _moveInput = 0.0f;
    if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT])  _moveInput -= 1.0f;
    if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) _moveInput += 1.0f;
    _jumpHeld = k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_W] ||
                k[SDL_SCANCODE_UP];
    _jumpPressed = _jumpHeld && !_jumpWasHeld;
    _jumpWasHeld = _jumpHeld;

    if (_moveInput != 0.0f)
        _dir = _moveInput > 0.0f ? 1 : -1;
    const float floorY = houseObjectY("house_floor_anchor");
    const LevelObjectData* table = findObject("house_table");
    const LevelObjectData* bounds = findObject("house_room_bounds");
    if (!table || !bounds)
        throw std::runtime_error("Oggetti house_table/house_room_bounds mancanti nel JSON");
    const float tableX = table->x;
    const float tableHalfWidth = table->width * 0.5f;
    const float tableTop = table->y - table->height;
    const float oldX = _houseX;
    _houseX = std::clamp(_houseX + _moveInput * (_animal ? 150.0f : 230.0f) * dt,
                         bounds->x, bounds->x + bounds->width);
    const bool over = std::fabs(_houseX - tableX) < tableHalfWidth;
    if (!_animal && over && _houseFeetY > tableTop + 1.0f)
    {
        _houseX = std::fabs(oldX - tableX) >= tableHalfWidth ? oldX
                : tableX + (oldX < tableX ? -tableHalfWidth : tableHalfWidth);
    }
    const bool onTable = std::fabs(_houseX - tableX) < tableHalfWidth &&
                         _houseFeetY <= tableTop + 1.0f;
    if (_houseGrounded && _houseFeetY < floorY && !onTable)
        _houseGrounded = false;
    if (_moveInput != 0.0f && _houseGrounded)
        _walk += dt * 9.0f;
    _runBlend += ((_moveInput != 0.0f && _houseGrounded ? 0.65f : 0.0f) -
                  _runBlend) * std::min(1.0f, dt * 10.0f);

    if (!_animal && _jumpPressed && _houseGrounded)
    {
        _houseVy = -430.0f;
        _houseGrounded = false;
        _squash = -0.55f;
    }
    if (!_houseGrounded)
    {
        _houseVy += 900.0f * dt;
        _houseFeetY += _houseVy * dt;
        const float ground = std::fabs(_houseX - tableX) < tableHalfWidth &&
                             _houseVy > 0 && _houseFeetY - _houseVy * dt <= tableTop + 1.0f
                             ? tableTop : floorY;
        if (_houseFeetY >= ground)
        {
            _houseFeetY = ground;
            _houseVy = 0.0f;
            _houseGrounded = true;
            _squash = 0.55f;
        }
    }
    _airBlend += ((_houseGrounded ? 0.0f : 1.0f) - _airBlend) *
                 std::min(1.0f, dt * 13.0f);
    _glideBlend = 0.0f;
    _gliding = false;
    _grounded = _houseGrounded;

    const LevelObjectData* tableMatch = findObject("house_matchstick");
    if (_animal && !_matchFound[3] && tableMatch &&
        _houseFeetY >= tableMatch->y &&
        std::fabs(_houseX - tableMatch->x) < tableMatch->range)
    {
        _matchFound[3] = true;
        toastConfigured("toast_beak_pickup");
    }
}

// Sprite a fotogrammi in striscia: assets/fx/<nome>.png.
static void art(SDL_Renderer* r, const char* name, int frame, int frames,
                float x, float y, float w, float h, double angle = 0.0)
{
    static std::map<std::string, SDL_Texture*> cache;
    SDL_Texture*& t = cache[name];
    if (!t) t = IMG_LoadTexture(r, (std::string("assets/fx/") + name + ".png").c_str());
    int tw = 0, th = 0;
    if (!t || SDL_QueryTexture(t, nullptr, nullptr, &tw, &th)) return;
    const SDL_Rect src{ tw / frames * (frame % frames), 0, tw / frames, th };
    const SDL_FRect dst{ x, y, w, h };
    SDL_RenderCopyExF(r, t, &src, &dst, angle, nullptr, SDL_FLIP_NONE);
}

// Sprite di assets/art ingrandito di k volte, appoggiato in basso al centro.
static void pix(SDL_Renderer* r, const std::string& name, float cx, float bottom,
                int k = 2, double angle = 0.0)
{
    static std::map<std::string, SDL_Texture*> cache;
    SDL_Texture*& t = cache[name];
    if (!t) t = IMG_LoadTexture(r, ("assets/art/" + name + ".png").c_str());
    int w = 0, h = 0;
    if (!t || SDL_QueryTexture(t, nullptr, nullptr, &w, &h)) return;
    const SDL_Rect d{ int(std::floor(cx)) - w * k / 2, int(std::floor(bottom)) - h * k, w * k, h * k };
    SDL_RenderCopyEx(r, t, nullptr, &d, angle, nullptr, SDL_FLIP_NONE);
}

// Acqua calma: velo azzurro e pochi riflessi che scorrono piano.
static void water(SDL_Renderer* r, float x, float y, float w, float h, float time,
                   Col primary, Col secondary, Col highlight)
{
    primary.a = 190;
    secondary.a = 130;
    highlight.a = 230;
    draw::rect(r, x, y, w, h, primary);
    draw::rect(r, x, y + h * 0.55f, w, h * 0.45f, secondary);
    draw::rect(r, x, y, w, 2, highlight);
    highlight.a = 120;
    for (int i = 0; i < int(w / 24); i++)
    {
        const float dx = std::fmod(i * 37.0f + time * 10.0f, w - 14.0f);
        const float dy = 8.0f + float((i * 13) % std::max(1, int(h) - 16));
        draw::rect(r, x + dx, y + dy, 12, 2, highlight);
    }
}

// Mappa di luce: buio d'ambiente piu' aloni, moltiplicata sulla stanza.
struct Light { float x, y, radius; Uint8 r, g, b; };
static void lighting(SDL_Renderer* r, const std::vector<Light>& lights)
{
    static SDL_Texture* map = nullptr;
    static SDL_Texture* glow = nullptr;
    if (!glow)
    {
        SDL_Surface* sf = SDL_CreateRGBSurfaceWithFormat(0, 128, 128, 32, SDL_PIXELFORMAT_RGBA32);
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++)
            {
                const float d = std::hypot(x - 63.5f, y - 63.5f) / 64.0f;
                const float a = d < 1 ? (1 - d) * (1 - d) : 0;
                static_cast<Uint32*>(sf->pixels)[y * 128 + x] =
                    SDL_MapRGBA(sf->format, 255, 255, 255, Uint8(a * 255));
            }
        glow = SDL_CreateTextureFromSurface(r, sf);
        SDL_FreeSurface(sf);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        map = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 1280, 720);
        if (map) SDL_SetTextureBlendMode(map, SDL_BLENDMODE_MOD);
    }
    if (!map || SDL_SetRenderTarget(r, map)) return;
    SDL_SetRenderDrawColor(r, 112, 104, 140, 255);
    SDL_RenderClear(r);
    for (const Light& l : lights)
    {
        SDL_SetTextureColorMod(glow, l.r, l.g, l.b);
        const SDL_FRect d{ l.x - l.radius, l.y - l.radius, l.radius * 2, l.radius * 2 };
        SDL_RenderCopyF(r, glow, nullptr, &d);
    }
    SDL_SetRenderTarget(r, nullptr);
    SDL_RenderCopy(r, map, nullptr, nullptr);
}

void PlatformLevelScene::toastConfigured(const std::string& id)
{
    for (const auto& object : _levelData.objects)
        if (object.scope == "world_ui" && object.type == "ui-message" &&
            object.id == id && object.visible)
        {
            toast(object.label);
            return;
        }
    _toast.clear();
    _toastTime = 0.0f;
}

void PlatformLevelScene::renderHouseInterior(SDL_Renderer* r)
{
    auto colorFromHex = [](const std::string& value) {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };
    const float FLOOR_Y = houseObjectY("house_floor_anchor");
    const LevelObjectData* lampObject = findObject("house_lamp");
    const float sway = lampObject
        ? std::sin(_time * lampObject->speed) * lampObject->range : 0.0f;
    // Anche l'interno della casa e' composto da istanze JSON con scope dedicato.
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "house_interior" || !object.visible) continue;
        if (object.condition == "match_not_found" && _matchFound[3]) continue;

        if (object.type == "rect")
        {
            const char* hex = object.color.c_str();
            const unsigned long rgb = std::strtoul(
                object.color.size() && object.color[0] == '#' ? hex + 1 : hex,
                nullptr, 16);
            draw::rect(r, object.x, object.y, object.width, object.height,
                Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                     Uint8(rgb & 255), 255 });
        }
        else if (object.type == "repeat-pix")
        {
            for (int i = 0; i < std::max(1, object.repeatX); ++i)
                pix(r, object.asset, object.x + i * object.spacing,
                    object.y, std::max(1, static_cast<int>(std::round(object.scale))),
                    object.rotation);
        }
        else if (object.type == "pix")
        {
            float x = object.x;
            if (object.behavior == "sway")
                x += std::sin(_time * object.speed) * object.range;
            std::string asset = object.asset;
            if (object.behavior == "animated-fire")
                asset += std::to_string(static_cast<int>(_time * object.speed) % 6);
            pix(r, asset, x, object.y,
                std::max(1, static_cast<int>(std::round(object.scale))),
                object.rotation);
        }
        else if (object.type == "line")
        {
            const char* hex = object.color.c_str();
            const unsigned long rgb = std::strtoul(
                object.color.size() && object.color[0] == '#' ? hex + 1 : hex,
                nullptr, 16);
            line(r, object.x, object.y, object.x + object.width,
                 object.y + object.height,
                 Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                      Uint8(rgb & 255), 255 }, object.scale);
        }
    }
    const float side = std::clamp((_houseX - houseObjectX("house_fireplace")) * 0.08f, -24.0f, 0.0f);
    draw::rect(r, _houseX - 24 + side, _houseFeetY - 2, 48, 5, Col{ 20, 10, 8, 80 });
    coccode_actor::State actor;
    actor.time = _time;
    actor.walk = _walk;
    actor.dir = _dir;
    actor.run = _runBlend;
    actor.air = _airBlend;
    actor.squash = _squash;
    actor.grounded = _houseGrounded;

    actor.animal = _animal;
    coccode_actor::drawCoccode(r, _houseX, _houseFeetY, 96.0f, actor, 64.0f);
    std::vector<Light> interiorLights;
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "house_interior" || object.type != "light" || !object.visible)
            continue;
        const LevelObjectData* parent = object.parent.empty()
            ? nullptr : findObject(object.parent);
        float x = (parent ? parent->x : 0.0f) + object.x;
        const float y = (parent ? parent->y : 0.0f) + object.y;
        if (object.behavior == "sway")
            x += std::sin(_time * object.speed) * object.range;
        float radius = object.width;
        if (object.behavior == "flicker")
            radius *= 1.0f + std::sin(_time * object.speed) * object.range;
        const char* hex = object.color.c_str();
        const unsigned long rgb = std::strtoul(
            object.color.size() && object.color[0] == '#' ? hex + 1 : hex,
            nullptr, 16);
        interiorLights.push_back({ x, y, radius,
            Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255), Uint8(rgb & 255) });
    }
    lighting(r, interiorLights);

    if (_toastTime > 0.0f)
        for (const auto& object : _levelData.objects)
        {
            if (object.scope != "house_interior" || !object.visible) continue;
            if (object.type == "ui-panel" && object.behavior == "toast-panel")
            {
                Col color = colorFromHex(object.color);
                color.a = Uint8(std::clamp(object.opacity, 0.0f, 1.0f) * 255.0f);
                roundedRect(r, object.x, object.y, object.width, object.height,
                            object.range, color);
            }
            else if (object.type == "ui-text" && object.behavior == "toast-text")
                textCenter(r, object.x, object.y, _toast,
                           colorFromHex(object.color), object.scale);
        }
    const LevelObjectData* promptStyle = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.scope == "house_interior" && object.type == "ui-prompt" &&
            object.behavior == "house-interaction" && object.visible)
        { promptStyle = &object; break; }
    if (promptStyle)
        for (const auto& target : _levelData.objects)
        {
            if (target.scope != "house_interior" || target.behavior != "prompt" ||
                !target.visible) continue;
            const float range = target.interactionRange;
            if (std::fabs(_houseX - target.x) >= range) continue;
            Col panelColor = colorFromHex(promptStyle->color);
            panelColor.a = Uint8(std::clamp(promptStyle->opacity, 0.0f, 1.0f) * 255.0f);
            const float y = FLOOR_Y - target.promptHeight - promptStyle->promptHeight +
                            promptStyle->offsetY;
            roundedRect(r, target.x + promptStyle->offsetX, y,
                        promptStyle->width, promptStyle->height,
                        promptStyle->thickness, panelColor);
            textCenter(r, target.x + promptStyle->offsetX + promptStyle->width * 0.5f,
                       y + promptStyle->height * 0.265f, promptStyle->label,
                       colorFromHex(promptStyle->color2), promptStyle->scale);
            break;
        }
}

float PlatformLevelScene::groundY(float x) const
{
    float best = 0.0f;
    for (const Solid& s : _solids)
    {
        if (x < s.minX || x > s.maxX || s.label == "BORDO LIVELLO" || s.label == "CANCELLO MULINO")
            continue;
        const float y = surfaceYAt(s, x);
        if (y <= 3.05f) // sopra c'e' solo il tetto
            best = std::max(best, y);
    }
    return best;
}

// Terreno stile cartone: tinte piatte e accese, contorni neri,
// erba tonda che cola sulla terra e poche sorprese in profondita'.
void PlatformLevelScene::renderGround(SDL_Renderer* r, float scale)
{
    auto SX = [&](float wx) { return (wx - _camX) * scale + 640.0f; };
    auto SY = [&](float wy) { return 360.0f - (wy - _camY) * scale; };
    const auto& terrainStyle = _levelData.terrainStyle;
    auto colorFromHex = [](const std::string& value) {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };
    const Col ink = colorFromHex(terrainStyle.outlineColor);
    const Col groundColor = colorFromHex(terrainStyle.groundColor);
    const Col bandColor = colorFromHex(terrainStyle.groundBandColor);
    const Col grassColor = colorFromHex(terrainStyle.grassColor);
    const Col grassHighlightColor = colorFromHex(terrainStyle.grassHighlightColor);
    constexpr int STEP = 2;
    constexpr int N = 1280 / STEP;
    float top[N], bottom[N];
    bool grass[N];
    const LevelObjectData* worldBounds = findObject("mulino_world_bounds");
    if (!worldBounds) throw std::runtime_error("mulino_world_bounds mancante nel JSON");
    const float worldRight = worldBounds->x + worldBounds->width;
    for (int i = 0; i < N; i++)
    {
        const float wx = _camX + (i * STEP - 640.0f) / scale;
        top[i] = std::floor(SY(groundY(std::clamp(wx, 0.01f, worldRight - 0.01f))));
        const float u = wx / terrainStyle.dripCellScale;
        const int cell = int(std::floor(u));
        const float t = (u - cell) * 2.0f - 1.0f;
        const float len = terrainStyle.dripMin +
                          hash01(cell + 300) * terrainStyle.dripRange;
        const float drip = std::fabs(t) < terrainStyle.dripWidth
            ? len * std::sqrt(1.0f -
                (t / terrainStyle.dripWidth) * (t / terrainStyle.dripWidth)) : 0.0f;
        bottom[i] = top[i] + terrainStyle.grassBaseHeight + drip;
        grass[i] = wx < terrainStyle.grassGapStart ||
                   wx >= terrainStyle.grassGapEnd;
    }
    for (int i = 0; i < N; i++)
    {
        const float x = float(i * STEP);
        const float wx = _camX + (x - 640.0f) / scale;
        draw::rect(r, x, top[i], STEP, 720 - top[i], groundColor);
        const float band = std::floor(SY(terrainStyle.bandBase +
            std::sin(wx * terrainStyle.bandFrequency) * terrainStyle.bandAmplitude));
        if (band > top[i])
        {
            draw::rect(r, x, band, STEP, 720 - band, bandColor);
            draw::rect(r, x, band, STEP, terrainStyle.bandThickness, ink);
        }
    }
    // Gli oggetti nascosti nel terreno sono istanze del catalogo JSON.
    for (const auto& object : _levelData.objects)
        if (object.scope == "world" && object.type == "ground-find" && object.visible)
            pix(r, object.asset, SX(object.x), SY(object.y),
                std::max(1, static_cast<int>(std::round(object.scale))), object.rotation);
    // Prima tutto il nero, poi il verde: il contorno gira attorno alle gocce.
    for (int i = 0; i < N; i++)
    {
        if (!grass[i])
            continue;
        float lo = bottom[i], hi = top[i];
        for (int k = std::max(0, i - 2); k <= std::min(N - 1, i + 2); k++)
        {
            if (!grass[k])
                continue;
            lo = std::max(lo, bottom[k]);
            hi = std::min(hi, top[k]);
        }
        draw::rect(r, float(i * STEP), hi - 5, STEP, lo - hi + 9, ink);
    }
    for (int i = 0; i < N; i++)
    {
        if (!grass[i])
            continue;
        const float x = float(i * STEP);
        draw::rect(r, x, top[i] - 1, STEP, bottom[i] - top[i] + 1, grassColor);
        draw::rect(r, x, top[i] - 1, STEP, 6, grassHighlightColor);
    }
    // Supporti e assi del ponte sono definiti come oggetti nel JSON.
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || !object.visible) continue;
        if (object.type == "bridge-support")
        {
            const float x = SX(object.x);
            const float top = SY(object.y + object.height);
            const float bottom = SY(object.y);
            const float topInset = object.phase;
            const float outerWidth = object.thickness;
            const float innerWidth = outerWidth * std::clamp(object.parallax, 0.05f, 1.0f);
            const float outerHeight = std::max(0.0f, bottom - top - topInset);
            const float innerHeight = outerHeight * std::clamp(object.range, 0.05f, 1.0f);
            draw::rect(r, x - outerWidth * 0.5f, top + topInset, outerWidth,
                       outerHeight, colorFromHex(object.color));
            draw::rect(r, x - innerWidth * 0.5f, top + topInset, innerWidth,
                       innerHeight, colorFromHex(object.color2));
        }
        else if (object.type == "bridge")
        {
            const float step = object.spacing;
            const float outerHeight = object.range;
            const float innerHeight = object.phase;
            const Col outer = colorFromHex(object.color);
            const Col inner = colorFromHex(object.color2);
            for (float wx = object.x; wx < object.x + object.width - 0.01f; wx += step)
            {
                draw::rect(r, SX(wx), SY(object.y), step * scale + 1, outerHeight, outer);
                draw::rect(r, SX(wx) + 2, SY(object.y) + 2,
                           step * scale - 3, innerHeight, inner);
            }
        }
    }
}

void PlatformLevelScene::renderPuzzleWorld(SDL_Renderer* r, float scale)
{
    auto SX = [&](float wx) { return (wx - _camX) * scale + 640.0f; };
    auto SY = [&](float wy) { return 360.0f - (wy - _camY) * scale; };
    auto colorFromHex = [](const std::string& value) {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };

    // Oggetti, abitanti e ambiente del livello provengono dal catalogo JSON.
    const b2Vec2 at = b2Body_GetPosition(_player);
    const float feet = at.y - formSpec(_animal).halfH;
    const bool moving = std::fabs(b2Body_GetLinearVelocity(_player).x) > 0.3f || _returning;
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || !object.visible || object.id == "gate_lock") continue;
        if (object.condition == "gate_locked" && _gateOpenT >= 0.5f) continue;

        if (object.type == "pix")
        {
            float x = SX(object.x);
            float y = object.behavior == "grounded" ||
                      object.behavior == "grounded-rustle"
                ? SY(groundY(object.x)) + 2.0f
                : SY(object.y);
            if (object.behavior == "grounded-rustle" && moving &&
                std::fabs(at.x - object.x) < 0.55f &&
                std::fabs(feet - groundY(object.x)) < 0.4f)
                x += coccode_actor::rustle(_time);
            pix(r, object.asset, x, y,
                std::max(1, static_cast<int>(std::round(object.scale))),
                object.rotation);
        }
        else if (object.type == "animal" && object.behavior == "walker")
        {
            const float s = std::sin(_time * object.speed + object.phase) * 1.8f;
            const float wx = object.x + std::clamp(s, -1.0f, 1.0f) * object.range;
            const bool walking = std::fabs(s) < 1.0f;
            shadowSprite(r, SX(wx), SY(groundY(wx)) + 2.0f * _zoom,
                         (object.shadowSize > 0.0f ? object.shadowSize : 30.0f) * _zoom);
            coccode_actor::drawAnimal(r, object.asset + (walking ? "_walk" : "_idle"),
                SX(wx), SY(groundY(wx)), object.width * _zoom,
                std::cos(_time * object.speed + object.phase) >= 0 ? 1 : -1,
                _time, object.opacity);
        }
        else if (object.type == "water")
        {
            auto parseColor = [](const std::string& value) {
                const char* hex = value.c_str();
                const unsigned long rgb = std::strtoul(
                    value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
                return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                            Uint8(rgb & 255), 255 };
            };
            water(r, SX(object.x), SY(object.y),
                  object.width * scale, object.height * scale, _time * object.speed,
                  parseColor(object.color), parseColor(object.color2),
                  parseColor(object.color3));
        }
        else if (object.type == "wheel")
        {
            line(r, SX(object.x), SY(object.y),
                 SX(object.x + object.width), SY(object.y),
                 colorFromHex(object.color), object.range);
            pix(r, object.asset, SX(object.x), SY(object.y) + object.offsetY * _zoom,
                std::max(1, static_cast<int>(std::round(object.scale))),
                _time * object.speed);
        }
        else if (object.type == "pickup")
        {
            const int index = object.stateIndex;
            if (index >= 0 && !_matchFound[index])
                pix(r, object.asset, SX(object.x), SY(groundY(object.x)) + 2.0f,
                    std::max(1, static_cast<int>(std::round(object.scale))));
        }
    }

    const int hot = nearestHotspot();
    const LevelObjectData* nearest = hotspotAt(hot);
    const LevelObjectData* gateTarget = findObject("mill_gate");
    const bool gatePrompt = gateTarget && nearest == gateTarget && _hasKey && !_gateUnlocked;
    for (const auto& prompt : _levelData.objects)
    {
        if (prompt.scope != "world_ui" || prompt.type != "ui-prompt" || !prompt.visible)
            continue;
        const LevelObjectData* target = prompt.behavior == "hotspot" ? nearest :
            (prompt.parent.empty() ? nullptr : findObject(prompt.parent));
        if (!target || !target->visible) continue;
        bool show = false;
        if (prompt.behavior == "house-door")
            show = nearHouseDoor() && !_returning;
        else if (prompt.behavior == "puzzle-station")
            show = nearPuzzleStation() && !_puzzleOpen;
        else if (prompt.behavior == "mill-gate")
            show = gatePrompt && nearest == target;
        else if (prompt.behavior == "hotspot")
            show = nearest == target && !_returning && !_dialogueOpen && !_puzzleOpen &&
                   !nearHouseDoor() && !nearPuzzleStation() && !gatePrompt;
        if (!show) continue;
        const float bob = prompt.behavior == "hotspot"
            ? std::sin(_time * (prompt.speed > 0.0f ? prompt.speed : 4.0f)) * prompt.range : 0.0f;
        const float x = SX(target->x) + prompt.offsetX;
        const float y = SY(target->y) +
            (prompt.behavior == "hotspot" ? -target->height + prompt.offsetY : prompt.offsetY) + bob;
        roundedRect(r, x, y, prompt.width, prompt.height, 10,
                    Col{ 24, 24, 28, 215 });
        textCenter(r, x + prompt.width * 0.5f,
                   y + prompt.height * 0.265f, prompt.label, YELLOW, 1.8f);
    }

    const std::string objectiveCondition = _returning ? "returning"
        : _eggCollected ? "egg-collected"
        : _gateUnlocked ? "gate-unlocked"
        : _hasKey ? "has-key"
        : cluesFound() < 3 ? "need-clues" : "ready";
    const LevelObjectData* objectiveText = nullptr;
    const LevelObjectData* objectivePanel = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.scope == "world_ui" && object.visible)
        {
            if (object.type == "ui-text" && object.behavior == "objective" &&
                object.condition == objectiveCondition) objectiveText = &object;
            else if (object.type == "ui-panel" && object.behavior == "objective-panel")
                objectivePanel = &object;
            else if (object.type == "ui-sprite" && object.behavior == "egg-icon")
                interiorSprite(r, object.stateIndex, object.x, object.y, object.width, object.height);
            else if (object.type == "ui-text" && object.behavior == "egg-count")
                text(r, object.x, object.y, object.label + std::to_string(_eggCollected ? 1 : 0),
                     colorFromHex(object.color), object.scale);
            else if (object.type == "ui-icon" && object.behavior == "feather-icon")
                featherIcon(r, object.x, object.y, object.width, _piume > 0);
            else if (object.type == "ui-text" && object.behavior == "feather-count")
                text(r, object.x, object.y, object.label + std::to_string(_piume),
                     colorFromHex(object.color), object.scale);
            else if (object.type == "ui-panel" && object.behavior == "match-panel")
                roundedRect(r, object.x, object.y, object.width, object.height,
                            object.range, colorFromHex(object.color));
            else if (object.type == "ui-line" && object.behavior == "match-progress" &&
                     object.stateIndex >= 0 && object.stateIndex < 4)
                line(r, object.x, object.y, object.x + object.width, object.y + object.height,
                     colorFromHex(_matchFound[object.stateIndex] ? object.color2 : object.color),
                     object.thickness);
            else if (object.type == "ui-icon" && object.behavior == "match-found" &&
                     object.stateIndex >= 0 && object.stateIndex < 4 && _matchFound[object.stateIndex])
                roundedRect(r, object.x, object.y, object.width, object.height,
                            object.range, colorFromHex(object.color));
            else if (object.type == "ui-text" && object.behavior == "points")
                text(r, object.x, object.y, object.label + std::to_string(_punti),
                     colorFromHex(object.color), object.scale);
        }
    if (objectiveText)
    {
        if (objectivePanel)
        {
            const float width = textWidth(objectiveText->label, objectiveText->scale) +
                                objectivePanel->width * 2.0f;
            roundedRect(r, objectivePanel->x - width * 0.5f, objectivePanel->y,
                        width, objectivePanel->height, objectivePanel->range,
                        colorFromHex(objectivePanel->color));
        }
        textCenter(r, objectiveText->x, objectiveText->y, objectiveText->label,
                   colorFromHex(objectiveText->color), objectiveText->scale);
    }
}

// Riquadro dialogo in basso: nome, testo, continua con E.
void PlatformLevelScene::renderDialogue(SDL_Renderer* r)
{
    if (!_dialogueOpen) return;
    auto colorFromHex = [](const std::string& value) {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world_ui" || !object.visible) continue;
        const Col color = colorFromHex(object.color);
        if (object.type == "ui-panel" && object.behavior == "dialogue-panel")
            roundedRect(r, object.x, object.y, object.width, object.height,
                        object.range, color);
        else if (object.type == "ui-panel" && object.behavior == "dialogue-outline")
            rectOutline(r, object.x, object.y, object.width, object.height,
                        color, object.thickness);
        else if (object.type == "ui-text")
        {
            if (object.behavior == "dialogue-name")
                textCenter(r, object.x, object.y, _dialogueName, color, object.scale);
            else if (object.behavior == "dialogue-line1")
                text(r, object.x, object.y, _dialogueLine1, color, object.scale);
            else if (object.behavior == "dialogue-line2")
                text(r, object.x, object.y, _dialogueLine2, color, object.scale);
            else if (object.behavior == "dialogue-continue")
                text(r, object.x, object.y, object.label, color, object.scale);
        }
        else if (object.type == "ui-icon" && object.behavior == "dialogue-arrow")
        {
            const float bob = std::sin(_time * object.speed) * object.range;
            triangle(r, object.x - object.width * 0.5f, object.y + bob,
                     object.x + object.width * 0.5f, object.y + bob,
                     object.x, object.y + object.height + bob, color);
        }
    }
}

// Schermata enigma: a sinistra il testo con numero, punti e
// piume; a destra i fiammiferi grandi da trascinare, con
// RISPONDI, RESET ed ESCI in alto.
void PlatformLevelScene::renderPuzzle(SDL_Renderer* r)
{
    const LevelObjectData* board = findObject("puzzle_board");
    const LevelObjectData* egg = findObject("puzzle_egg");
    const LevelObjectData* slotStyle = findObject("puzzle_slot_style");
    const LevelObjectData* matchStyle = findObject("puzzle_match_style");
    if (!board || !egg || !slotStyle || !matchStyle)
        throw std::runtime_error("Configurazione tabellone/enigma incompleta nel JSON");
    auto colorFromHex = [](const std::string& value) {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "ui-panel" && object.visible)
        {
            const Col color = colorFromHex(object.color);
            if (object.behavior == "puzzle-background")
                draw::rect(r, object.x, object.y, object.width, object.height, color);
            else if (object.behavior == "puzzle-card")
                roundedRect(r, object.x, object.y, object.width, object.height,
                            object.range, color);
        }
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "ui-text" && object.visible)
        {
            if (object.behavior == "puzzle-hint-line" &&
                _hintLevel[0] >= object.requiredHints)
                textCenter(r, object.x, object.y, object.label,
                           colorFromHex(object.color), object.scale);
            else if (object.behavior == "puzzle-stats")
                textCenter(r, object.x, object.y,
                    object.label + std::to_string(_punti) + object.dialogueLine1 +
                    std::to_string(_piume), colorFromHex(object.color), object.scale);
            else if (object.behavior == "puzzle-result")
            {
                const bool show = object.condition == "solved" ? _puzzle.solved()
                    : object.condition == "correct" ? (!_puzzle.solved() && _puzzleResult > 0)
                    : object.condition == "wrong" ? (!_puzzle.solved() && _puzzleResult < 0)
                    : object.condition == "idle" ? (!_puzzle.solved() && _puzzleResult == 0) : false;
                if (show) textCenter(r, object.x, object.y, object.label,
                                     colorFromHex(object.color), object.scale);
            }
            else if (object.behavior != "puzzle-hint-line" &&
                     object.behavior != "puzzle-stats" &&
                     object.behavior != "puzzle-result" &&
                     object.behavior != "move-count")
                textCenter(r, object.x, object.y, object.label,
                           colorFromHex(object.color), object.scale);
        }
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "ui-button" && object.visible)
        {
            if ((object.behavior == "puzzle-answer" || object.behavior == "puzzle-reset") &&
                _puzzle.solved()) continue;
            const Col fill = object.behavior == "puzzle-hint" &&
                object.stateIndex < _hintLevel[0] && !object.color3.empty()
                    ? colorFromHex(object.color3) : colorFromHex(object.color);
            puzzleButton(r, object.x, object.y, object.width, object.height,
                         object.label, fill, colorFromHex(object.color2),
                         object.range, object.scale, object.promptHeight,
                         object.offsetX, object.offsetY, object.thickness,
                         object.spacing, object.phase, colorFromHex(object.shadowColor),
                         colorFromHex(object.borderColor), colorFromHex(object.innerColor),
                         object.shadowOpacity, object.innerOpacity);
        }
    for (const auto& object : _levelData.objects)
        if (object.scope == "puzzle_ui" && object.type == "ui-text" &&
            object.behavior == "move-count" && object.visible)
            text(r, object.x, object.y, object.label + std::to_string(_moves),
                 colorFromHex(object.color), object.scale);

    // Tutte le posizioni possibili, tratteggiate.
    for (int i = 0; i < puzzleSlotCount(); i++)
    {
        const LevelObjectData* slot = findObject("puzzle_slot_" + std::to_string(i));
        if (!slot) continue;
        const float x1 = boardX(slot->x1, board->x, board->width);
        const float y1 = boardY(slot->y1, board->y, board->height);
        const float x2 = boardX(slot->x2, board->x, board->width);
        const float y2 = boardY(slot->y2, board->y, board->height);
        for (int d = 0; d < slotStyle->frameCount; ++d)
        {
            const float a = slotStyle->offsetX + d * (slotStyle->phase + slotStyle->spacing);
            const float b = a + slotStyle->phase;
            line(r, x1 + (x2 - x1) * a, y1 + (y2 - y1) * a,
                    x1 + (x2 - x1) * b, y1 + (y2 - y1) * b,
                    colorFromHex(slotStyle->color), slotStyle->thickness);
        }
    }
    for (int dy = -static_cast<int>(egg->height);
         dy <= static_cast<int>(egg->height); ++dy)
    {
        const float t = dy / egg->height;
        const float w = egg->width * std::sqrt(1 - t * t) * (1.0f + egg->range * t);
        const float cx = boardX(egg->x, board->x, board->width);
        const float cy = boardY(egg->y, board->y, board->height);
        line(r, cx - w, cy + dy, cx + w, cy + dy,
             colorFromHex(egg->color), egg->scale);
    }
    for (int i = 0; i < 4; i++)
    {
        const LevelObjectData* slot = findObject("puzzle_slot_" + std::to_string(_puzzle.at[i]));
        if (!slot) continue;
        float x1 = boardX(slot->x1, board->x, board->width);
        float y1 = boardY(slot->y1, board->y, board->height);
        float x2 = boardX(slot->x2, board->x, board->width);
        float y2 = boardY(slot->y2, board->y, board->height);
        if (i == _dragMatch)
        {
            const float dx = (x2 - x1) / 2, dy = (y2 - y1) / 2;
            x1 = _mouseX - dx; y1 = _mouseY - dy; x2 = _mouseX + dx; y2 = _mouseY + dy;
        }
        const float ux = (x2 - x1) / board->width, uy = (y2 - y1) / board->height;
        line(r, x1 + ux * matchStyle->offsetX, y1 + uy * matchStyle->offsetX,
             x2 - ux * matchStyle->offsetX, y2 - uy * matchStyle->offsetX,
             colorFromHex(matchStyle->color), matchStyle->thickness);
        roundedRect(r, x2 - ux * matchStyle->offsetY - matchStyle->width * 0.5f,
                    y2 - uy * matchStyle->offsetY - matchStyle->height * 0.5f,
                    matchStyle->width, matchStyle->height, matchStyle->range,
                    colorFromHex(matchStyle->color2));
    }
}

void PlatformLevelScene::event(SDL_Event& evt)
{
    Scene::event(evt);
    PauseMenu::Action action;
    if (_pause.handle(Game::instance()->window()->renderer(), evt, action))
    {
        if (action == PauseMenu::MAIN_MENU) // livello, mappa, hub
            for (int i = 0; i < 2; i++)
                Game::instance()->popSceneLater();
        return;
    }
    // Ritorno automatico: passa solo Esc.
    if (_returning)
    {
        if (evt.type == SDL_KEYDOWN && !evt.key.repeat && evt.key.keysym.sym == SDLK_ESCAPE)
        {
            _pause.open = true;
            _pause.sel = 0;
        }
        return;
    }

    if (_puzzleOpen && (evt.type == SDL_MOUSEMOTION || evt.type == SDL_MOUSEBUTTONDOWN ||
                        evt.type == SDL_MOUSEBUTTONUP || evt.type == SDL_MOUSEWHEEL))
    {
        if (evt.type == SDL_MOUSEWHEEL) return;
        const bool motion = evt.type == SDL_MOUSEMOTION;
        draw::mouseLogical(Game::instance()->window()->renderer(),
                           motion ? evt.motion.x : evt.button.x,
                           motion ? evt.motion.y : evt.button.y, &_mouseX, &_mouseY);
        if (!motion && evt.button.button == SDL_BUTTON_LEFT)
        {
            if (evt.type == SDL_MOUSEBUTTONDOWN) puzzleMouseDown(_mouseX, _mouseY, 1);
            else puzzleMouseUp(_mouseX, _mouseY);
        }
        return;
    }

    // Mouse del grande enigma: coordinate logiche 1280x720.
    if (evt.type == SDL_MOUSEMOTION)
    {
        draw::mouseLogical(Game::instance()->window()->renderer(),
                                  evt.motion.x, evt.motion.y,
                                  &_mouseX, &_mouseY);
        return;
    }
    if (evt.type == SDL_MOUSEBUTTONDOWN &&
        evt.button.button == SDL_BUTTON_LEFT)
    {
        float mx, my;
        draw::mouseLogical(Game::instance()->window()->renderer(),
                                  evt.button.x, evt.button.y, &mx, &my);
        _mouseX = mx;
        _mouseY = my;
        if (_dialogueOpen)
            _dialogueOpen = false;
        else if (_transitionT > 0.0f)
            _transitionT = 0.0f;
        else if (!_insideHouse)
        {
            // Click su un hotspot della scena illustrata.
            const float wx = _camX + (mx - 640.0f) / (PPM * _zoom);
            const float wy = _camY - (my - 360.0f) / (PPM * _zoom);
            int clicked = -1;
            for (int i = 0; i < 7; i++)
            {
                const LevelObjectData* hotspot = hotspotAt(i);
                if (hotspot && std::fabs(wx - hotspot->x) < 0.85f &&
                    wy > hotspot->y - 0.3f && wy < hotspot->y + 1.7f)
                    clicked = i;
            }
            if (clicked == 5 && nearPuzzleStation())
                openPuzzle();
            else if (clicked >= 0 && nearestHotspot() == clicked)
                examineHotspot(clicked);
            else if (clicked >= 0)
                toastConfigured("toast_approach_to_examine");
            else if (nearHouseDoor())
                enterHouse();
            else if (nearPuzzleStation())
                openPuzzle();
        }
        return;
    }
    if (evt.type == SDL_MOUSEWHEEL && _cameraManual && !_puzzleOpen)
    {
        const LevelObjectData* camera = findObject("mulino_camera");
        if (!camera) throw std::runtime_error("mulino_camera mancante nel JSON");
        if (evt.wheel.y > 0)
            _zoom = std::min(camera->zoomMax, _zoom * camera->zoomStep);
        else if (evt.wheel.y < 0)
            _zoom = std::max(camera->zoomMin, _zoom / camera->zoomStep);
        return;
    }

    if (evt.type != SDL_KEYDOWN || evt.key.repeat)
        return;

    switch (evt.key.keysym.sym)
    {
    case SDLK_ESCAPE:
        if (_paperOpen)
            _paperOpen = false;
        else if (_puzzleOpen)
            closePuzzle();
        else if (_dialogueOpen)
            _dialogueOpen = false;
        else
        {
            _pause.open = true;
            _pause.sel = 0;
        }
        break;
    case SDLK_e:
        if (_paperOpen)
            _paperOpen = false;
        else if (_puzzleOpen)
            closePuzzle();
        else if (_dialogueOpen)
            _dialogueOpen = false;
        else if (_transitionT > 0.0f)
            _transitionT = 0.0f;
        else if (_insideHouse)
        {
            const LevelObjectData* door = findObject("house_door");
            if (!door) throw std::runtime_error("Oggetto house_door mancante nel JSON");
            if (std::fabs(_houseX - door->x) < (door->interactionRange > 0.0f ? door->interactionRange : 62.0f))
                exitHouse();
            else
            {
                for (const auto& object : _levelData.objects)
                    if (object.scope == "house_interior" && object.interaction == "examine" &&
                        object.visible && object.interactionRange > 0.0f &&
                        std::fabs(_houseX - object.x) < object.interactionRange)
                    {
                        openDialogue(object.dialogueTitle, object.dialogueLine1, object.dialogueLine2);
                        break;
                    }
            }
        }
        else if (nearHouseDoor())
            enterHouse();
        else if (nearPuzzleStation())
            openPuzzle();
        else if (nearestHotspot() >= 0)
            examineHotspot(nearestHotspot());
        break;
    case SDLK_r:

        // R qui e' respawn, non toggleRects come nel vecchio
        // GameScene: i rettangoli/collider stanno su C.
        if (_insideHouse)
            exitHouse();
        respawn("tasto R");
        toastConfigured("toast_respawn");
        break;
#ifdef DEBUG
    case SDLK_c:
        _collidersVisible = !_collidersVisible;
        toastConfigured(_collidersVisible ? "toast_collider_on" : "toast_collider_off");
        LOG_INFO(false, "Collider ", _collidersVisible ? "ON" : "OFF");
        break;
    case SDLK_g:
        _gridVisible = !_gridVisible;
        toastConfigured(_gridVisible ? "toast_grid_on" : "toast_grid_off");
        break;
    case SDLK_m:
        _cameraManual = !_cameraManual;
        toastConfigured(_cameraManual ? "toast_camera_manual" : "toast_camera_follow");
        LOG_INFO(false, "Camera manuale ", _cameraManual ? "ON" : "OFF");
        break;
    case SDLK_F1:
        _debugPanel = !_debugPanel;
        break;
#endif
    case SDLK_t:
        if (_puzzleOpen)
            break; // l'enigma si risolve solo da pollo
        if (_insideHouse)
        {
            const LevelObjectData* table = findObject("house_table");
            const float tableTop = table ? table->y - table->height
                                         : houseObjectY("house_floor_anchor") - 64.0f;
            if (_animal && table &&
                std::fabs(_houseX - table->x) < table->width * 0.5f &&
                _houseFeetY > tableTop + 1.0f)
            {
                toastConfigured("toast_no_space_under_table");
                break;
            }
            _animal = !_animal;
            if (_animal) _houseVy = std::max(_houseVy, 0.0f);
            toastConfigured(_animal ? "toast_form_chicken" : "toast_form_coccode");
        }
        else
            tryTransform();
        break;
    default:
        break;
    }
}

void PlatformLevelScene::update(float dt)
{
    _levelData.updateObjects(dt);
    if (_pause.open || _leaving)
        return;
    _time += dt;
    _lastDt = dt;
    if (dt > 0.0001f)
    {
        float instantFps = 1.0f / dt;
        _fps = _fps <= 0.0f ? instantFps : _fps * 0.92f + instantFps * 0.08f;
    }
    _squash += (0.0f - _squash) * std::min(1.0f, dt * 11.0f);
    _particles.update(dt);
    _toastTime = std::max(0.0f, _toastTime - dt);
    _puzzleMsgTime = std::max(0.0f, _puzzleMsgTime - dt);
    _transitionT = std::max(0.0f, _transitionT - dt);
    if (_puzzleResult != 0)
    {
        _puzzleResultTime -= dt;
        if (_puzzleResultTime <= 0.0f)
        {
            const bool correct = _puzzleResult > 0;
            _puzzleResult = 0;
            if (correct)
                checkPuzzleAdvance();
        }
    }
    if (_gateUnlocked)
        _gateOpenT = std::min(1.0f, _gateOpenT + dt * 0.9f);
    // Enigma o dialogo aperti: mondo fermo, si ragiona.
    if (_puzzleOpen || _dialogueOpen || _paperOpen || _transitionT > 0.0f)
        return;
    // Dentro casa il corpo fuori resta fermo davanti alla porta.
    if (_insideHouse)
    {
        updateHouse(dt);
        return;
    }

    // Trigger vicino alla partenza: con l'uovo, da qui in poi
    // Coccode torna a casa camminando da solo.
    if (_eggCollected && !_returning && !_insideHouse && _grounded &&
        b2Body_GetPosition(_player).x <= RETURN_TRIGGER_X)
        _returning = true;
    if (_returning)
    {
        const FormSpec form = formSpec(_animal);
        const float x = b2Body_GetPosition(_player).x - 1.4f * std::min(dt, 0.05f);
        b2Body_SetTransform(_player, { x, groundY(x) + form.halfH }, b2Body_GetRotation(_player));
        b2Body_SetLinearVelocity(_player, { 0.0f, 0.0f });
        _dir = -1;
        _grounded = true;
        _runBlend = 0.5f;
        _airBlend = _glideBlend = _squash = 0.0f;
        _walk += dt * 5.0f;
        _camX += (std::clamp(x, 0.0f, 22.0f) - _camX) * (1.0f - std::exp(-5.0f * dt));
        if (x <= RETURN_END_X)
        {
            auto& progress = CoccodeGame::game()->progress;
            progress.completed[_levelIndex] = true;
            progress.delivering = true;
            _leaving = true;
            Game::instance()->popSceneLater(); // si torna al pollaio
        }
        return;
    }

    const Uint8* k = SDL_GetKeyboardState(nullptr);
    const PlatformInput controls =
        PlatformController::read(_cameraManual, _jumpWasHeld);
    _moveInput = controls.move;
    _jumpHeld = controls.jumpHeld;
    _jumpPressed = controls.jumpPressed;
    _jumpWasHeld = _jumpHeld;

    b2Vec2 pos = b2Body_GetPosition(_player);
    b2Vec2 vel = b2Body_GetLinearVelocity(_player);
    _penetration = 0.0f;

    // Terra e muri dai rettangoli veri del livello, con la hitbox
    // della forma corrente. Grounded solo con piedi sulla linea
    // verde o appena sopra: niente tolleranza larga che nasconde
    // la compenetrazione.
    refreshGroundState(pos, vel);

    if (_grounded != _wasGrounded)
    {
        LOG_INFO(false, "grounded ", _grounded ? "1" : "0",
                 " pos=(", pos.x, ",", pos.y, ") vel=(", vel.x, ",", vel.y, ")");
        _wasGrounded = _grounded;
    }

    if (_grounded)
    {
        _coyote = 0.12f;
        _gliding = false;
        if (_wasAirborne && _prevVelY < -3.5f)
        {
            _squash = std::min(1.15f, -_prevVelY / 13.0f);
            _particles.burst(pos.x * PPM, -pos.y * PPM + 18, 12, CREAM, 120, 4, 260);
        }
    }
    else
    {
        _coyote -= dt;
    }
    _wasAirborne = !_grounded;

    if (_moveInput != 0.0f)
        _dir = _moveInput > 0.0f ? 1 : -1;
    const float targetVx = _moveInput * (_animal ? POLLO_SPEED : RUN_SPEED);
    const float accel = _grounded ? GROUND_ACCEL : AIR_ACCEL;
    vel.x += std::clamp(targetVx - vel.x, -accel * dt, accel * dt);

    // Da pollo non si salta, non si fa wall-jump e non si plana.
    if (_animal)
        _coyote = 0.0f;
    else if (_jumpPressed && _coyote > 0.0f)
    {
        vel.y = JUMP_SPEED;
        _coyote = 0.0f;
        _squash = -0.7f;
        LOG_INFO(false, "Salto da terra pos=(", pos.x, ",", pos.y, ")");
    }
    else if (_jumpPressed && _wallDir != 0 && !_grounded)
    {
        vel.y = WALL_JUMP_SPEED;
        vel.x = -float(_wallDir) * WALL_JUMP_PUSH;
        _dir = -_wallDir;
        LOG_INFO(false, "Wall-jump dir=", _wallDir,
                 " pos=(", pos.x, ",", pos.y, ")");
    }
    else if (_jumpPressed)
    {
        LOG_WARNING(false, "Salto premuto ma niente salto: grounded=",
                    _grounded ? 1 : 0, " coyote=", _coyote,
                    " wallDir=", _wallDir, " velY=", vel.y);
    }
    if (!_jumpHeld && vel.y > JUMP_CUT_SPEED)
        vel.y = JUMP_CUT_SPEED;

    // Planata: in aria tieni premuto salto e scendi piano.
    _gliding = !_animal && !_grounded && _jumpHeld && vel.y < 1.2f;
    if (_gliding)
    {
        vel.y += (GLIDE_SINK_SPEED - vel.y) * std::min(1.0f, dt * 7.0f);
        float glideVx = float(_dir) * GLIDE_SPEED;
        if (_moveInput == -float(_dir))
            glideVx = float(_dir) * GLIDE_BRAKE_SPEED;
        vel.x += (glideVx - vel.x) * std::min(1.0f, dt * 2.6f);
    }

    vel.y = std::max(vel.y, -MAX_FALL_SPEED);
    b2Body_SetLinearVelocity(_player, vel);
    b2Body_SetAngularVelocity(_player, 0.0f);

    // Passo fisico fine: a velocita' massima di caduta si sposta
    // di 0,075 m per step, meno del raggio di entrambe le capsule
    // piccole (0,14 Coccode, 0,10 pollo): niente tunnel nel gate.
    _accum += std::min(dt, 0.05f);
    float fastestFallY = vel.y;
    while (_accum >= PHYSICS_STEP)
    {
        const FormSpec form = formSpec(_animal);
        const b2Vec2 beforePos = b2Body_GetPosition(_player);
        b2Vec2 beforeVel = b2Body_GetLinearVelocity(_player);
        beforeVel.y = std::max(beforeVel.y, -MAX_FALL_SPEED);
        b2Body_SetLinearVelocity(_player, beforeVel);
        b2Body_SetAngularVelocity(_player, 0.0f);

        b2World_Step(_world, PHYSICS_STEP, 4);
        fastestFallY = std::min(
            fastestFallY, b2Body_GetLinearVelocity(_player).y);
        const float corrected = resolveGroundPenetration(
            beforePos.x, beforePos.y - form.halfH, beforeVel.y);
        _penetration = std::max(_penetration, corrected);
        _accum -= PHYSICS_STEP;
    }

    pos = b2Body_GetPosition(_player);
    vel = b2Body_GetLinearVelocity(_player);
    vel.y = std::max(vel.y, -MAX_FALL_SPEED);
    b2Body_SetLinearVelocity(_player, vel);
    refreshGroundState(pos, vel);
    _prevVelY = std::min(vel.y, fastestFallY);
    for (int i = 0; i < 2; i++)
    {
        const LevelObjectData* pickup = findObject(
            i == 0 ? "matchstick_pickup_1" : "matchstick_pickup_2");
        if (!pickup || _matchFound[i] ||
            std::fabs(pos.x - pickup->x) >= 0.35f ||
            std::fabs(pos.y - formSpec(_animal).halfH - groundY(pickup->x)) >= 0.4f)
            continue;
        if (!_animal) // l'enigma avanza solo da pollo
        {
            toastConfigured("toast_pickup_as_chicken");
            continue;
        }
        _matchFound[i] = true;
        toastConfigured("toast_matchstick_found");
    }
    if (!_checkpointActive && pos.x >= _levelData.checkpointX)
    {
        _checkpointActive = true;
        _respawnX = _levelData.checkpointX;
        _respawnFeetY = _levelData.checkpointFeetY;
        toastConfigured("toast_checkpoint");
        LOG_INFO(false, "Checkpoint casa attivato x=", pos.x);
    }
    const LevelObjectData* waterChannel = findObject("water_channel");
    if (waterChannel &&
        pos.x > waterChannel->x + waterChannel->width - waterChannel->triggerWidth &&
        pos.x < waterChannel->x + waterChannel->width &&
        pos.y - formSpec(_animal).halfH < waterChannel->y - waterChannel->triggerOffsetY)
    {
        b2Body_SetTransform(_player,
            { waterChannel->x + waterChannel->width * 0.5f,
              waterChannel->y + waterChannel->exitOffsetY + formSpec(_animal).halfH },
            b2Body_GetRotation(_player));
        b2Body_SetLinearVelocity(_player, { 0.0f, 0.0f });
        toastConfigured("toast_splash");
        return;
    }
    const LevelObjectData* rewardEgg = findObject("village_egg");
    if (rewardEgg && _gateUnlocked && !_eggCollected &&
        std::fabs(pos.x - rewardEgg->x) < rewardEgg->interactionRange &&
        std::fabs((pos.y - formSpec(_animal).halfH) -
                  (rewardEgg->y - rewardEgg->interactionOffsetY)) < rewardEgg->interactionVerticalRange)
    {
        _eggCollected = true;
        toastConfigured("toast_egg_found");
        _particles.burst(pos.x * PPM, -pos.y * PPM, 34, YELLOW, 190, 4, 220);
        LOG_INFO(false, "Uovo finale recuperato x=", pos.x, " y=", pos.y);
    }
    const LevelObjectData* worldBounds = findObject("mulino_world_bounds");
    if (!worldBounds) throw std::runtime_error("mulino_world_bounds mancante nel JSON");
    if (pos.y < worldBounds->y)
    {
        LOG_WARNING(false, "Caduto sotto il livello, respawn. posY=", pos.y);
        respawn("caduta");
        pos = b2Body_GetPosition(_player);
        vel = b2Body_GetLinearVelocity(_player);
    }

    const float speedX = std::fabs(vel.x);
    if (_grounded)
        _walk += dt * (4.0f + speedX * 1.55f);
    const float blendRate = std::min(1.0f, dt * 10.0f);
    _runBlend += ((_moveInput != 0.0f && _grounded
                       ? std::min(1.0f, speedX / RUN_SPEED) : 0.0f) - _runBlend) * blendRate;
    _airBlend += ((_grounded ? 0.0f : 1.0f) - _airBlend) * std::min(1.0f, dt * 13.0f);
    _glideBlend += ((_gliding ? 1.0f : 0.0f) - _glideBlend) * std::min(1.0f, dt * 8.0f);

    const LevelObjectData* camera = findObject("mulino_camera");
    if (!camera) throw std::runtime_error("mulino_camera mancante nel JSON");
    if (_cameraManual)
    {
        const float camSpeed = camera->speed / _zoom;
        if (k[SDL_SCANCODE_LEFT])  _camX -= camSpeed * dt;
        if (k[SDL_SCANCODE_RIGHT]) _camX += camSpeed * dt;
        if (k[SDL_SCANCODE_UP])    _camY += camSpeed * dt;
        if (k[SDL_SCANCODE_DOWN])  _camY -= camSpeed * dt;
        _camX = std::clamp(_camX, camera->x, camera->x + camera->width);
        _camY = std::clamp(_camY, camera->y, camera->y + camera->height);
    }
    else
    {
        const float wantX = std::clamp(pos.x + vel.x * camera->range,
                                       camera->x, camera->x + camera->width);
        const float wantY = camera->y + camera->height * 0.5f;
        const float lerp = 1.0f - std::exp(-camera->phase * dt);
        _camX += (wantX - _camX) * lerp;
        _camY += (wantY - _camY) * lerp;
    }
}

void PlatformLevelScene::render()
{
    SDL_Renderer* r = Game::instance()->window()->renderer();
    if (_insideHouse)
    {
        renderHouseInterior(r);
        if (_paperOpen)
            for (const auto& object : _levelData.objects)
            {
                if (object.scope != "house_interior" || !object.visible) continue;
                if (object.type == "ui-panel" && object.behavior == "paper-overlay")
                {
                    const char* hex = object.color.c_str();
                    const unsigned long rgb = std::strtoul(
                        object.color.size() && object.color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                    draw::rect(r, object.x, object.y, object.width, object.height,
                        Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                             Uint8(rgb & 255), Uint8(std::clamp(object.opacity, 0.0f, 1.0f) * 255.0f) });
                }
                else if (object.type == "ui-sprite" && object.behavior == "paper-image")
                    blit(r, cachedSprite(object.asset.c_str()), object.x, object.y,
                         object.width, object.height);
                else if (object.type == "ui-text" && object.behavior == "paper-continue")
                {
                    const char* hex = object.color.c_str();
                    const unsigned long rgb = std::strtoul(
                        object.color.size() && object.color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                    textCenter(r, object.x, object.y, object.label,
                        Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                             Uint8(rgb & 255), 255 }, object.scale);
                }
            }
        renderDialogue(r);
        _pause.render(r);
        return;
    }
    const float scale = PPM * _zoom;
    auto SX = [&](float wx) { return (wx - _camX) * scale + 640.0f; };
    auto SY = [&](float wy) { return 360.0f - (wy - _camY) * scale; };

    // Ambiente e sfondi sono istanze configurabili nel JSON.
    constexpr float REST = 486.0f;
    auto base = [&](float factor) {
        return REST + (SY(2.5f) - REST) * factor;
    };
    auto colorFromHex = [](const std::string& value) {
        const char* hex = value.c_str();
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? hex + 1 : hex, nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };

    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" || !object.visible) continue;
        if (object.type == "gradient")
        {
            vGradient(r, object.x, object.y, object.width, object.height,
                      colorFromHex(object.color), colorFromHex(object.color2));
        }
        else if (object.type == "bird")
        {
            const bool toLeft = object.direction < 0;
            constexpr float SPAN = 1560.0f;
            float bx = std::fmod(object.x +
                (toLeft ? -_time * object.speed : _time * object.speed) -
                _camX * object.parallax, SPAN);
            if (bx < 0.0f) bx += SPAN;
            bx -= 140.0f;
            const float by = object.y + std::sin(_time * 1.4f + object.phase) * 5.0f;
            const int step = static_cast<int>(_time * 7.0f + object.phase) % 4;
            const int frame = step == 3 ? 1 : step;
            blit(r, cachedSprite("bird_" +
                 std::to_string((static_cast<int>(object.phase / 1.37f) % 2) * 3 + frame)),
                 bx, by, object.width, object.height, toLeft);
        }
        else if (object.type == "parallax-layer")
        {
            const float y = object.behavior == "camera-base"
                ? base(object.range) + object.y : object.y;
            float x = -std::fmod(_camX * object.parallax, object.width);
            if (x > 0.0f) x -= object.width;
            for (; x < 1280.0f; x += object.width - 1.0f)
                art(r, object.asset.c_str(), 0, 1, x, y, object.width, object.height);
        }
        else if (object.type == "parallax-fx")
        {
            const float shift = _camX * object.parallax;
            const int first = static_cast<int>(std::floor(shift / object.spacing));
            const float y = base(object.phase) + object.y;
            for (int i = first - 1; i < first + object.repeatX - 1; ++i)
            {
                const float x = i * object.spacing - shift +
                    hash01(i + 40) * object.range;
                art(r, object.asset.c_str(), 0, 1, x, y,
                    object.width, object.height);
            }
        }
        else if (object.type == "fx")
        {
            const float x = SX(object.x) - object.width * 0.5f;
            const float y = SY(groundY(object.x)) - object.height + 4.0f;
            art(r, object.asset.c_str(), 0, 1, x, y, object.width, object.height);
        }
        else if (object.type == "rect")
        {
            const float y = object.behavior == "camera-base"
                ? base(object.range) + object.y : object.y;
            draw::rect(r, object.x, y, object.width, object.height,
                       colorFromHex(object.color));
        }
    }

    // Griglia mondo: una linea ogni metro, assi piu' forti,
    // coordinate ogni 5 metri.
    if (_gridVisible)
    {
        const float left = _camX - 660.0f / scale;
        const float right = _camX + 660.0f / scale;
        const float bottom = _camY - 380.0f / scale;
        const float top = _camY + 380.0f / scale;
        for (int gx = int(std::floor(left)); gx <= int(std::ceil(right)); gx++)
        {
            const bool axis = gx == 0;
            const bool major = gx % 5 == 0;
            line(r, SX(float(gx)), 0, SX(float(gx)), 720,
                 axis ? DEBUG_RED : Col{ 255, 255, 255, Uint8(major ? 90 : 42) },
                 axis ? 3.0f : 1.0f);
            if (major)
                text(r, SX(float(gx)) + 4, 694,
                     "X" + std::to_string(gx), DARK, 1.5f);
        }
        for (int gy = int(std::floor(bottom)); gy <= int(std::ceil(top)); gy++)
        {
            const bool axis = gy == 0;
            const bool major = gy % 5 == 0;
            line(r, 0, SY(float(gy)), 1280, SY(float(gy)),
                 axis ? DEBUG_RED : Col{ 255, 255, 255, Uint8(major ? 90 : 42) },
                 axis ? 3.0f : 1.0f);
            if (major)
                text(r, 8, SY(float(gy)) + 4,
                     "Y" + std::to_string(gy), DARK, 1.5f);
        }
    }

    renderGround(r, scale);
    renderPuzzleWorld(r, scale);

    for (const auto& object : _levelData.objects)
    {
        if (object.scope == "world" && object.id == "village_egg" && !_eggCollected)
        {
            const float nestY = SY(groundY(object.x)) + 2.0f;
            art(r, object.asset.c_str(), 0, 1,
                SX(object.x) - object.width * 0.5f * _zoom,
                nestY - 36.0f * _zoom,
                object.width * _zoom, object.height * _zoom);
        }
    }

    // Coccode sopra il terreno, sotto i collider debug.
    const b2Vec2 pos = b2Body_GetPosition(_player);
    const b2Vec2 vel = b2Body_GetLinearVelocity(_player);
    const FormSpec form = formSpec(_animal);
    const float px = SX(pos.x);
    const float feetY = SY(pos.y - form.halfH);
    coccode_actor::State actor;
    actor.time = _time;
    actor.walk = _walk;
    actor.dir = _dir;
    actor.vx = vel.x;
    actor.vy = vel.y;
    actor.run = _runBlend;
    actor.air = _airBlend;
    actor.glide = _glideBlend;
    actor.squash = _squash;
    actor.grounded = _grounded;
    actor.animal = _animal;
    if (_grounded || _coyote > 0.0f)
        shadowSprite(r, px, feetY + 2.0f * _zoom,
                     (_animal ? 22.0f : 28.0f) * _zoom);
    if (_returning)
        actor.time = _time * 0.5f;
    coccode_actor::drawCoccode(r, px, feetY, SPRITE_H * _zoom, actor);
    if (_eggCollected)
    {
        const LevelObjectData* carriedEgg = findObject("carried_egg_visual");
        if (carriedEgg)
            art(r, carriedEgg->asset.c_str(), carriedEgg->stateIndex, carriedEgg->frameCount,
                px + carriedEgg->offsetX * _zoom, feetY + carriedEgg->offsetY * _zoom,
                carriedEgg->width * _zoom, carriedEgg->height * _zoom, carriedEgg->rotation);
    }
    {
        const LevelObjectData* gate = nullptr;
        const LevelObjectData* lock = nullptr;
        for (const auto& object : _levelData.objects)
        {
            if (object.scope != "world") continue;
            if (object.id == "mill_gate") gate = &object;
            else if (object.id == "gate_lock") lock = &object;
        }
        if (gate)
        {
            const float gx = SX(gate->x);
            const float gy = SY(gate->y);
            const float open = std::clamp((_gateOpenT - 0.25f) / 0.75f, 0.0f, 1.0f);
            const SDL_Rect clip{ 0, 0, 1280, int(std::floor(gy)) };
            SDL_RenderSetClipRect(r, &clip);
            pix(r, gate->asset, gx, gy + open * open * (3 - 2 * open) * gate->range,
                std::max(1, static_cast<int>(std::round(gate->scale))));
            SDL_RenderSetClipRect(r, nullptr);
            const char* trackHex = gate->color3.c_str();
            const unsigned long trackRgb = std::strtoul(
                gate->color3.size() && gate->color3[0] == '#' ? trackHex + 1 : trackHex,
                nullptr, 16);
            draw::rect(r, gx - gate->width * PPM * _zoom * 0.5f,
                gy - gate->trackOffsetY, gate->width * PPM * _zoom, gate->trackHeight,
                Col{ Uint8((trackRgb >> 16) & 255), Uint8((trackRgb >> 8) & 255),
                     Uint8(trackRgb & 255), 255 });
            if (_gateOpenT < 0.5f && lock)
                pix(r, lock->asset, SX(lock->x),
                    SY(lock->y) + _gateOpenT * _gateOpenT * lock->range,
                    std::max(1, static_cast<int>(std::round(lock->scale))));
        }
    }
    _particles.render(r, _camX * PPM - 640.0f, -_camY * PPM - 360.0f);

    // Collider veri, gialli spessi come il suo DrawOBB.
    if (_collidersVisible)
    {
        for (const Solid& p : _solids)
        {
            if (p.maxX < _camX - 12.0f || p.minX > _camX + 12.0f)
                continue;
            const int count = int(p.vertices.size());
            for (int i = 0; i < count; i++)
            {
                const b2Vec2 a = p.vertices[i];
                const b2Vec2 b = p.vertices[(i + 1) % count];
                line(r, SX(a.x), SY(a.y), SX(b.x), SY(b.y),
                     DEBUG_YELLOW, 3.0f);
            }
            // Superficie camminabile verde, anche obliqua: i piedi
            // devono appoggiarsi su questa linea consecutiva.
            line(r, SX(p.minX), SY(p.surfaceLeftY),
                 SX(p.maxX), SY(p.surfaceRightY), DEBUG_GREEN, 4.0f);
        }

        // Capsula vera della forma corrente: due cerchi e lati.
        const float cx = SX(pos.x);
        const float cyTop = SY(pos.y + form.centerOffset);
        const float cyBottom = SY(pos.y - form.centerOffset);
        const float rad = form.radius * scale;
        circleOutline(r, cx, cyTop, rad, DEBUG_YELLOW);
        circleOutline(r, cx, cyBottom, rad, DEBUG_YELLOW);
        line(r, cx - rad, cyTop, cx - rad, cyBottom, DEBUG_YELLOW, 4.0f);
        line(r, cx + rad, cyTop, cx + rad, cyBottom, DEBUG_YELLOW, 4.0f);

        cross(r, cx, SY(pos.y), 9.0f, DEBUG_RED);          // centro
        cross(r, cx, feetY, 8.0f, DEBUG_GREEN);            // piedi
        cross(r, SX(_levelData.spawnX), SY(_levelData.spawnFeetY), 12.0f, DEBUG_CYAN);
        text(r, SX(_levelData.spawnX) + 14.0f, SY(_levelData.spawnFeetY) - 8.0f,
             "SPAWN PIEDI", DARK, 1.5f);

        // Direzione guardata e velocita' vera.
        line(r, cx, SY(pos.y), cx + float(_dir) * 46.0f, SY(pos.y),
             ORANGE, 4.0f);
        line(r, cx, SY(pos.y),
             SX(pos.x + vel.x * 0.25f), SY(pos.y + vel.y * 0.25f),
             DEBUG_CYAN, 4.0f);
    }

    // Pannello debug: i numeri da guardare quando salta male.
    if (_debugPanel)
    {
        roundedRect(r, 18, 18, 430, 380, 14, { 24, 24, 28, 205 });
        float y = 34.0f;
        auto row = [&](const std::string& s, Col c = CREAM) {
            text(r, 38, y, s, c, 2.0f);
            y += 27.0f;
        };
        row("LIVELLO CLEAN", YELLOW);
        row(std::string("FORMA ") + (_animal ? "POLLO" : "COCCODE") +
            fmt(" HALF H %.2f R %.2f", form.halfH, form.radius));
        row(fmt("PENETRAZIONE %.3f M", _penetration),
            _penetration > 0.05f ? DEBUG_RED : DEBUG_GREEN);
        row(fmt("POS X %.2f Y %.2f", pos.x, pos.y));
        row(fmt("VEL X %.2f Y %.2f", vel.x, vel.y));
        row(std::string("GROUNDED ") + (_grounded ? "1" : "0") +
            fmt(" COYOTE %.3f", _coyote),
            _grounded ? DEBUG_GREEN : DEBUG_RED);
        row(std::string("GLIDING ") + (_gliding ? "1" : "0") +
            " WALL " + std::to_string(_wallDir));
        row(fmt("FPS %.0f DT %.4f", _fps, _lastDt));
        row(fmt("MOVE %.0f JUMP HELD ", _moveInput) +
            (_jumpHeld ? "1" : "0") + " PRESS " + (_jumpPressed ? "1" : "0"));
        row(fmt("CAM X %.2f Y %.2f", _camX, _camY));
        row(fmt("ZOOM %.2f MANUAL ", _zoom) + (_cameraManual ? "1" : "0"));
        row(std::string("CHECKPOINT ") + (_checkpointActive ? "ON" : "OFF") +
            " UOVO " + (_eggCollected ? "PRESO" : "NO"));
        row(std::string("COLLIDER C ") + (_collidersVisible ? "ON" : "OFF") +
            " GRID G " + (_gridVisible ? "ON" : "OFF"));
    }

    if (_toastTime > 0.0f && !_puzzleOpen)
        for (const auto& object : _levelData.objects)
        {
            if (object.scope != "world_ui" || !object.visible) continue;
            if (object.type == "ui-panel" && object.behavior == "toast-panel")
            {
                const char* hex = object.color.c_str();
                const unsigned long rgb = std::strtoul(
                    object.color.size() && object.color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                roundedRect(r, object.x, object.y, object.width, object.height,
                    object.range, Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                        Uint8(rgb & 255), Uint8(std::clamp(object.opacity, 0.0f, 1.0f) * 255.0f) });
            }
            else if (object.type == "ui-text" && object.behavior == "toast-text")
            {
                const char* hex = object.color.c_str();
                const unsigned long rgb = std::strtoul(
                    object.color.size() && object.color[0] == '#' ? hex + 1 : hex, nullptr, 16);
                textCenter(r, object.x, object.y, _toast,
                    Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                         Uint8(rgb & 255), 255 }, object.scale);
            }
        }
    renderDialogue(r);
    if (_puzzleOpen)
        renderPuzzle(r);
    _pause.render(r);
}
