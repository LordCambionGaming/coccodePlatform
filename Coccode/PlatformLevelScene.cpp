#include "PlatformLevelScene.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "DebugMacros.h"
#include "LevelCleanData.h"
#include "SpriteFactory.h"
#include "Window.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>

using namespace lordcambion;
using namespace draw;

namespace
{
    constexpr float PPM = 40.0f;          // pixel per metro a zoom 1
    constexpr float SPAWN_X = level_clean::SPAWN_X;
    constexpr float SPAWN_FEET_Y = level_clean::SPAWN_FEET_Y;
    constexpr float TILE = level_clean::TILE_METERS;
    constexpr float SPRITE_H = coccode_actor::COCCODE_H; // 32 px = 1,6 tile
    // Porta della casa sul layer front: colonna 22, grass a
    // quota 3 m. Da qui si entra con E.
    constexpr float HOUSE_DOOR_X = 11.25f;
    constexpr float HOUSE_DOOR_FEET_Y = 3.0f;
    constexpr float HOUSE_FLOOR_Y = 610.0f;
    constexpr float HOUSE_DOOR_SCREEN_X = 300.0f;
    constexpr float HOUSE_TABLE_X = 640.0f;
    constexpr float HOUSE_WINDOW_X = 470.0f;
    constexpr float HOUSE_NEST_X = 800.0f;
    constexpr float HOUSE_FIRE_X = 950.0f;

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
        objectSprite(r, 1, cx - w / 2, cy - w / 8, w, w / 4);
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
    : Scene(RectF(0, 0, 1280, 720), Point(1, 1)), _levelIndex(levelIndex)
{
    setBlocking(true);

    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = { 0.0f, -28.0f };
    _world = b2CreateWorld(&worldDef);

    buildLevel();
    createPlayerBody(SPAWN_X, SPAWN_FEET_Y, { 0.0f, 0.0f });

    LOG_INFO(false, "Livello clean: spawn piedi x=", SPAWN_X,
             " y=", SPAWN_FEET_Y,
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
    // Scene Object del livello: si vedono e basta. Muri e
    // fondazione della casa stanno sul layer SCENE con
    // collisioni 0, quindi per loro non nasce nessun corpo
    // Box2D. Il tetto invece sta in TERRAIN con collisioni
    // pendenza/piatto: e' Collidable e ci si cammina sopra.
    _sceneObjects = {
        { ObjectKind::SceneObject, "MURI E FONDAZIONE CASA" },
        { ObjectKind::SceneObject, "ALBERI E DECORAZIONI" },
        { ObjectKind::SceneObject, "CARTELLI" },
    };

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

    for (int row = 0; row < level_clean::HEIGHT; row++)
    {
        std::vector<RectRun> next;
        int col = 0;
        while (col < level_clean::WIDTH)
        {
            const int cell = row * level_clean::WIDTH + col;
            if (level_clean::COLLISION[cell] != 1)
            {
                col++;
                continue;
            }
            const int startCol = col;
            while (col < level_clean::WIDTH &&
                   level_clean::COLLISION[row * level_clean::WIDTH + col] == 1)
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
        const float top = (level_clean::HEIGHT - run.y) * TILE;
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
        solid.kind = ObjectKind::Collidable;
        solid.label = "PIENO";
        for (int cx = run.x; cx < run.x + run.w; cx++)
        {
            const int tileId =
                level_clean::TERRAIN[run.y * level_clean::WIDTH + cx];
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

    for (int row = 0; row < level_clean::HEIGHT; row++)
    {
        for (int col = 0; col < level_clean::WIDTH; col++)
        {
            const int collision =
                level_clean::COLLISION[row * level_clean::WIDTH + col];
            if (collision < 2 || collision > 11)
                continue;

            const float x = col * TILE;
            const float y = (level_clean::HEIGHT - row - 1) * TILE;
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
                level_clean::TERRAIN[row * level_clean::WIDTH + col];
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
    for (float edgeX : { -1.0f, level_clean::WIDTH * TILE })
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
        wall.kind = ObjectKind::Collidable;
        wall.label = "BORDO LIVELLO";
        addSolid(wall);
    }

    // Cancello del mulino: alto fino in cima al livello, cosi'
    // non si salta con planata o wall-jump. Collision 99: blocca
    // in Box2D ma non e' una parete per il wall-jump.
    {
        Solid gate;
        gate.vertices = { { 28.35f, 2.5f }, { 29.55f, 2.5f },
                          { 29.55f, 8.8f }, { 28.35f, 8.8f } };
        gate.minX = 28.35f; gate.maxX = 29.55f;
        gate.minY = 2.5f; gate.maxY = 8.8f;
        gate.surfaceLeftY = 8.8f; gate.surfaceRightY = 8.8f;
        gate.collision = 99;
        gate.kind = ObjectKind::Collidable;
        gate.label = "CANCELLO MULINO";
        addSolid(gate);
    }

    {
        Solid table;
        table.vertices = { { 26.35f, 3.0f }, { 27.15f, 3.0f },
                           { 27.15f, 3.42f }, { 26.35f, 3.42f } };
        table.minX = 26.35f; table.maxX = 27.15f;
        table.minY = 3.0f; table.maxY = 3.42f;
        table.surfaceLeftY = 3.42f; table.surfaceRightY = 3.42f;
        table.collision = 1;
        table.label = "TAVOLO MULINO";
        addSolid(table);
    }
    // Pezzi del grande enigma, sparsi lungo il percorso: prima
    // esplori e raccogli, poi ragionamenti al mulino.

    LOG_INFO(false, "Livello clean caricato: solidi=", _solids.size(),
             " tile=", level_clean::WIDTH, "x", level_clean::HEIGHT);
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
            const float supportY = surfaceYAt(p, pos.x);
            const bool support = supportY <= feetY + 0.03f;
            const bool overlapX = right > p.minX + 0.01f &&
                                  left < p.maxX - 0.01f;
            const bool overlapY = headY > p.minY + 0.01f &&
                                  feetY < p.maxY - 0.01f;
            if (!support && overlapX && overlapY)
            {
                toast("NON C'E' SPAZIO PER COCCODE");
                LOG_WARNING(false,
                            "Trasformazione rimandata: spazio insufficiente ",
                            "pos=(", pos.x, ",", pos.y, ") blocco=", p.label);
                return false;
            }
        }
    }

    b2DestroyBody(_player);
    _animal = targetAnimal;
    createPlayerBody(pos.x, feetY, vel);
    _penetration = 0.0f;
    _particles.burst(pos.x * PPM, -pos.y * PPM, 26, CREAM, 170, 4, 200);
    toast(_animal ? "FORMA POLLO" : "FORMA COCCODE");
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
    _camX = std::clamp(_respawnX + 4.0f, 10.0f, 22.0f);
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
    constexpr float STATION_X = 26.75f;
    constexpr float STATION_FEET_Y = 3.0f;

    // Hotspot della scena: cartello, animali, casa, ponte,
    // mulino, cancello. Coordinate in metri mondo.
    struct Hotspot { float x, feetY; const char* name; bool talk; };
    const Hotspot HOTSPOTS[7] = {
        { 2.25f, 2.0f, "CARTELLO", false },
        { 6.25f, 2.5f, "NONNA CHIOCCIA", true },
        { 10.25f, 3.0f, "FINESTRA DELLA CASA", false },
        { 15.25f, 3.0f, "PONTE", false },
        { 22.75f, 2.5f, "PINA L'ANATRA", true },
        { 26.75f, 3.0f, "MULINO", false },
        { 28.55f, 2.5f, "CANCELLO", false },
    };

    // Schermata enigma: testo a sinistra, fiammiferi a destra,
    // bottoni in alto. Stessi rettangoli per disegno e mouse.
    constexpr float LEFT_X = 36.0f, LEFT_Y = 36.0f;
    constexpr float LEFT_W = 400.0f, LEFT_H = 648.0f;
    constexpr float RIGHT_X = 464.0f, RIGHT_Y = 36.0f;
    constexpr float RIGHT_W = 780.0f, RIGHT_H = 648.0f;
    constexpr float ANSWER_X = 700.0f, ANSWER_Y = 58.0f;
    constexpr float ANSWER_W = 190.0f, BTN_H = 52.0f;
    constexpr float RESET_X = 906.0f, RESET_W = 140.0f;
    constexpr float EXIT_X = 1062.0f, EXIT_W = 140.0f;
    const float HINT_X[3] = { 70.0f, 182.0f, 294.0f };
    constexpr float HINT_Y = 596.0f, HINT_W = 96.0f, HINT_H = 52.0f;

    bool inside(float mx, float my, float x, float y, float w, float h)
    {
        return mx >= x && mx <= x + w && my >= y && my <= y + h;
    }

    // Bottone nostro: legno, ottone e colori del villaggio.
    void puzzleButton(SDL_Renderer* r, float x, float y, float w, float h,
                      const std::string& label, Col fill, Col ink,
                      bool hover = false)
    {
        if (hover)
            fill = mix(fill, WHITE, 0.22f);
        roundedRect(r, x + 3, y + 4, w, h, 12, Col{ 90, 62, 34, 130 });
        roundedRect(r, x, y, w, h, 12, fill);
        rectOutline(r, x, y, w, h, hover ? YELLOW : DBROWN,
                    hover ? 5 : 3);
        rectOutline(r, x + 5, y + 5, w - 10, h - 10,
                    Col{ 255, 240, 205, 170 }, 2);
        textCenter(r, x + w / 2, y + h / 2 - 8, label, ink, 2.0f);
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

    MatchSeg currentMatchSeg(const match_puzzle::Puzzle& puzzle,
                             const std::vector<MatchSeg>& matches,
                             const std::vector<MatchSeg>& slots, int i)
    {
        if (puzzle.movedMatch == i && puzzle.movedSlot >= 0 &&
            puzzle.movedSlot < int(slots.size()))
            return slots[puzzle.movedSlot];
        return matches[i];
    }

    int pickMatchAt(const match_puzzle::Puzzle& puzzle,
                    const std::vector<MatchSeg>& matches,
                    const std::vector<MatchSeg>& slots,
                    float mx, float my)
    {
        std::vector<match_input::Seg> current;
        std::vector<bool> allowed;
        current.reserve(matches.size());
        allowed.reserve(matches.size());
        for (int i = 0; i < int(matches.size()); i++)
        {
            const MatchSeg m = currentMatchSeg(puzzle, matches, slots, i);
            current.push_back({ m.x1, m.y1, m.x2, m.y2 });
            // Solo pochi fiammiferi sensati si spostano. Quello
            // gia' spostato resta prendibile per correggerlo.
            allowed.push_back(
                match_puzzle::Puzzle::movableMatch(puzzle.phase, i) ||
                puzzle.movedMatch == i);
        }
        return match_input::nearestMatch(current, allowed, mx, my);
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
    void figureMatches(int phase, std::vector<MatchSeg>& matches,
                       std::vector<MatchSeg>& slots)
    {
        (void)phase;
        matches.clear();
        slots.clear();
        // Unico conto sulla serratura: 6 + 2 = 2.
        const int digits[3] = { 6, 2, 2 };
        const float cellX[3] = { 540.0f, 790.0f, 1040.0f };
        const float y = 285.0f;
        for (int cell = 0; cell < 3; cell++)
        {
            if (cell == 1)
            {
                matches.push_back({ 672, 373, 752, 373 });
                matches.push_back({ 712, 333, 712, 413 });
            }
            if (cell == 2)
            {
                matches.push_back({ 922, 348, 1002, 348 });
                matches.push_back({ 922, 398, 1002, 398 });
            }
            for (int seg = 0; seg < 7; seg++)
                if (digitHas(digits[cell], seg))
                    matches.push_back(digitSeg(cellX[cell], y, seg));
            for (int seg = 0; seg < 7; seg++)
                slots.push_back(digitSeg(cellX[cell], y, seg));
            if (cell == 1)
            {
                slots.push_back({ 672, 373, 752, 373 });
                slots.push_back({ 712, 333, 712, 413 });
            }
            if (cell == 2)
            {
                slots.push_back({ 922, 348, 1002, 348 });
                slots.push_back({ 922, 398, 1002, 398 });
            }
        }
    }
}

bool PlatformLevelScene::nearPuzzleStation() const
{
    const b2Vec2 pos = b2Body_GetPosition(_player);
    return std::fabs(pos.x - STATION_X) < 1.15f &&
           std::fabs((pos.y - formSpec(_animal).halfH) - STATION_FEET_Y) < 1.2f;
}

int PlatformLevelScene::nearestHotspot() const
{
    const b2Vec2 pos = b2Body_GetPosition(_player);
    const float feetY = pos.y - formSpec(_animal).halfH;
    int best = -1;
    float bestDist = 1.05f;
    for (int i = 0; i < 7; i++)
    {
        const float d = std::fabs(pos.x - HOTSPOTS[i].x);
        if (d < bestDist && std::fabs(feetY - HOTSPOTS[i].feetY) < 1.1f)
        {
            bestDist = d;
            best = i;
        }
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
    if (index < 0 || index > 6)
        return;
    const bool first = !_examined[index];
    _examined[index] = true;
    std::string name = HOTSPOTS[index].name;
    std::string line1, line2;
    int feather = -1; // quale piuma nascosta sta qui
    switch (index)
    {
    case 0:
        feather = 0;
        line1 = "\"UOVA CONTATE OGNI SERA: SEI.\"";
        line2 = "Sotto, graffiato nella polvere: due sono in casa.";
        break;
    case 1:
        if (_animal)
        {
            line1 = "\"Ieri sera ho contato sei uova.";
            line2 = "Stamattina nel pollaio non ce n'era nemmeno una.\"";
        }
        else
        {
            line1 = "\"COCCODE'! COCCO-COCCODE'!\"";
            line2 = "Non capisci. Con T diventi pollo e la capisci.";
        }
        break;
    case 2:
        feather = 1;
        line1 = "Dalla finestra si vede il tavolo di casa.";
        line2 = "Sul foglio ci sono segni, uova e impronte.";
        break;
    case 3:
        feather = 2;
        _foundTracks = true;
        line1 = "Sotto il ponte, impronte piccole nella polvere.";
        line2 = "Vanno verso il mulino. E non tornano indietro.";
        break;
    case 4:
        if (_animal)
        {
            line1 = "\"Due uova sono al sicuro in casa.";
            line2 = "La serratura del mulino ascolta solo conti veri.\"";
        }
        else
        {
            line1 = "\"QUA QUA! QUA-QUA QUA!\"";
            line2 = "Non capisci. Con T diventi pollo e la capisci.";
        }
        break;
    case 5:
        line1 = "Sul mulino c'e' una serratura a fiammiferi.";
        line2 = _hasKey ? "Hai la chiave. Usala sul cancello."
                                : "Premi E per guardarle da vicino.";
        break;
    default:
        line1 = _gateUnlocked ? "Il cancello e' aperto. L'uovo ti aspetta."
                                 : "Chiuso a chiave. Serve la chiave del mulino.";
        line2 = _hasKey ? "Premi E per aprire con la chiave." : "La chiave e' nella serratura del mulino.";
        break;
    }
    if (index == 6 && _hasKey && !_gateUnlocked)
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
        toast("CANCELLO APERTO");
        line1 = "La chiave gira. Il cancello si apre.";
        line2 = "L'uovo e' oltre il cancello.";
    }
    if (feather >= 0 && first && !_piumaFound[feather])
    {
        _piumaFound[feather] = true;
        _piume++;
        line2 = "Hai trovato una PIUMA INDIZIO!";
        LOG_INFO(false, "Piuma indizio trovata, totale=", _piume);
    }
    openDialogue(name, line1, line2);
}


int PlatformLevelScene::cluesFound() const
{
    int n = 0;
    if (_foundHouseNote) n++;
    if (_foundTracks) n++;
    if (_examined[0]) n++;
    if (_examined[1] || _examined[4]) n++;
    return n;
}
void PlatformLevelScene::ensureFreeMatches(bool force)
{
    if (!force && _freePhase == _puzzle.phase &&
        !_freeMatches.empty())
        return;
    std::vector<MatchSeg> matches, slots;
    figureMatches(_puzzle.phase, matches, slots);
    _freeMatches.clear();
    for (const MatchSeg& m : matches)
        _freeMatches.push_back({
            (m.x1 + m.x2) / 2.0f, (m.y1 + m.y2) / 2.0f,
            std::atan2(m.y2 - m.y1, m.x2 - m.x1),
            std::hypot(m.x2 - m.x1, m.y2 - m.y1) });
    _freePhase = _puzzle.phase;
}
bool PlatformLevelScene::freeArrangementSolved() const
{
    // Soluzione unica: 0 + 2 = 2.
    std::vector<MatchSeg> sol;
    const int digits[3] = { 0, 2, 2 };
    const float cellX[3] = { 540.0f, 790.0f, 1040.0f };
    for (int cell = 0; cell < 3; cell++)
    {
        if (cell == 1)
        {
            sol.push_back({ 672, 373, 752, 373 });
            sol.push_back({ 712, 333, 712, 413 });
        }
        if (cell == 2)
        {
            sol.push_back({ 922, 348, 1002, 348 });
            sol.push_back({ 922, 398, 1002, 398 });
        }
        for (int seg = 0; seg < 7; seg++)
            if (digitHas(digits[cell], seg))
                sol.push_back(digitSeg(cellX[cell], 285.0f, seg));
    }
    if (sol.size() != _freeMatches.size())
        return false;
    std::vector<bool> used(sol.size(), false);
    for (const FreeMatch& f : _freeMatches)
    {
        bool ok = false;
        for (size_t i = 0; i < sol.size(); i++)
        {
            if (used[i]) continue;
            const float cx = (sol[i].x1 + sol[i].x2) / 2.0f;
            const float cy = (sol[i].y1 + sol[i].y2) / 2.0f;
            float da = std::fabs(std::fmod(f.angle -
                std::atan2(sol[i].y2 - sol[i].y1,
                           sol[i].x2 - sol[i].x1), 3.14159f));
            if (da > 1.5708f) da = 3.14159f - da;
            if (std::hypot(f.cx - cx, f.cy - cy) < 58.0f && da < 0.50f)
            {
                used[i] = true; ok = true; break;
            }
        }
        if (!ok) return false;
    }
    return true;
}
void PlatformLevelScene::openPuzzle()
{
    // Loop livello: esplori, cerchi e trovi indizi, poi alla
    // fine risolvi l'enigma. Senza indizi non si apre.
    if (!_puzzle.solved() && cluesFound() < 3)
    {
        openDialogue("SERRATURA DEL MULINO",
                     "Un conto di fiammiferi. Non lo capisci ancora.",
                     "Esplora il villaggio: casa, cartelli, animali, impronte.");
        return;
    }
    ensureFreeMatches();
    _puzzleOpen = true;
    cancelHeldMatch();
    _puzzleResult = 0;
    b2Body_SetLinearVelocity(_player, { 0.0f, 0.0f });
    LOG_INFO(false, "Enigma 001 aperto, parte=", _puzzle.phase);
}

void PlatformLevelScene::closePuzzle()
{
    _puzzleOpen = false;
    cancelHeldMatch();
    setPuzzleCursor(false);
}

void PlatformLevelScene::checkPuzzleAdvance()
{
    if (!_puzzle.advanceFree())
        return;
    if (_puzzle.solved())
    {
        _hasKey = true;
        toast("CHIAVE OTTENUTA");
        LOG_INFO(false, "Enigma 001 risolto, chiave ottenuta, punti=", _punti);
    }
}
// Pulsante RISPONDI: giusto avanza, sbagliato costa punti.
void PlatformLevelScene::answerPuzzle()
{
    if (_puzzle.solved() || _puzzleResult != 0)
        return;
    if (freeArrangementSolved())
    {
        _puzzleResult = 1;
        _puzzleResultTime = 4.5f;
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

void PlatformLevelScene::cancelHeldMatch(bool returnToStart)
{
    if (returnToStart)
        ensureFreeMatches(true);
    _dragMatch = -1;
    _mouseDownOnMatch = false;
    _dragMoved = false;
}

bool PlatformLevelScene::placeHeldMatch(float mx, float my)
{
    if (_dragMatch < 0 || _dragMatch >= int(_freeMatches.size()))
        return false;
    FreeMatch& f = _freeMatches[_dragMatch];
    f.cx = std::clamp(mx + _dragOffX, RIGHT_X + 40, RIGHT_X + RIGHT_W - 40);
    f.cy = std::clamp(my + _dragOffY, 150.0f, 620.0f);
    // Vicino a uno slot si aggancia; lontano resta libero e
    // anche disordinato, come vuole lordcambion.
    std::vector<MatchSeg> base, slots;
    figureMatches(_puzzle.phase, base, slots);
    float best = 72.0f;
    for (const MatchSeg& slot : slots)
    {
        const float cx = (slot.x1 + slot.x2) / 2.0f;
        const float cy = (slot.y1 + slot.y2) / 2.0f;
        bool occupied = false;
        for (int i = 0; i < int(_freeMatches.size()); i++)
            if (i != _dragMatch &&
                std::hypot(_freeMatches[i].cx - cx,
                           _freeMatches[i].cy - cy) < 45.0f)
                occupied = true;
        if (occupied)
            continue;
        const float d = std::hypot(f.cx - cx, f.cy - cy);
        if (d < best)
        {
            best = d;
            f.cx = cx; f.cy = cy;
            f.angle = std::atan2(slot.y2 - slot.y1, slot.x2 - slot.x1);
            f.len = std::hypot(slot.x2 - slot.x1, slot.y2 - slot.y1);
        }
    }
    _moves++;
    cancelHeldMatch();
    _puzzleMsg = "FIAMMIFERO POSATO: RISPONDI O CONTINUA A SPOSTARE";
    _puzzleMsgTime = 2.2f;
    return true;
}

void PlatformLevelScene::puzzleMouseDown(float mx, float my, int clicks)
{
    if (_puzzleResult != 0)
        return;

    const bool onExit = inside(mx, my, EXIT_X, ANSWER_Y, EXIT_W, BTN_H);
    const bool onAnswer =
        inside(mx, my, ANSWER_X, ANSWER_Y, ANSWER_W, BTN_H);
    const bool onReset =
        inside(mx, my, RESET_X, ANSWER_Y, RESET_W, BTN_H);
    int onHint = -1;
    for (int i = 0; i < 3; i++)
        if (inside(mx, my, HINT_X[i], HINT_Y, HINT_W, HINT_H))
            onHint = i;

    if (onExit)
    {
        closePuzzle();
        return;
    }
    if (_puzzle.solved())
        return;
    if (onAnswer)
    {
        cancelHeldMatch();
        answerPuzzle();
        return;
    }
    if (onReset)
    {
        cancelHeldMatch();
        ensureFreeMatches(true);
        _puzzleMsg = "FIAMMIFERI A POSTO";
        _puzzleMsgTime = 2.0f;
        return;
    }
    if (onHint >= 0)
    {
        const int level = _hintLevel[_puzzle.phase];
        if (onHint < level)
            return;
        if (onHint > level)
        {
            _puzzleMsg =
                "PRIMA IL SUGGERIMENTO " + std::to_string(level + 1);
            _puzzleMsgTime = 2.5f;
            return;
        }
        if (_piume <= 0)
        {
            _puzzleMsg = "TI SERVE UNA PIUMA INDIZIO: ESAMINA LA SCENA";
            _puzzleMsgTime = 3.0f;
            return;
        }
        _piume--;
        _hintLevel[_puzzle.phase]++;
        LOG_INFO(false, "Suggerimento usato, piume rimaste=", _piume);
        return;
    }

    ensureFreeMatches();
    if (_dragMatch >= 0 && !_mouseDownOnMatch)
    {
        if (clicks >= 2)
        {
            _freeMatches[_dragMatch].angle += 0.7854f;
            _puzzleMsg = "RUOTATO: CLICCA PER POSARLO";
            _puzzleMsgTime = 2.0f;
            return;
        }
        placeHeldMatch(mx, my);
        return;
    }
    // Tutti spostabili: prende il piu' vicino, anche fuori
    // dall'uguale, anche per fare casino e disordinarli.
    int picked = -1;
    float best = 78.0f;
    for (int i = 0; i < int(_freeMatches.size()); i++)
    {
        const FreeMatch& f = _freeMatches[i];
        const MatchSeg seg = {
            f.cx - std::cos(f.angle) * f.len / 2,
            f.cy - std::sin(f.angle) * f.len / 2,
            f.cx + std::cos(f.angle) * f.len / 2,
            f.cy + std::sin(f.angle) * f.len / 2 };
        const float d = distToSeg(mx, my, seg);
        if (d < best) { best = d; picked = i; }
    }
    if (picked < 0)
        return;
    if (clicks >= 2)
    {
        _freeMatches[picked].angle += 0.7854f;
        _puzzleMsg = "RUOTATO";
        _puzzleMsgTime = 1.6f;
        return;
    }
    _dragMatch = picked;
    _dragOffX = _freeMatches[picked].cx - mx;
    _dragOffY = _freeMatches[picked].cy - my;
    _mouseDownX = mx;
    _mouseDownY = my;
    _mouseDownOnMatch = true;
    _dragMoved = false;
}
void PlatformLevelScene::puzzleMouseUp(float mx, float my)
{
    if (_dragMatch < 0 || !_mouseDownOnMatch)
        return;
    _mouseDownOnMatch = false;
    if (!_dragMoved &&
        std::hypot(mx - _mouseDownX, my - _mouseDownY) < 10.0f)
    {
        // Click semplice: resta in mano, il prossimo click lo posa.
        _puzzleMsg = "PRESO: CLICCA DOVE VUOI POSARLO";
        _puzzleMsgTime = 2.5f;
        return;
    }
    placeHeldMatch(mx, my);
}

bool PlatformLevelScene::nearHouseDoor() const
{
    const b2Vec2 pos = b2Body_GetPosition(_player);
    return !_insideHouse && !_puzzleOpen &&
           std::fabs(pos.x - HOUSE_DOOR_X) < 0.55f &&
           std::fabs((pos.y - formSpec(_animal).halfH) -
                     HOUSE_DOOR_FEET_Y) < 0.45f;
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
    _houseX = HOUSE_DOOR_SCREEN_X;
    _houseFeetY = HOUSE_FLOOR_Y;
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
    _houseX = std::clamp(_houseX + _moveInput * 230.0f * dt,
                         250.0f, 1030.0f);
    if (_moveInput != 0.0f && _houseGrounded)
        _walk += dt * 9.0f;
    _runBlend += ((_moveInput != 0.0f && _houseGrounded ? 0.65f : 0.0f) -
                  _runBlend) * std::min(1.0f, dt * 10.0f);

    if (_jumpPressed && _houseGrounded)
    {
        _houseVy = -330.0f;
        _houseGrounded = false;
        _squash = -0.55f;
    }
    if (!_houseGrounded)
    {
        _houseVy += 900.0f * dt;
        _houseFeetY += _houseVy * dt;
        if (_houseFeetY >= HOUSE_FLOOR_Y)
        {
            _houseFeetY = HOUSE_FLOOR_Y;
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

}

void PlatformLevelScene::renderHouseInterior(SDL_Renderer* r)
{
    // Interno tutto sprite/tile via SpriteFactory: parete,
    // pietra, pavimento, travi, porta, finestra, camino,
    // tavolo, nido, tappeto, mensola, lampada e quadro sono
    // PNG dei fogli interior/objects/tiles. Niente rettangoli
    // o cerchi vettoriali per mondo e oggetti; restano solo
    // testo e prompt UI.
    draw::rect(r, 0, 0, 1280, 720, Col{ 38, 34, 38, 255 });
    // Stanza grande quanto la casa fuori: Coccode dentro non
    // e' minuscolo, usa la stessa scala visiva del livello.
    constexpr float ROOM_X = 180.0f, ROOM_W = 920.0f;
    constexpr float WALL_Y = 250.0f, FLOOR_Y = HOUSE_FLOOR_Y;
    // Dentro niente tetto esterno e niente striscia verde:
    // soffitto con travi sprite sopra la parete.
    for (float x = ROOM_X; x < ROOM_X + ROOM_W; x += 80)
        interiorSprite(r, 16, x, WALL_Y - 80, 80, 80);
    interiorSprite(r, 3, ROOM_X, WALL_Y - 18, ROOM_W, 34);
    for (float x = ROOM_X; x < ROOM_X + ROOM_W; x += 80)
    {
        interiorSprite(r, 0, x, WALL_Y, 80, 80);
        interiorSprite(r, 0, x, WALL_Y + 80, 80, 80);
        interiorSprite(r, 0, x, WALL_Y + 160, 80, 80);
        interiorSprite(r, 1, x, 490, 80, 120);
    }
    interiorSprite(r, 3, ROOM_X, WALL_Y, ROOM_W, 34);
    interiorSprite(r, 3, ROOM_X, WALL_Y, 30, FLOOR_Y - WALL_Y);
    interiorSprite(r, 3, ROOM_X + ROOM_W - 30, WALL_Y, 30,
                   FLOOR_Y - WALL_Y);
    for (float x = ROOM_X; x < ROOM_X + ROOM_W; x += 80)
        interiorSprite(r, 2, x, FLOOR_Y, 80, 52);
    interiorSprite(r, 7, 470, FLOOR_Y - 6, 360, 50);
    shadowSprite(r, HOUSE_DOOR_SCREEN_X, FLOOR_Y + 3, 76);
    tile(r, 49, HOUSE_DOOR_SCREEN_X - 32, FLOOR_Y - 128, 64);
    tile(r, 50, HOUSE_DOOR_SCREEN_X - 32, FLOOR_Y - 64, 64);
    tile(r, 51, HOUSE_WINDOW_X - 42, 330, 84);
    objectSprite(r, 3, HOUSE_WINDOW_X + 14, 414, 44, 44);
    interiorSprite(r, 10, 560, 292, 64, 80);
    interiorSprite(r, 8, 552, 372, 160, 80);
    interiorSprite(r, 9, 608, 250, 80, 80);
    shadowSprite(r, HOUSE_TABLE_X, FLOOR_Y + 3, 180);
    interiorSprite(r, 5, HOUSE_TABLE_X - 88, FLOOR_Y - 64, 176, 64);
    // Foglio piccolo sul tavolo, da ispezionare con E: fuori
    // dal primo piano niente scritte e fiammiferi giganti.
    blit(r, cachedSprite("paper"), HOUSE_TABLE_X - 34,
         FLOOR_Y - 72, 68, 34);
    shadowSprite(r, HOUSE_NEST_X, FLOOR_Y + 3, 110);
    interiorSprite(r, 6, HOUSE_NEST_X - 55, FLOOR_Y - 55, 110, 55);
    shadowSprite(r, HOUSE_FIRE_X, FLOOR_Y + 3, 130);
    interiorSprite(r, 4, HOUSE_FIRE_X - 65, FLOOR_Y - 210, 130, 210);

    coccode_actor::State actor;
    actor.time = _time;
    actor.walk = _walk;
    actor.dir = _dir;
    actor.run = _runBlend;
    actor.air = _airBlend;
    actor.squash = _squash;
    actor.grounded = _houseGrounded;

    actor.animal = _animal;
    shadowSprite(r, _houseX, _houseFeetY + 2, 44);
    coccode_actor::drawCoccode(r, _houseX, _houseFeetY, 64.0f, actor, 52.0f);

    struct Prompt { float x; const char* label; };
    const Prompt prompts[5] = {
        { HOUSE_DOOR_SCREEN_X, "E" },
        { HOUSE_WINDOW_X, "E" },
        { HOUSE_TABLE_X, "E" },
        { HOUSE_NEST_X, "E" },
        { HOUSE_FIRE_X, "E" },
    };
    for (const Prompt& prompt : prompts)
    {
        if (std::fabs(_houseX - prompt.x) >= 58.0f)
            continue;
        roundedRect(r, prompt.x - 24, 498, 48, 34, 10,
                    Col{ 24, 24, 28, 215 });
        textCenter(r, prompt.x, 507, prompt.label, YELLOW, 1.65f);
        break;
    }
    if (_toastTime > 0.0f)
    {
        roundedRect(r, 390, 92, 500, 46, 12, Col{ 24, 24, 28, 205 });
        textCenter(r, 640, 106, _toast, YELLOW, 2.0f);
    }
}

void PlatformLevelScene::renderPuzzleWorld(SDL_Renderer* r, float scale)
{
    auto SX = [&](float wx) { return (wx - _camX) * scale + 640.0f; };
    auto SY = [&](float wy) { return 360.0f - (wy - _camY) * scale; };

    // Animali del villaggio nella scena: si parla con loro,
    // capiti solo in forma pollo.
    // Impronte sprite appoggiate sulla superficie del ponte/
    // sentiero, non fluttuanti in aria.
    bgSprite(r, 8, SX(14.35f), SY(3.04f), 1.9f * scale, 0.36f * scale);
    bgSprite(r, 8, SX(24.7f), SY(2.54f), 1.9f * scale, 0.36f * scale);
    const float npcH = 38.0f * _zoom;
    // Piedi sulla superficie vera e ombra a terra: Nonna sul
    // piano a 2,5 m, Pina sul grass a 2,5 m (prima stava a
    // 3,0 m e volava mezzo metro sopra il terreno).
    const float nonnaX = 6.25f + std::sin(_time * 0.55f) * 0.22f;
    const float pinaX = 22.75f + std::sin(_time * 0.7f + 2.0f) * 0.25f;
    shadowSprite(r, SX(nonnaX), SY(2.5f) + 2.0f * _zoom, 30.0f * _zoom);
    coccode_actor::drawAnimal(r, "chicken_walk", SX(nonnaX), SY(2.5f),
                              npcH, std::cos(_time * 0.55f) >= 0 ? 1 : -1,
                              _time, 0.875f);
    shadowSprite(r, SX(pinaX), SY(2.5f) + 2.0f * _zoom, 30.0f * _zoom);
    coccode_actor::drawAnimal(r, "duck_walk", SX(pinaX), SY(2.5f),
                              npcH, std::cos(_time * 0.7f + 2.0f) >= 0 ? 1 : -1,
                              _time, 0.875f);

    // Porta della casa: prompt piccolo solo davanti alla porta.
    if (nearHouseDoor())
    {
        const float x = SX(HOUSE_DOOR_X);
        const float y = SY(HOUSE_DOOR_FEET_Y + 1.18f);
        roundedRect(r, x - 24, y - 18, 48, 34, 10,
                    Col{ 24, 24, 28, 215 });
        textCenter(r, x, y - 9, "E", YELLOW, 1.8f);
    }

    // Il mulino con il tavolo delle scritte. A enigma risolto
    // la ruota gira: la scena e' cambiata.
    const float mx = SX(STATION_X);
    const float groundY = SY(STATION_FEET_Y);
    if (mx > -220 && mx < 1500)
    {
        // Mulino intero sprite appoggiato a terra, ruota sul
        // fianco e tavolo davanti: niente pezzi fluttuanti.
        const float millW = 190.0f * _zoom;
        bgSprite(r, 6, mx - millW / 2, groundY - millW, millW, millW);
        Sprite* wheel = cachedSprite("interior_12");
        if (wheel)
            wheel->render(r, RectF(mx - 118.0f * _zoom,
                                   groundY - 118.0f * _zoom,
                                   104.0f * _zoom, 104.0f * _zoom),
                          [](const Vec2Df& q) { return q; },
                          Point(1, 1),
                          _puzzle.solved() ? -_time * 70.0f : -20.0f,
                          SDL_FLIP_NONE);
        interiorSprite(r, 5, mx - 42.0f * _zoom,
                       groundY - 34.0f * _zoom,
                       84.0f * _zoom, 34.0f * _zoom);
        interiorSprite(r, _hasKey ? 17 : 18, mx - 20.0f * _zoom,
                       groundY - 58.0f * _zoom,
                       40.0f * _zoom, 40.0f * _zoom);
        if (nearPuzzleStation() && !_puzzleOpen)
        {
            roundedRect(r, mx - 24, groundY - 248.0f * _zoom, 48, 34, 10,
                        Col{ 24, 24, 28, 215 });
            textCenter(r, mx, groundY - 238.0f * _zoom, "E",
                       YELLOW, 1.8f);
        }
    }

    // Cancello alto: si abbassa solo a enigma risolto.
    const float gateX = SX(28.35f);
    const float gateW = 1.2f * scale;
    const float gateBottom = SY(2.5f);
    const float gateTop = SY(8.8f - 6.3f * _gateOpenT);
    if (gateX > -120 && gateX < 1400 && _gateOpenT < 1.0f)
    {
        bgSprite(r, 10, gateX, gateTop, gateW, gateBottom - gateTop);
        if (!_gateUnlocked)
            interiorSprite(r, 18, gateX + gateW / 2 - 24.0f * _zoom,
                           SY(4.15f), 48.0f * _zoom, 48.0f * _zoom);
        if (_hasKey && !_gateUnlocked && nearestHotspot() == 6)
        {
            roundedRect(r, gateX + gateW / 2 - 24, SY(5.25f), 48, 34, 10,
                        Col{ 24, 24, 28, 215 });
            textCenter(r, gateX + gateW / 2, SY(5.25f) + 9, "E",
                       YELLOW, 1.8f);
        }
    }

    // Hotspot vicino: piccolo rombo e prompt, come esaminare
    // una scena illustrata.
    const int hot = nearestHotspot();
    if (hot >= 0 && !_dialogueOpen && !_puzzleOpen &&
        !nearHouseDoor() && !nearPuzzleStation())
    {
        const float x = SX(HOTSPOTS[hot].x);
        const float y = SY(HOTSPOTS[hot].feetY + 1.05f) +
                        std::sin(_time * 4.0f) * 4.0f;
        interiorSprite(r, 15, x - 13, y - 13, 26, 26);
        roundedRect(r, x - 24, y - 52, 48, 34, 10,
                    Col{ 24, 24, 28, 215 });
        textCenter(r, x, y - 43, "E", YELLOW, 1.6f);
    }

    // HUD discreto sprite: uovo/piume/punti piccoli in alto,
    // obiettivo una riga leggibile senza coprire la scena.
    interiorSprite(r, 14, 18, 14, 38, 38);
    text(r, 60, 26, "x " + std::to_string(_eggCollected ? 1 : 0), DBROWN, 2.4f);
    featherIcon(r, 132, 33, 34, _piume > 0);
    text(r, 154, 26, "x " + std::to_string(_piume), DBROWN, 2.4f);
    text(r, 214, 26, "PUNTI " + std::to_string(_punti), DBROWN, 2.0f);
    const std::string objective =
        _eggDelivered ? "CAPITOLO COMPLETATO"
        : _eggCollected ? "TORNA AL POLLAIO E CONSEGNA L'UOVO"
        : _gateUnlocked ? "PRENDI L'UOVO OLTRE IL CANCELLO"
        : _hasKey ? "APRI IL CANCELLO CON LA CHIAVE"
        : cluesFound() < 3 ? "ESPLORA: CERCA INDIZI NEL VILLAGGIO"
        : "VAI AL MULINO E RISOLVI L'ENIGMA";
    roundedRect(r, 640 - textWidth(objective, 1.6f) / 2 - 16, 14,
                textWidth(objective, 1.6f) + 32, 38, 10,
                Col{ 248, 232, 196, 220 });
    textCenter(r, 640, 25, objective, DBROWN, 1.6f);
}

// Riquadro dialogo in basso: nome, testo, continua con E.
void PlatformLevelScene::renderDialogue(SDL_Renderer* r)
{
    if (!_dialogueOpen)
        return;
    roundedRect(r, 140, 516, 1000, 150, 16, Col{ 248, 232, 196, 248 });
    rectOutline(r, 140, 516, 1000, 150, DBROWN, 4);
    rectOutline(r, 150, 526, 980, 130, BRASS, 2);
    roundedRect(r, 168, 492, 330, 44, 10, PETROL);
    rectOutline(r, 168, 492, 330, 44, DBROWN, 3);
    textCenter(r, 333, 504, _dialogueName,
               Col{ 255, 240, 205, 255 }, 1.9f);
    text(r, 196, 556, _dialogueLine1, DBROWN, 2.0f);
    text(r, 196, 592, _dialogueLine2, DBROWN, 2.0f);
    const float bob = std::sin(_time * 5.0f) * 3.0f;
    triangle(r, 1086, 622 + bob, 1102, 622 + bob, 1094, 638 + bob,
             Col{ 138, 44, 38, 255 });
    text(r, 196, 632, "E / CLICK: CONTINUA", GREY, 1.4f);
}

// Schermata enigma: a sinistra il testo con numero, punti e
// piume; a destra i fiammiferi grandi da trascinare, con
// RISPONDI, RESET ed ESCI in alto.
void PlatformLevelScene::renderPuzzle(SDL_Renderer* r)
{
    draw::rect(r, 0, 0, 1280, 720, Col{ 44, 58, 52, 255 });
    for (int i = 0; i < 40; i++)
        ellipse(r, hash01(i * 3) * 1280, hash01(i * 7 + 1) * 720,
                60, 18, Col{ 255, 255, 255, 14 });

    // --- Pannello testo sinistra, crema e verde villaggio ---
    roundedRect(r, LEFT_X + 6, LEFT_Y + 8, LEFT_W, LEFT_H, 16,
                Col{ 20, 30, 26, 160 });
    roundedRect(r, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, 16,
                Col{ 248, 232, 196, 255 });
    rectOutline(r, LEFT_X, LEFT_Y, LEFT_W, LEFT_H, DBROWN, 4);
    // Fascia alta: numero enigma, punti, piume.
    roundedRect(r, LEFT_X, LEFT_Y, LEFT_W, 74, 16, DGREEN);
    draw::rect(r, LEFT_X, LEFT_Y + 44, LEFT_W, 30, DGREEN);
    text(r, LEFT_X + 24, LEFT_Y + 16, "ENIGMA 001",
         Col{ 255, 240, 205, 255 }, 2.3f);
    text(r, LEFT_X + 24, LEFT_Y + 46, "LA SERRATURA DEL MULINO",
         Col{ 255, 240, 205, 255 }, 1.5f);
    textCenter(r, LEFT_X + 292, LEFT_Y + 12,
               std::to_string(_punti), YELLOW, 2.6f);
    textCenter(r, LEFT_X + 292, LEFT_Y + 46, "PUNTI",
               Col{ 255, 240, 205, 255 }, 1.4f);
    featherIcon(r, LEFT_X + 356, LEFT_Y + 30, 34, _piume > 0);
    textCenter(r, LEFT_X + 356, LEFT_Y + 50,
               std::to_string(_piume), Col{ 255, 240, 205, 255 }, 1.6f);

    const char* partTitle[1] = {
        "IL CONTO DELLA SERRATURA",
    };
    float ty = LEFT_Y + 98;
    auto line = [&](const std::string& s, Col c, float sc) {
        text(r, LEFT_X + 28, ty, s, c, sc);
        ty += sc * 10.0f + 5.0f;
    };
    if (_puzzle.solved())
    {
        line("CORRETTO!", DGREEN, 2.6f);
        line("Il conto e' vero: 0 + 2 = 2.", DBROWN, 1.8f);
        line("Nel pollaio non resta nessuna uova,", DBROWN, 1.8f);
        line("due sono al sicuro in casa.", DBROWN, 1.8f);
        line("La serratura lascia la chiave.", DBROWN, 1.8f);
        line("Punti: " + std::to_string(_punti), PETROL, 2.0f);
    }
    else
    {
        line(partTitle[0], Col{ 138, 44, 38, 255 }, 1.9f);
        line("Sposta un solo fiammifero", DBROWN, 1.8f);
        line("e rendi vero il conto.", DBROWN, 1.8f);
        line("Sei uova contate la sera.", DBROWN, 1.8f);
        line("Due al sicuro in casa.", DBROWN, 1.8f);
        line("Nel pollaio: nessuna.", DBROWN, 1.8f);
        interiorSprite(r, 18, LEFT_X + 132, ty + 150, 136, 136);
    }

    // Suggerimento sbloccato, sopra i bottoni 1 2 3.
    const char* hints[1][3] = {
        { "Il primo numero deve dire",
          "Il sei puo' diventare",
          "Sposta il centro del sei" },
    };
    const char* hints2[1][3] = {
        { "quante uova restano nel pollaio.", "un altro numero.", "in alto a destra." },
    };
    if (!_puzzle.solved() && _hintLevel[_puzzle.phase] > 0)
    {
        const int h = _hintLevel[_puzzle.phase] - 1;
        roundedRect(r, LEFT_X + 20, 500, LEFT_W - 40, 78, 10,
                    Col{ 238, 246, 224, 255 });
        rectOutline(r, LEFT_X + 20, 500, LEFT_W - 40, 78, DGREEN, 2);
        featherIcon(r, LEFT_X + 46, 528, 28, true);
        text(r, LEFT_X + 68, 514,
             "SUGGERIMENTO " + std::to_string(h + 1), DGREEN, 1.5f);
        text(r, LEFT_X + 68, 538, hints[0][h], DBROWN, 1.55f);
        text(r, LEFT_X + 68, 560, hints2[0][h], DBROWN, 1.55f);
    }
    text(r, LEFT_X + 28, HINT_Y - 26, "SUGGERIMENTI (1 PIUMA)",
         DBROWN, 1.5f);
    for (int i = 0; i < 3; i++)
    {
        const bool unlocked = !_puzzle.solved() &&
                              i < _hintLevel[_puzzle.phase];
        puzzleButton(r, HINT_X[i], HINT_Y, HINT_W, HINT_H,
                     std::to_string(i + 1),
                     unlocked ? DGREEN : Col{ 246, 226, 182, 255 },
                     unlocked ? Col{ 255, 240, 205, 255 } : DBROWN,
                     inside(_mouseX, _mouseY, HINT_X[i], HINT_Y,
                            HINT_W, HINT_H));
    }

    // --- Area fiammiferi destra, chiara e grande ---
    roundedRect(r, RIGHT_X + 6, RIGHT_Y + 8, RIGHT_W, RIGHT_H, 16,
                Col{ 20, 30, 26, 160 });
    roundedRect(r, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, 16,
                Col{ 252, 244, 222, 255 });
    rectOutline(r, RIGHT_X, RIGHT_Y, RIGHT_W, RIGHT_H, DBROWN, 4);
    // Primo piano del foglio sul tavolo: i fiammiferi stanno
    // sul foglio, proporzionati a lui, non giganti nel mondo.
    blit(r, cachedSprite("paper_blank"), RIGHT_X + 54, 132, 672, 492);

    const bool hoverAnswer = inside(_mouseX, _mouseY, ANSWER_X,
                                    ANSWER_Y, ANSWER_W, BTN_H);
    const bool hoverReset = inside(_mouseX, _mouseY, RESET_X,
                                   ANSWER_Y, RESET_W, BTN_H);
    const bool hoverExit = inside(_mouseX, _mouseY, EXIT_X,
                                  ANSWER_Y, EXIT_W, BTN_H);
    puzzleButton(r, ANSWER_X, ANSWER_Y, ANSWER_W, BTN_H, "RISPONDI",
                 DGREEN, Col{ 255, 240, 205, 255 }, hoverAnswer);
    puzzleButton(r, RESET_X, ANSWER_Y, RESET_W, BTN_H, "RESET",
                 Col{ 246, 226, 182, 255 }, DBROWN, hoverReset);
    puzzleButton(r, EXIT_X, ANSWER_Y, EXIT_W, BTN_H,
                 _puzzle.solved() ? "AL CANCELLO" : "ESCI",
                 Col{ 86, 150, 196, 255 }, WHITE, hoverExit);
    text(r, RIGHT_X + 28, ANSWER_Y + 6,
         _puzzle.solved() ? "ENIGMA RISOLTO" : "UN SOLO CONTO",
         DBROWN, 1.8f);
    text(r, RIGHT_X + 28, ANSWER_Y + 32,
         "MOSSE: " + std::to_string(_moves),
         PETROL, 1.55f);

    if (_puzzle.solved())
    {
        interiorSprite(r, 17, 762, 330, 184, 184);
        textCenter(r, 854, 596, "CHIAVE OTTENUTA", DGREEN, 2.4f);
    }
    else
    {
        ensureFreeMatches();
        interiorSprite(r, 5, 560, 606, 588, 58);
        int hoverMatch = _dragMatch;
        if (hoverMatch < 0)
        {
            float best = 78.0f;
            for (int i = 0; i < int(_freeMatches.size()); i++)
            {
                const FreeMatch& f = _freeMatches[i];
                const MatchSeg seg = {
                    f.cx - std::cos(f.angle) * f.len / 2,
                    f.cy - std::sin(f.angle) * f.len / 2,
                    f.cx + std::cos(f.angle) * f.len / 2,
                    f.cy + std::sin(f.angle) * f.len / 2 };
                const float d = distToSeg(_mouseX, _mouseY, seg);
                if (d < best) { best = d; hoverMatch = i; }
            }
        }
        // Slot appositi sempre visibili: tratteggiati vuoti,
        // verde quello vicino al fiammifero trascinato.
        std::vector<MatchSeg> baseMatches, slotSegs;
        figureMatches(_puzzle.phase, baseMatches, slotSegs);
        for (const MatchSeg& slot : slotSegs)
        {
            const float slotCx = (slot.x1 + slot.x2) / 2.0f;
            const float slotCy = (slot.y1 + slot.y2) / 2.0f;
            bool occupied = false;
            for (int i = 0; i < int(_freeMatches.size()); i++)
                if (i != _dragMatch &&
                    std::hypot(_freeMatches[i].cx - slotCx,
                               _freeMatches[i].cy - slotCy) < 45.0f)
                    occupied = true;
            if (occupied)
                continue;
            bool nearDrag = false;
            if (_dragMatch >= 0 &&
                _dragMatch < int(_freeMatches.size()))
            {
                const FreeMatch& f = _freeMatches[_dragMatch];
                nearDrag = std::hypot(f.cx - (slot.x1 + slot.x2) / 2,
                                      f.cy - (slot.y1 + slot.y2) / 2) < 72.0f;
            }
            drawMatch(r, slot, true, false, nearDrag);
        }
        for (int i = 0; i < int(_freeMatches.size()); i++)
        {
            const FreeMatch& f = _freeMatches[i];
            const MatchSeg seg = {
                f.cx - std::cos(f.angle) * f.len / 2,
                f.cy - std::sin(f.angle) * f.len / 2,
                f.cx + std::cos(f.angle) * f.len / 2,
                f.cy + std::sin(f.angle) * f.len / 2 };
            drawMatch(r, seg, false, i == _dragMatch,
                      i == hoverMatch);
        }
        bool hoverHint = false;
        for (int i = 0; i < 3; i++)
            hoverHint = hoverHint ||
                inside(_mouseX, _mouseY, HINT_X[i], HINT_Y,
                       HINT_W, HINT_H);
        setPuzzleCursor(hoverMatch >= 0 || hoverAnswer || hoverReset ||
                        hoverExit || hoverHint);
        textCenter(r, 854, 646,
                   _dragMatch >= 0 ? "ROTELLA / R" : "",
                   DBROWN, 1.35f);
    }

    if (_puzzleMsgTime > 0.0f && _puzzleResult == 0)
    {
        roundedRect(r, 590, 150, 528, 46, 12, Col{ 248, 232, 196, 245 });
        rectOutline(r, 590, 150, 528, 46, DBROWN, 3);
        textCenter(r, 854, 164, _puzzleMsg,
                   Col{ 138, 44, 38, 255 }, 1.7f);
    }

    // Schermata soluzione: prima/dopo affiancati, fiammiferi
    // cambiati evidenziati, spiegazione e punti. Struttura
    // nostra, niente termini o asset di altri giochi.
    if (_puzzleResult != 0)
    {
        draw::rect(r, 0, 0, 1280, 720, Col{ 30, 40, 36, 150 });
        roundedRect(r, 150, 92, 980, 536, 20,
                    Col{ 248, 232, 196, 255 });
        rectOutline(r, 150, 92, 980, 536, DBROWN, 5);
        rectOutline(r, 162, 104, 956, 512, BRASS, 3);
        if (_puzzleResult > 0)
        {
            textCenter(r, 640, 122, "Corretto!", DGREEN, 4.0f);
            textCenter(r, 390, 190, "PRIMA", DBROWN, 2.2f);
            textCenter(r, 760, 190, "DOPO", DGREEN, 2.2f);
            // Miniature prima/dopo: stessa figura, scala 0.42.
            std::vector<MatchSeg> before, slots;
            figureMatches(_puzzle.phase, before, slots);
            std::vector<MatchSeg> after;
            {
                const int digits[3] = { 0, 2, 2 };
                const float cellX[3] = { 540.0f, 790.0f, 1040.0f };
                for (int cell = 0; cell < 3; cell++)
                {
                    if (cell == 1)
                    {
                        after.push_back({ 672, 373, 752, 373 });
                        after.push_back({ 712, 333, 712, 413 });
                    }
                    if (cell == 2)
                    {
                        after.push_back({ 922, 348, 1002, 348 });
                        after.push_back({ 922, 398, 1002, 398 });
                    }
                    for (int seg = 0; seg < 7; seg++)
                        if (digitHas(digits[cell], seg))
                            after.push_back(digitSeg(cellX[cell], 285.0f, seg));
                }
            }
            auto mini = [&](const std::vector<MatchSeg>& segs,
                            float ox, bool highlightChanged) {
                for (const MatchSeg& m : segs)
                {
                    MatchSeg q = {
                        ox + (m.x1 - 540.0f) * 0.38f,
                        238.0f + (m.y1 - 285.0f) * 0.38f,
                        ox + (m.x2 - 540.0f) * 0.38f,
                        238.0f + (m.y2 - 285.0f) * 0.38f };
                    bool changed = false;
                    if (highlightChanged)
                    {
                        changed = true;
                        for (const MatchSeg& b : before)
                            if (std::hypot(m.x1 - b.x1, m.y1 - b.y1) < 2 &&
                                std::hypot(m.x2 - b.x2, m.y2 - b.y2) < 2)
                                changed = false;
                    }
                    drawMatch(r, q, false, false, changed);
                }
            };
            mini(before, 250.0f, false);
            // Freccia tra prima e dopo.
            draw::line(r, 540, 292, 596, 292, PETROL, 7);
            triangle(r, 596, 276, 596, 308, 626, 292, PETROL);
            mini(after, 640.0f, true);
            const char* explain[1][3] = {
                { "Il centro del sei va in alto a destra:",
                  "nel pollaio restano zero uova,",
                  "due sono in casa: 0 + 2 = 2." },
            };
            float ey = 430.0f;
            for (int i = 0; i < 3; i++)
            {
                textCenter(r, 640, ey, explain[0][i],
                           DBROWN, 2.0f);
                ey += 34.0f;
            }
            textCenter(r, 640, 552,
                       "PUNTI: " + std::to_string(_punti), PETROL, 2.6f);
        }
        else
        {
            textCenter(r, 640, 250, "Non e' cosi'...",
                       Col{ 138, 44, 38, 255 }, 4.0f);
            textCenter(r, 640, 340,
                       "Punti: " + std::to_string(_punti) +
                           ". Riprova, con calma.",
                       DBROWN, 2.2f);
        }
    }
}

void PlatformLevelScene::event(SDL_Event& evt)
{
    Scene::event(evt);

    // Mouse del grande enigma: coordinate logiche 1280x720.
    if (evt.type == SDL_MOUSEMOTION)
    {
        draw::mouseLogical(Game::instance()->window()->renderer(),
                                  evt.motion.x, evt.motion.y,
                                  &_mouseX, &_mouseY);
        if (_puzzleOpen && _mouseDownOnMatch &&
            std::hypot(_mouseX - _mouseDownX,
                       _mouseY - _mouseDownY) >= 10.0f)
        {
            _dragMoved = true;
            if (_dragMatch >= 0 &&
                _dragMatch < int(_freeMatches.size()))
            {
                _freeMatches[_dragMatch].cx =
                    std::clamp(_mouseX + _dragOffX, RIGHT_X + 40,
                               RIGHT_X + RIGHT_W - 40);
                _freeMatches[_dragMatch].cy =
                    std::clamp(_mouseY + _dragOffY, 150.0f, 620.0f);
            }
        }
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
        if (_chapterEnd)
        {
            if (mx >= 390 && mx <= 630 && my >= 470 && my <= 534)
            {
                Game::instance()->popSceneLater();
                Game::instance()->popSceneLater();
                Game::instance()->popSceneLater();
            }
            else if (mx >= 660 && mx <= 900 && my >= 470 && my <= 534)
                toast("LIVELLO 2 BLOCCATO NELLA DEMO");
        }
        else if (_puzzleOpen)
            puzzleMouseDown(mx, my, evt.button.clicks);
        else if (_dialogueOpen)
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
                if (std::fabs(wx - HOTSPOTS[i].x) < 0.85f &&
                    wy > HOTSPOTS[i].feetY - 0.3f &&
                    wy < HOTSPOTS[i].feetY + 1.7f)
                    clicked = i;
            if (clicked == 5 && nearPuzzleStation())
                openPuzzle();
            else if (clicked >= 0 && nearestHotspot() == clicked)
                examineHotspot(clicked);
            else if (clicked >= 0)
                toast("AVVICINATI PER ESAMINARE");
            else if (nearHouseDoor())
                enterHouse();
            else if (nearPuzzleStation())
                openPuzzle();
        }
        return;
    }
    if (evt.type == SDL_MOUSEBUTTONUP &&
        evt.button.button == SDL_BUTTON_LEFT && _puzzleOpen)
    {
        float mx, my;
        draw::mouseLogical(Game::instance()->window()->renderer(),
                                  evt.button.x, evt.button.y, &mx, &my);
        _mouseX = mx;
        _mouseY = my;
        puzzleMouseUp(mx, my);
        return;
    }

    if (evt.type == SDL_MOUSEBUTTONDOWN &&
        evt.button.button == SDL_BUTTON_RIGHT && _puzzleOpen)
    {
        cancelHeldMatch(true);
        _puzzleMsg = "FIAMMIFERO RIMESSO A POSTO";
        _puzzleMsgTime = 2.0f;
        return;
    }

    if (evt.type == SDL_MOUSEWHEEL && _puzzleOpen &&
        _dragMatch >= 0 && _dragMatch < int(_freeMatches.size()))
    {
        _freeMatches[_dragMatch].angle +=
            (evt.wheel.y > 0 ? 0.2618f : -0.2618f);
        return;
    }
    // Rotella: zoom solo in camera manuale, come nel suo GameScene.
    if (evt.type == SDL_MOUSEWHEEL && _cameraManual && !_puzzleOpen)
    {
        if (evt.wheel.y > 0)
            _zoom = std::min(2.5f, _zoom * 1.12f);
        else if (evt.wheel.y < 0)
            _zoom = std::max(0.45f, _zoom / 1.12f);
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
        else if (_insideHouse)
            exitHouse();
        else
            Game::instance()->popSceneLater();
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
            if (std::fabs(_houseX - HOUSE_DOOR_SCREEN_X) < 62.0f)
                exitHouse();
            else if (std::fabs(_houseX - HOUSE_TABLE_X) < 62.0f)
            {
                _foundHouseNote = true;
                _paperOpen = true; // si vede il foglio, non una spiegazione
            }
            else if (std::fabs(_houseX - HOUSE_WINDOW_X) < 62.0f)
                openDialogue("FINESTRA",
                             "Dal vetro si vede il mulino e il cancello.",
                             "Le impronte piccole vanno proprio da quella parte.");
            else if (std::fabs(_houseX - HOUSE_FIRE_X) < 62.0f)
                openDialogue("CAMINO",
                             "Il fuoco e' acceso da poco. La cenere e' calda.",
                             "Chi e' passato di qui non e' lontano.");
            else if (std::fabs(_houseX - HOUSE_NEST_X) < 62.0f)
                openDialogue("NIDO",
                             "Due uova al sicuro, contate e segnate.",
                             "Le altre mancano. Bisogna ritrovarle tutte.");
        }
        else if (_eggCollected && !_eggDelivered &&
                 std::fabs(b2Body_GetPosition(_player).x - SPAWN_X) < 1.4f)
        {
            _eggDelivered = true;
            _chapterEnd = true;
            auto& progress = CoccodeGame::game()->progress;
            if (!progress.completed[_levelIndex])
            {
                progress.completed[_levelIndex] = true;
                progress.eggs = std::max(progress.eggs, 1);
            }
            toast("UOVO CONSEGNATO");
        }
        else if (nearHouseDoor())
            enterHouse();
        else if (nearPuzzleStation())
            openPuzzle();
        else if (nearestHotspot() >= 0)
            examineHotspot(nearestHotspot());
        break;
    case SDLK_r:
        if (_puzzleOpen && _dragMatch >= 0 &&
            _dragMatch < int(_freeMatches.size()))
        {
            _freeMatches[_dragMatch].angle += 0.2618f;
            break;
        }
        // R qui e' respawn, non toggleRects come nel vecchio
        // GameScene: i rettangoli/collider stanno su C.
        if (_insideHouse)
            exitHouse();
        respawn("tasto R");
        toast("RESPAWN");
        break;
    case SDLK_c:
        _collidersVisible = !_collidersVisible;
        toast(_collidersVisible ? "COLLIDER ON" : "COLLIDER OFF");
        LOG_INFO(false, "Collider ", _collidersVisible ? "ON" : "OFF");
        break;
    case SDLK_g:
        _gridVisible = !_gridVisible;
        toast(_gridVisible ? "GRIGLIA ON" : "GRIGLIA OFF");
        break;
    case SDLK_m:
        _cameraManual = !_cameraManual;
        toast(_cameraManual ? "CAMERA MANUALE: FRECCE + ROTELLA"
                            : "CAMERA SEGUE COCCODE");
        LOG_INFO(false, "Camera manuale ", _cameraManual ? "ON" : "OFF");
        break;
    case SDLK_F1:
        _debugPanel = !_debugPanel;
        break;
    case SDLK_t:
        if (_insideHouse)
        {
            _animal = !_animal;
            toast(_animal ? "FORMA POLLO" : "FORMA COCCODE");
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
        _gateOpenT = std::min(1.0f, _gateOpenT + dt * 0.45f);
    // Enigma o dialogo aperti: mondo fermo, si ragiona.
    if (_puzzleOpen || _dialogueOpen || _paperOpen || _transitionT > 0.0f)
        return;
    // Dentro casa il corpo fuori resta fermo davanti alla porta.
    if (_insideHouse)
    {
        updateHouse(dt);
        return;
    }

    const Uint8* k = SDL_GetKeyboardState(nullptr);

    // In camera manuale le frecce muovono la camera, quindi il
    // player si muove solo con A/D e salta con Spazio/W.
    _moveInput = 0.0f;
    if (k[SDL_SCANCODE_A] || (!_cameraManual && k[SDL_SCANCODE_LEFT]))
        _moveInput -= 1.0f;
    if (k[SDL_SCANCODE_D] || (!_cameraManual && k[SDL_SCANCODE_RIGHT]))
        _moveInput += 1.0f;
    _jumpHeld = k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_W] ||
                (!_cameraManual && k[SDL_SCANCODE_UP]);
    _jumpPressed = _jumpHeld && !_jumpWasHeld;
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
    const float targetVx = _moveInput * RUN_SPEED;
    const float accel = _grounded ? GROUND_ACCEL : AIR_ACCEL;
    vel.x += std::clamp(targetVx - vel.x, -accel * dt, accel * dt);

    if (_jumpPressed && _coyote > 0.0f)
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
    _gliding = !_grounded && _jumpHeld && vel.y < 1.2f;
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
    if (!_checkpointActive && pos.x >= level_clean::CHECKPOINT_X)
    {
        _checkpointActive = true;
        _respawnX = level_clean::CHECKPOINT_X;
        _respawnFeetY = level_clean::CHECKPOINT_FEET_Y;
        toast("CHECKPOINT");
        LOG_INFO(false, "Checkpoint casa attivato x=", pos.x);
    }
    if (!_eggCollected &&
        std::fabs(pos.x - level_clean::EGG_X) < 0.55f &&
        std::fabs((pos.y - formSpec(_animal).halfH) -
                  (level_clean::EGG_Y - 0.25f)) < 0.85f)
    {
        _eggCollected = true;
        toast("TORNA AL POLLAIO");
        _particles.burst(pos.x * PPM, -pos.y * PPM, 34, YELLOW, 190, 4, 220);
        LOG_INFO(false, "Uovo finale recuperato x=", pos.x, " y=", pos.y);
    }
    if (pos.y < 0.0f)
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

    if (_cameraManual)
    {
        const float camSpeed = 14.0f / _zoom;
        if (k[SDL_SCANCODE_LEFT])  _camX -= camSpeed * dt;
        if (k[SDL_SCANCODE_RIGHT]) _camX += camSpeed * dt;
        if (k[SDL_SCANCODE_UP])    _camY += camSpeed * dt;
        if (k[SDL_SCANCODE_DOWN])  _camY -= camSpeed * dt;
        _camX = std::clamp(_camX, 4.0f, 28.0f);
        _camY = std::clamp(_camY, 1.5f, 7.5f);
    }
    else
    {
        const float wantX = std::clamp(pos.x + vel.x * 0.35f, 10.0f, 22.0f);
        const float wantY = 4.5f;
        const float lerp = 1.0f - std::exp(-5.0f * dt);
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
        {
            draw::rect(r, 0, 0, 1280, 720, Col{ 24, 20, 18, 165 });
            blit(r, cachedSprite("paper"), 240, 120, 800, 400);
            textCenter(r, 640, 590, "E", YELLOW, 2.4f);
        }
        renderDialogue(r);
        return;
    }
    const float scale = PPM * _zoom;
    auto SX = [&](float wx) { return (wx - _camX) * scale + 640.0f; };
    auto SY = [&](float wy) { return 360.0f - (wy - _camY) * scale; };

    // Cielo semplice e uccellini a V, come nella demo HTML.
    vGradient(r, 0, 0, 1280, 720, SKY, { 255, 224, 178, 255 });
    for (int i = 0; i < 6; i++)
    {
        const float speed = 14.0f + hash01(i * 11) * 14.0f;
        const bool toLeft = i % 3 == 2;
        constexpr float SPAN = 1560.0f;
        float bx = std::fmod(i * 317.0f +
                             (toLeft ? -_time * speed : _time * speed) -
                             _camX * 5.0f, SPAN);
        if (bx < 0.0f)
            bx += SPAN;
        bx -= 140.0f;
        const float by = 64.0f + hash01(i * 17 + 3) * 170.0f +
                         std::sin(_time * 1.4f + i * 2.0f) * 5.0f;
        const float size = 34.0f + hash01(i * 5) * 14.0f;
        const int step = int(_time * 7.0f + i * 1.37f) % 4;
        const int frame = step == 3 ? 1 : step;
        blit(r, cachedSprite("bird_" + std::to_string((i % 2) * 3 + frame)),
             bx, by, size, size, toLeft);
    }

    // Parallasse: montagne lente, colline, casette/recinti e
    // alberi lontani, tutti sprite e senza collisioni.
    for (int i = 0; i < 6; i++)
    {
        float x = std::fmod(i * 340.0f - _camX * 18.0f, 1700.0f);
        if (x < -340) x += 1700;
        bgSprite(r, 0, x - 120, 150, 360, 360);
    }
    for (int i = 0; i < 6; i++)
    {
        float x = std::fmod(i * 340.0f - _camX * 38.0f, 1700.0f);
        if (x < -340) x += 1700;
        bgSprite(r, 1, x - 140, 300, 360, 360);
    }
    for (int i = 0; i < 7; i++)
    {
        float x = std::fmod(i * 270.0f - _camX * 68.0f, 1600.0f);
        if (x < -270) x += 1600;
        bgSprite(r, i % 2 ? 3 : 2, x - 100, 410, 240, 240);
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

    // Tilemap clean dai dati dell'editor. Ordine Z: sfondo,
    // terreno e tetto Collidable, muri/fondazione Scene Object,
    // decorazioni, front. Porta e finestre stanno in front:
    // davanti alla casa completa, ma Coccode le copre
    // passandoci davanti. Sul tetto invece ci sta sopra.
    // Solo le colonne visibili.
    const float ts = TILE * scale;
    const int firstCol = std::max(0, int(std::floor((_camX - 660.0f / scale) / TILE)) - 2);
    const int lastCol = std::min(level_clean::WIDTH - 1,
                                 int(std::ceil((_camX + 660.0f / scale) / TILE)) + 2);
    auto drawLayer = [&](const std::array<int, level_clean::WIDTH * level_clean::HEIGHT>& layer,
                         bool props) {
        for (int row = 0; row < level_clean::HEIGHT; row++)
        {
            for (int col = firstCol; col <= lastCol; col++)
            {
                const int id = layer[row * level_clean::WIDTH + col];
                if (id < 0)
                    continue;
                const float x = SX(col * TILE);
                const float y = SY((level_clean::HEIGHT - row) * TILE);
                if (props)
                    blit(r, cachedSprite("prop_" + std::to_string(id)),
                         x, y, ts * 2.0f, ts * 2.0f);
                else
                    tile(r, id, x, y, ts);
            }
        }
    };
    drawLayer(level_clean::BACKGROUND, true);
    drawLayer(level_clean::TERRAIN, false);
    drawLayer(level_clean::SCENE, false);
    drawLayer(level_clean::DECOR, false);
    drawLayer(level_clean::FRONT, false);
    // Sottosuolo: stessa terra del livello, varianti sempre
    // piu' scure scendendo e qualche fossile ogni tanto.
    {
        const float top = SY(0.0f);
        const float cell = 64.0f * _zoom;
        for (float y = top; y < 720.0f; y += cell)
            for (float x = -cell; x < 1280.0f; x += cell)
            {
                const int col = int((x + _camX * scale) / cell);
                const int row = int((y - top) / cell);
                const int depth = std::min(6, row);
                const int id = (std::abs(col * 17 + row * 29) % 23 == 0)
                    ? 7 : std::min(6, depth + (std::abs(col + row) % 2));
                blit(r, cachedSprite("underground_" + std::to_string(id)),
                     x, y, cell, cell);
            }
    }
    renderPuzzleWorld(r, scale);

    // Cartello spawn, checkpoint e uovo finale.
    blit(r, cachedSprite("prop_8"), SX(2.0f), SY(2.5f), ts, ts);
    blit(r, cachedSprite("prop_8"),
         SX(level_clean::CHECKPOINT_X - 0.25f),
         SY(level_clean::CHECKPOINT_FEET_Y + 0.5f), ts, ts);
    // Bandierina checkpoint sprite: niente barra verde lime;
    // la superficie debug si vede solo col tasto C.
    objectSprite(r, 0, SX(level_clean::CHECKPOINT_X) - 8.0f * _zoom,
                 SY(level_clean::CHECKPOINT_FEET_Y) - 52.0f * _zoom,
                 52.0f * _zoom, 52.0f * _zoom);
    if (!_eggCollected)
        tile(r, 21, SX(level_clean::EGG_X - 0.25f),
             SY(level_clean::EGG_Y + 0.25f), ts);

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
    coccode_actor::drawCoccode(r, px, feetY, SPRITE_H * _zoom, actor);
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
        cross(r, SX(SPAWN_X), SY(SPAWN_FEET_Y), 12.0f, DEBUG_CYAN);
        text(r, SX(SPAWN_X) + 14.0f, SY(SPAWN_FEET_Y) - 8.0f,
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
    {
        roundedRect(r, 440, 92, 400, 46, 12, { 24, 24, 28, 205 });
        textCenter(r, 640, 106, _toast, YELLOW, 2.0f);
    }
    renderDialogue(r);
    if (_chapterEnd)
    {
        draw::rect(r, 0, 0, 1280, 720, Col{ 30, 40, 36, 150 });
        roundedRect(r, 290, 150, 700, 420, 20, Col{ 248, 232, 196, 255 });
        rectOutline(r, 290, 150, 700, 420, DBROWN, 5);
        rectOutline(r, 302, 162, 676, 396, BRASS, 3);
        interiorSprite(r, 14, 596, 190, 88, 88);
        textCenter(r, 640, 316, "UOVO CONSEGNATO", DGREEN, 3.0f);
        textCenter(r, 640, 366, "FINE DEL CAPITOLO 1", PETROL, 2.2f);
        textCenter(r, 640, 410, "PUNTI: " + std::to_string(_punti),
                   DBROWN, 2.2f);
        puzzleButton(r, 390, 470, 240, 64, "MENU", DGREEN,
                     Col{ 255, 240, 205, 255 },
                     inside(_mouseX, _mouseY, 390, 470, 240, 64));
        puzzleButton(r, 660, 470, 240, 64, "LIVELLO 2", GREY,
                     WHITE, inside(_mouseX, _mouseY, 660, 470, 240, 64));
        textCenter(r, 780, 546, "BLOCCATO NELLA DEMO", DBROWN, 1.5f);
    }
    if (_puzzleOpen)
        renderPuzzle(r);
}
