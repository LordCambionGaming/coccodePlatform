#include "HubScene.h"
#include "Controllers/RoleplayController.h"
#include "CoccodeActor.h"
#include "PorcileScene.h"
#include "PlatformLevelScene.h"
#include "CoccodeGame.h"
#include "PauseMenu.h"
#include "LevelData.h"
#include <stdexcept>
#include "SaveGame.h"
#include <SDL_image.h>
#include <map>
#include "Window.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
using namespace lordcambion;
using namespace draw;
namespace
{
    void spr(SDL_Renderer* r, const std::string& id,
             float x, float y, float w, float h, bool flipX = false)
    {
        Sprite* s = coccode_actor::sprite(id);
        if (s) s->render(r, RectF(x, y, w, h),
                         [](const Vec2Df& p) { return p; },
                         Point(1, 1), 0.0f,
                         flipX ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }
    // Scene Object senza hitbox: fieno, nido, lampioni,
    // cartello, fiori, ciuffi e decorazioni piccole.
    // Hitbox diverse: Coccode vero 34x50, pollo piccolo
    // 28x40. I piedi restano il riferimento comune.
    // Varco fra i due pali: lo chiude il cancelletto.
    bool hitsGate(float px, float feetY, bool animal, const LevelObjectData& gate)
    {
        const float halfW = animal ? 14.0f : 17.0f;
        return px + halfW > gate.x && px - halfW < gate.x + gate.width && feetY > gate.y;
    }
    template <typename TObject>
    bool hits(float px, float feetY, bool animal,
              const std::vector<TObject>& objects)
    {
        // Visto dall'alto conta solo l'impronta dei piedi.
        const float halfW = animal ? 14.0f : 17.0f;
        const float height = 14.0f;
        const float left = px - halfW, right = px + halfW;
        const float top = feetY - height, bottom = feetY;
        for (const auto& b : objects)
            if (b.scope == "world" && b.type == "collision-box" &&
                b.condition != "gate_closed" &&
                right > b.x && left < b.x + b.width &&
                bottom > b.y && top < b.y + b.height)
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
HubScene::HubScene() : Scene(RectF(0, 0, 1280, 720), Point(1, 1)),
    _levelData(LevelData::loadById("hub"))
{
    setBlocking(true);
    const auto spawn = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "player_spawn"; });
    if (spawn == _levelData.objects.end())
        throw std::runtime_error("player_spawn mancante nel JSON");
    _px = _levelData.spawnX;
    _playerFeetOffset = spawn->feetOffset;
    _py = _levelData.spawnFeetY - _playerFeetOffset;
    for (const auto& object : _levelData.objects)
    {
        if (object.id == "hub_dog")
        {
            _dogX = object.x; _dogY = object.y; _dogDir = object.direction;
            _dogTx = object.targetX; _dogTy = object.targetY;
            _dogIntroX = object.offsetX; _dogIntroY = object.offsetY;
            _dogRangeX = object.range; _dogRangeY = object.rangeY;
            _dogPatrolX = object.patrolX; _dogPatrolY = object.patrolY;
            _dogPause = object.pauseInitial;
        }
        else if (object.id == "hub_cat")
        {
            _catX = _catCenterX = object.x; _catY = _catCenterY = object.y;
            _catDir = object.direction;
            _catRangeX = object.range; _catRangeY = object.rangeY;
            _catSpeedX = object.speed; _catSpeedY = object.speedY;
        }
        else if (object.id == "hub_duck")
        {
            _duckX = _duckCenterX = object.x; _duckY = _duckCenterY = object.y;
            _duckRangeX = object.range; _duckRangeY = object.rangeY;
            _duckSpeedX = object.speed; _duckSpeedY = object.speedY;
            _duckDir = object.direction;
        }
    }
    for (const auto& object : _levelData.objects)
        if (object.scope == "world" && object.type == "npc")
        {
            Npc npc;
            npc.x = npc.homeX = object.x;
            npc.y = npc.homeY = object.y;
            npc.dir = object.direction;
            npc.sheet = object.asset;
            npc.frameSize = object.frameSize;
            npc.name = object.label;
            npc.lines = { object.dialogueLine1, object.dialogueLine2, object.dialogueLine3 };
            npc.alternateLines = { object.dialogueAltLine1, object.dialogueAltLine2, object.dialogueAltLine3 };
            npc.humanLines = { object.dialogueHumanLine1, object.dialogueHumanLine2 };
            npc.phase = object.phase;
            npc.range = object.range;
            npc.speed = object.speed;
            npc.renderSize = object.height;
            npc.shadowSize = object.shadowSize;
            npc.feetOffset = object.offsetY;
            npc.interactionRange = object.interactionRange;
            npc.promptOffsetY = object.promptOffsetY;
            npc.promptScale = object.scale;
            npc.promptColor = object.color;
            npc.promptLabel = object.promptLabel;
            _npcs.push_back(std::move(npc));
        }
}
void HubScene::update(float dt)
{
    _levelData.updateObjects(dt);
    if (_pause.open) return;
    _time += dt;
    updateGate(dt);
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
        _dogX = _dogIntroX; _dogY = _dogIntroY; _dogDir = -1;
        _dogBarking = _dogWalking = false;
        const auto introCamera = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [](const LevelObjectData& o) { return o.id == "intro_camera"; });
        const float introEndTime = introCamera != _levelData.objects.end()
            ? introCamera->endTime : 17.0f;
        if (_introT > introEndTime)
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
            const auto start = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
                [](const LevelObjectData& o) { return o.id == "delivery_start"; });
            if (start == _levelData.objects.end()) throw std::runtime_error("delivery_start mancante");
            _px = start->x; _py = start->y;
            _talkNpc = -1;
        }
        // Coccode torna da solo al nido fuori dal pollaio.
        const char* targetId = _deliverStep == 1 ? "delivery_waypoint_1" : "delivery_waypoint_2";
        const auto target = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [&](const LevelObjectData& o) { return o.id == targetId; });
        if (target == _levelData.objects.end()) throw std::runtime_error(std::string(targetId) + " mancante");
        const float tx = target->x, ty = target->y;
        const float dx = tx - _px, dy = ty - _py, dl = std::hypot(dx, dy);
        const float step = (target->speed > 0.0f ? target->speed : 90.0f) * dt;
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
    const RoleplayInput controls = RoleplayController::read();
    const float vx = controls.x;
    const float vy = controls.y;
    _moving = controls.moving;
    if (_moving)
    {
        const float len = std::hypot(vx, vy);
        const float nx = _px + vx / len * 190.0f * dt;
        const float ny = _py + vy / len * 190.0f * dt;
        const float feet = _py + _playerFeetOffset;
        const bool shut = _gate < 0.95f;
        const auto gateIt = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [](const LevelObjectData& o) { return o.id == "hub_gate_collision"; });
        if (gateIt == _levelData.objects.end())
            throw std::runtime_error("hub_gate_collision mancante nel JSON");
        if (!hits(nx, feet, _animal, _levelData.objects) &&
            !(shut && hitsGate(nx, feet, _animal, *gateIt))) _px = nx;
        if (!hits(_px, ny + _playerFeetOffset, _animal, _levelData.objects) &&
            !(shut && hitsGate(_px, ny + _playerFeetOffset, _animal, *gateIt))) _py = ny;
        if (vx != 0) _dir = vx > 0 ? 1 : -1;
        _walk += dt * 8.0f;
    }
    const auto bounds = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "hub_bounds"; });
    if (bounds == _levelData.objects.end())
        throw std::runtime_error("hub_bounds mancante nel JSON");
    _px = std::clamp(_px, bounds->x, bounds->x + bounds->width);
    _py = std::clamp(_py, bounds->y, bounds->y + bounds->height);
    // Alla mappa si va scendendo dal varco in basso nella
    // staccionata, senza click o E su un cartello.
    const bool atNight = CoccodeGame::game()->progress.stage >= 2;
    const auto exitGate = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "hub_gate"; });
    if (exitGate == _levelData.objects.end())
        throw std::runtime_error("hub_gate mancante nel JSON");
    const float exitLeft = exitGate->x + exitGate->exitOffsetX;
    const float exitRight = exitLeft + exitGate->exitWidth;
    if (_px > exitLeft && _px < exitRight &&
        (_py > exitGate->exitY || (atNight && vy > 0 && _py > exitGate->exitNightY)))
    {
        // La destinazione della scena e' definita dal catalogo JSON.
        const int stage = CoccodeGame::game()->progress.stage;
        if (stage < 2)
        {
            const std::string exitCondition = "stage-" + std::to_string(stage);
            const auto destination = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
                [&](const LevelObjectData& object) {
                    return object.type == "exit" && object.condition == exitCondition;
                });
            if (destination == _levelData.objects.end())
                throw std::runtime_error("Destinazione scena mancante nel JSON: " + exitCondition);
            if (destination->destinationType == "platform")
                Game::instance()->pushScene(new PlatformLevelScene(stage, destination->destinationId));
            else if (destination->destinationType == "porcile")
                Game::instance()->pushScene(new PorcileScene());
            else
                throw std::runtime_error("Tipo destinazione non supportato: " + destination->destinationType);
        }
        else
        {
            const auto returnPoint = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
                [](const LevelObjectData& o) { return o.id == "night_return"; });
            if (returnPoint != _levelData.objects.end()) _py = returnPoint->y;
            const auto dog = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
                [](const LevelObjectData& o) { return o.id == "hub_dog"; });
            _dogLine = dog != _levelData.objects.end() ? dog->dialogueExitLine : std::string{};
            _talkNpc = 90;
        }
    }
    for (auto& n : _npcs)
    {
        // Avanti e indietro con una pausa agli estremi: cammina solo
        // quando si sposta davvero, altrimenti sta ferma.
        const float oldX = n.x;
        n.x = n.homeX + std::clamp(std::sin(_time * n.speed + n.phase) * 1.8f, -1.0f, 1.0f) * n.range;
        n.walking = std::fabs(n.x - oldX) > 0.01f;
        if (n.walking)
            n.dir = n.x > oldX ? 1 : -1;
    }
    if (progress.stage >= 2) return;
    // Cane: da Coccode vero abbaia e lo segue, fermandosi vicino;
    // da pollo lo ignora e gironzola con delle pause.
    const auto dogObject = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "hub_dog"; });
    const float toPlayer = std::hypot(_px - _dogX, _py + _playerFeetOffset - _dogY);
    const bool wasBarking = _dogBarking;
    _dogBarking = dogObject != _levelData.objects.end() && !_animal &&
        toPlayer < (wasBarking ? dogObject->barkReleaseRange : dogObject->barkRange);
    float tx = _dogTx, ty = _dogTy;
    float speed = dogObject != _levelData.objects.end() ? dogObject->speed : 0.0f;
    if (_dogBarking)
    {
        tx = _px; ty = _py + _playerFeetOffset;
        speed = dogObject != _levelData.objects.end() ? dogObject->speedY : 0.0f;
        // Due soglie diverse: niente tremolio al limite.
        if (toPlayer > dogObject->followStartRange) _dogWalking = true;
        if (toPlayer < dogObject->followStopRange) _dogWalking = false;
        if (!_dogWalking && std::fabs(_px - _dogX) > dogObject->directionDeadzone)
            _dogDir = _px > _dogX ? 1 : -1;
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
        if (dl > (dogObject != _levelData.objects.end() ? dogObject->stopDistance : 8.0f))
        {
            _dogX += dx / dl * speed * dt;
            _dogY += dy / dl * speed * dt;
            if (dogObject != _levelData.objects.end() && std::fabs(dx) > dogObject->directionDeadzone)
                _dogDir = dx > 0 ? 1 : -1;
        }
        else if (!_dogBarking)
        {
            _dogPause = dogObject != _levelData.objects.end() ? dogObject->pauseDuration : 0.0f;
            _dogWalking = false;
            _dogTx = _dogPatrolX + float(int(_time * 37) % int(std::max(1.0f, _dogRangeX)));
            _dogTy = _dogPatrolY + float(int(_time * 53) % int(std::max(1.0f, _dogRangeY)));
        }
    }
    const float oldCatX = _catX, oldDuckX = _duckX;
    _catX = _catCenterX + std::sin(_time * _catSpeedX) * _catRangeX;
    _catY = _catCenterY + std::cos(_time * _catSpeedY) * _catRangeY;
    _duckX = _duckCenterX + std::sin(_time * _duckSpeedX + 2.0f) * _duckRangeX;
    _duckY = _duckCenterY + std::cos(_time * _duckSpeedY) * _duckRangeY;
    if (std::fabs(_catX - oldCatX) > 0.01f) _catDir = _catX > oldCatX ? 1 : -1;
    if (std::fabs(_duckX - oldDuckX) > 0.01f) _duckDir = _duckX > oldDuckX ? 1 : -1;
}
// Di giorno si apre quando Coccode si avvicina; non si richiude
// mai addosso a chi ci sta passando.
void HubScene::updateGate(float dt)
{
    const auto& progress = CoccodeGame::game()->progress;
    const float feet = _py + _playerFeetOffset;
    const auto gateIt = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "hub_gate_collision"; });
    const auto gateObject = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "hub_gate"; });
    if (gateIt == _levelData.objects.end() || gateObject == _levelData.objects.end())
        throw std::runtime_error("Oggetti del cancelletto mancanti nel JSON");
    const bool day = progress.introSeen && progress.stage < 2 && !progress.delivering;
    const bool near = std::fabs(_px - (gateObject->x + gateObject->width / 2)) <
                      gateObject->interactionRange && feet > gateObject->y - gateObject->interactionOffsetY;
    const bool inside = hitsGate(_px, feet, _animal, *gateIt);
    const float target = inside || (day && near) ? 1.0f : 0.0f;
    _gate = std::clamp(_gate + (target > _gate ? gateObject->speed : -gateObject->speed) * dt, 0.0f, 1.0f);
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
        const auto start = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [](const LevelObjectData& o) { return o.id == "cutscene_start"; });
        if (start == _levelData.objects.end()) throw std::runtime_error("cutscene_start mancante");
        _px = start->x; _py = start->y;
        _dogX = _dogIntroX; _dogY = _dogIntroY; _dogDir = -1;
        _dogBarking = _dogWalking = false;
    }
    else if (_cut == 1 && [&] { const auto point = std::find_if(_levelData.objects.begin(), _levelData.objects.end(), [](const LevelObjectData& o) { return o.id == "delivery_waypoint_2"; }); return point != _levelData.objects.end() && walkTo(point->x, point->y, dt); }())
    {
        CoccodeGame::game()->progress.eggs = 1;
        _cut = 2; _dir = -1;
    }
    else if (_cut == 3 && [&] { const auto point = std::find_if(_levelData.objects.begin(), _levelData.objects.end(), [](const LevelObjectData& o) { return o.id == "cutscene_talk"; }); return point != _levelData.objects.end() && walkTo(point->x, point->y, dt); }())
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
        if (!n.alternateLines.empty() && !n.alternateLines.front().empty())
            n.lines = n.alternateLines;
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
        const float feet = _py + _playerFeetOffset;
        int bestNpc = -1;
        float bestDist = 105.0f;
        const bool night = CoccodeGame::game()->progress.stage >= 2;
        if (night) // dormono tutti: resta sveglio solo il cane
        {
            if (std::hypot(_px - _dogX, feet - _dogY) < 120.0f)
            {
                const auto dog = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
                    [](const LevelObjectData& o) { return o.id == "hub_dog"; });
                if (dog != _levelData.objects.end())
                    _dogLine = _animal ? dog->dialogueNightAltLine1 : dog->dialogueNightLine1;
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
        const auto dog = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [](const LevelObjectData& o) { return o.id == "hub_dog"; });
        const auto cat = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [](const LevelObjectData& o) { return o.id == "hub_cat"; });
        const auto duck = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
            [](const LevelObjectData& o) { return o.id == "hub_duck"; });
        const float dogDist = std::hypot(_px - _dogX, feet - _dogY);
        const float catDist = std::hypot(_px - _catX, feet - _catY);
        const float duckDist = std::hypot(_px - _duckX, feet - _duckY);
        if (dog != _levelData.objects.end() && dogDist < std::min(bestDist, dog->interactionRange) &&
            dogDist <= catDist && dogDist <= duckDist)
        {
            _dogLine = _animal ? dog->dialogueAltLine1 : dog->dialogueLine1;
            _talkNpc = 90;
        }
        else if (cat != _levelData.objects.end() && catDist < std::min(bestDist, cat->interactionRange) &&
                 catDist <= duckDist)
        {
            _dogLine = _animal ? cat->dialogueAltLine1 : cat->dialogueLine1;
            _talkNpc = 91;
        }
        else if (duck != _levelData.objects.end() && duckDist < std::min(bestDist, duck->interactionRange))
        {
            _dogLine = _animal ? duck->dialogueAltLine1 : duck->dialogueLine1;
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
    const LevelObjectData* thief = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.id == "hub_thief") { thief = &object; break; }
    if (!thief) return;
    const float t = _introT;
    const float start = thief->phase;
    const float approachEnd = thief->targetY;
    const float stealEnd = thief->interactionRange;
    if (t < start || t > thief->endTime) return;

    float x = thief->x, y = thief->y;
    int frame = 0;
    bool right = false;
    if (t < approachEnd)
    {
        const float duration = std::max(0.001f, approachEnd - start);
        x = thief->targetX - (t - start) / duration * thief->range;
        frame = int(t * thief->frameRate) % 4;
    }
    else if (t < stealEnd)
        frame = 4 + int((t - approachEnd) / 0.3f) % 3;
    else
    {
        x = thief->x + (t - stealEnd) * thief->speed;
        y -= std::fabs(std::sin(t * thief->speedY)) * thief->rangeY;
        frame = 7 + int(t * thief->frameRateAlt) % 4;
        right = true;
    }

    static std::map<std::string, SDL_Texture*> textures;
    auto& sheet = textures[thief->asset];
    if (!sheet)
        sheet = IMG_LoadTexture(r, ("assets/art/" + thief->asset + ".png").c_str());
    if (!sheet) return;
    const int fw = thief->frameSize, fh = thief->frameHeight;
    const SDL_Rect src{ frame * fw, 0, fw, fh };
    const SDL_Rect dst{ int(x - thief->width * 0.5f), int(y - thief->height),
                        int(thief->width), int(thief->height) };
    SDL_RenderCopyEx(r, sheet, &src, &dst, 0.0, nullptr,
                     right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
}

// Cielo notturno fermo sullo schermo: luna dipinta, stelle che
// ogni tanto si accendono, sfumano e ricompaiono altrove.
template <typename TObject>
static void nightSky(SDL_Renderer* r, float time, const std::vector<TObject>& objects)
{
    static std::map<std::string, SDL_Texture*> textures;
    SDL_Texture* sky = nullptr;
    for (const auto& object : objects)
        if (object.scope == "sky" && object.id == "night_sky")
        {
            auto& cached = textures[object.asset];
            if (!cached) cached = IMG_LoadTexture(r, ("assets/art/" + object.asset + ".png").c_str());
            sky = cached;
            break;
        }
    if (sky)
    {
        const auto object = std::find_if(objects.begin(), objects.end(),
            [](const LevelObjectData& o) { return o.id == "night_sky"; });
        if (object != objects.end() && object->width > 0.0f && object->height > 0.0f)
        {
            const SDL_Rect destination{ int(object->x), int(object->y),
                                         int(object->width), int(object->height) };
            SDL_RenderCopy(r, sky, nullptr, &destination);
        }
        else SDL_RenderCopy(r, sky, nullptr, nullptr);
    }
    const LevelObjectData* stars = nullptr;
    for (const auto& object : objects)
        if (object.id == "hub_starfield") { stars = &object; break; }
    if (!stars) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const unsigned long rgb = std::strtoul(
        stars->color.size() && stars->color[0] == '#'
            ? stars->color.c_str() + 1 : stars->color.c_str(), nullptr, 16);
    const Uint8 red = Uint8((rgb >> 16) & 255), green = Uint8((rgb >> 8) & 255),
                 blue = Uint8(rgb & 255);
    for (int i = 0; i < stars->frameCount; i++)
    {
        const float period = stars->speed +
            float(int(i * stars->frameRate) % int(std::max(1.0f, stars->range))) / 10.0f;
        const float t = time / period +
            float(int(i * stars->frameRateAlt) % 100) / 100.0f;
        const int turn = int(t);
        const float phase = (t - turn) / std::max(0.01f, stars->speedY);
        if (phase >= 1.0f) continue;
        const unsigned h = (i * 2654435761u) ^ (turn * 2246822519u);
        const float x = float(h % int(stars->width));
        const float y = float((h >> 11) % int(stars->height));
        if (std::hypot(x - stars->interactionX, y - stars->interactionY) <
            stars->interactionRange) continue;
        const float glow = std::pow(std::sin(phase * 3.14159f), 2.0f);
        SDL_SetRenderDrawColor(r, red, green, blue, Uint8(255 * glow));
        const SDL_FRect dot{ x - stars->shadowSize * 0.5f,
                             y - stars->shadowSize * 0.5f,
                             stars->shadowSize, stars->shadowSize };
        SDL_RenderFillRectF(r, &dot);
        if (i % 5 == 0)
        {
            SDL_SetRenderDrawColor(r, red, green, blue,
                Uint8(stars->opacity * 255.0f * glow));
            SDL_RenderDrawLineF(r, x - stars->thickness, y,
                                x + stars->thickness, y);
            SDL_RenderDrawLineF(r, x, y - stars->thickness,
                                x, y + stars->thickness);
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
    const LevelObjectData* introCamera = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.id == "intro_camera") { introCamera = &object; break; }
    const float cameraDuration = introCamera && introCamera->speed > 0.0f ? introCamera->speed : 4.5f;
    const float cameraTravel = introCamera && introCamera->range > 0.0f ? introCamera->range : 240.0f;
    const float p = std::clamp(_introT / cameraDuration, 0.0f, 1.0f);
    const int down = int(cameraTravel * (1.0f - p * p * (3.0f - 2.0f * p)));
    nightSky(r, _time, _levelData.objects);
    renderWorld(r, down);
    auto colorFromHex = [](const std::string& value) {
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? value.c_str() + 1 : value.c_str(), nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };
    const LevelObjectData* caption = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.scope == "intro_ui" && object.type == "ui-text")
        {
            if (object.id == "intro_caption_final" && _introT > object.phase) caption = &object;
            else if (object.id == "intro_caption_thief" &&
                     _introT > object.phase && _introT < object.endTime) caption = &object;
        }
    if (caption)
    {
        const LevelObjectData* band = nullptr;
        for (const auto& object : _levelData.objects)
            if (object.id == "intro_caption_band") { band = &object; break; }
        if (band)
        {
            Col color = colorFromHex(band->color);
            color.a = Uint8(std::clamp(band->opacity, 0.0f, 1.0f) * 255.0f);
            draw::rect(r, band->x, band->y, band->width, band->height, color);
        }
        textCenter(r, caption->x, caption->y, caption->label,
                   colorFromHex(caption->color), caption->scale);
    }
    for (const auto& object : _levelData.objects)
        if (object.id == "intro_controls" && object.visible)
            text(r, object.x, object.y, object.label, colorFromHex(object.color), object.scale);
    for (const auto& object : _levelData.objects)
        if (object.id == "intro_fade" && _introT > object.phase)
        {
            Col color = colorFromHex(object.color);
            color.a = Uint8(std::clamp((_introT - object.phase) * object.speed, 0.0f, 255.0f));
            draw::rect(r, object.x, object.y, object.width, object.height, color);
        }
    _pause.render(r);
}

// Cielo di giorno: sole dipinto, nuvole che scorrono e uccellini
// a V come nel livello.
template <typename TObject>
static void daySky(SDL_Renderer* r, float time, const std::vector<TObject>& objects)
{
    static std::map<std::string, SDL_Texture*> textures;
    for (const auto& object : objects)
        if (object.scope == "sky" && object.id == "day_sky")
        {
            auto& cached = textures[object.asset];
            if (!cached) cached = IMG_LoadTexture(r, ("assets/art/" + object.asset + ".png").c_str());
            if (cached)
            {
                if (object.width > 0.0f && object.height > 0.0f)
                {
                    const SDL_Rect destination{ int(object.x), int(object.y),
                                                 int(object.width), int(object.height) };
                    SDL_RenderCopy(r, cached, nullptr, &destination);
                }
                else SDL_RenderCopy(r, cached, nullptr, nullptr);
            }
        }
    for (const auto& object : objects)
        if (object.scope == "sky" && object.type == "cloud" && object.visible)
        {
            auto& cached = textures[object.asset];
            if (!cached) cached = IMG_LoadTexture(r, ("assets/art/" + object.asset + ".png").c_str());
            if (!cached) continue;
            const float span = object.range > 0.0f ? object.range : 1600.0f;
            const float x = std::fmod(object.x + time * object.speed, span) + object.offsetX;
            const SDL_Rect dst{ int(x), int(object.y), int(object.width), int(object.height) };
            SDL_RenderCopy(r, cached, nullptr, &dst);
        }
    for (const auto& object : objects)
        if (object.scope == "sky" && object.type == "bird" && object.visible)
        {
            const int index = object.stateIndex;
            const bool toLeft = object.direction < 0;
            const float span = object.range > 0.0f ? object.range : 1560.0f;
            float x = std::fmod(object.x + (toLeft ? -time : time) * object.speed, span);
            if (x < 0.0f) x += span;
            const float y = object.y + std::sin(time * object.speedY + object.phase) * object.rangeY;
            const int frameCount = object.frameCount > 0 ? object.frameCount : 4;
            const int step = int(time * object.frameRate + index * 1.37f) % frameCount;
            Sprite* bird = coccode_actor::sprite(object.asset + "_" +
                std::to_string((index % 2) * 3 + (step == frameCount - 1 ? 1 : step)));
            if (bird)
                bird->render(r, RectF(x + object.offsetX, y, object.width, object.height),
                    [](const Vec2Df& p) { return p; }, Point(1, 1), 0.0f,
                    toLeft ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
        }
}

// Nebbia che scorre piano: la stessa immagine ripetuta senza cuciture.
static void fog(SDL_Renderer* r, float time, const LevelObjectData& layer, int down)
{
    static std::map<std::string, SDL_Texture*> textures;
    auto& mist = textures[layer.asset];
    if (!mist)
    {
        mist = IMG_LoadTexture(r, ("assets/art/" + layer.asset + ".png").c_str());
        if (mist) SDL_SetTextureScaleMode(mist, SDL_ScaleModeLinear);
    }
    if (!mist) return;
    SDL_SetTextureAlphaMod(mist, Uint8(std::clamp(layer.opacity, 0.0f, 1.0f) * 255.0f));
    const float w = layer.width > 0.0f ? layer.width : 1024.0f;
    float x = std::fmod((time + layer.phase) * layer.speed, w);
    if (x > 0) x -= w;
    for (; x < 1280.0f; x += w)
    {
        const SDL_Rect dst{ int(std::floor(x)), int(layer.y + down),
                            int(w), int(layer.height) };
        SDL_RenderCopy(r, mist, nullptr, &dst);
    }
    SDL_SetTextureAlphaMod(mist, 255);
}

template <typename TObject>
static void lowFog(SDL_Renderer* r, float time, int down,
                  const std::vector<TObject>& objects)
{
    const LevelObjectData* gradient = nullptr;
    for (const auto& object : objects)
        if (object.type == "fog-gradient") { gradient = &object; break; }
    if (!gradient) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const float peak = gradient->peakY + down;
    const int step = std::max(1, int(gradient->thickness));
    const unsigned long rgb = std::strtoul(
        gradient->color.size() && gradient->color[0] == '#'
            ? gradient->color.c_str() + 1 : gradient->color.c_str(), nullptr, 16);
    const Uint8 red = Uint8((rgb >> 16) & 255);
    const Uint8 green = Uint8((rgb >> 8) & 255);
    const Uint8 blue = Uint8(rgb & 255);
    for (int y = int(gradient->startY + down); y < int(gradient->endY + down) && y < 720; y += step)
    {
        const float sigma = y < peak ? gradient->sigmaTop : gradient->sigmaBottom;
        const float d = (y - peak) / std::max(1.0f, sigma);
        const float breath = 1.0f + gradient->breath * std::sin(time * gradient->speed);
        const Uint8 alpha = Uint8(std::clamp(gradient->opacity * breath *
            std::exp(-d * d), 0.0f, 1.0f) * 255.0f);
        const SDL_Rect row{ 0, y, 1280, step };
        SDL_SetRenderDrawColor(r, red, green, blue, alpha);
        SDL_RenderFillRect(r, &row);
    }
    for (int y = int(gradient->bankStartY + down); y < 720; y += step)
    {
        const float d = (y - gradient->bankCenterY - down) /
                        std::max(1.0f, gradient->bankSigma);
        const Uint8 alpha = Uint8(std::clamp(gradient->bankOpacity *
            std::exp(-d * d), 0.0f, 1.0f) * 255.0f);
        const SDL_Rect row{ 0, y, 1280, step };
        SDL_SetRenderDrawColor(r, red, green, blue, alpha);
        SDL_RenderFillRect(r, &row);
    }
    for (const auto& layer : objects)
        if (layer.scope == "fog" && layer.type == "fog-layer" && layer.visible)
            fog(r, time, layer, down);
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
        if (!intro) nightSky(r, _time, _levelData.objects);
        SDL_SetRenderTarget(r, layer);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
        SDL_RenderClear(r);
    }
    else
    {
        daySky(r, _time, _levelData.objects);
    }
    static std::map<std::string, SDL_Texture*> fxTextures;
    for (const auto& object : _levelData.objects)
        if (object.scope == "sky_background" && object.type == "parallax-image" && object.visible)
        {
            auto& cached = fxTextures[object.asset];
            if (!cached) cached = IMG_LoadTexture(r, ("assets/fx/" + object.asset + ".png").c_str());
            if (!cached) continue;
            const int copies = std::max(1, object.repeatX);
            for (int i = 0; i < copies; i++)
            {
                const SDL_Rect dst{ int(object.x + i * object.spacing),
                    int(object.y + down * object.parallax),
                    int(object.width), int(object.height) };
                SDL_RenderCopy(r, cached, nullptr, &dst);
            }
        }
    // Da qui in giu' tutto scende con la camera.
    const SDL_Rect ground{ 0, down, 1280, 720 };
    // Nel villaggio normale down e' zero: non impostare una viewport
    // personalizzata, perche' SDL puo' sostituire quella logica centrata
    // e far apparire gli sprite spostati verso sinistra in fullscreen.
    // La viewport serve soltanto durante la discesa della cutscene.
    if (down != 0)
        SDL_RenderSetViewport(r, &ground);
    auto colorFromHex = [](const std::string& value) {
        const unsigned long rgb = std::strtoul(
            value.size() && value[0] == '#' ? value.c_str() + 1 : value.c_str(), nullptr, 16);
        return Col{ Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255),
                    Uint8(rgb & 255), 255 };
    };
    for (const auto& object : _levelData.objects)
        if (object.scope == "world_background" && object.visible)
        {
            if (object.type == "rect")
                draw::rect(r, object.x, object.y, object.width, object.height,
                           colorFromHex(object.color));
            else if (object.type == "art")
                art(r, object.asset, object.x, object.y,
                    std::max(1, int(object.scale)));
        }
    std::vector<const LevelObjectData*> waypoints;
    const LevelObjectData* pathStyle = nullptr;
    for (const auto& object : _levelData.objects)
    {
        if (object.type == "path-point" && object.scope == "world_path")
            waypoints.push_back(&object);
        else if (object.id == "hub_path_style")
            pathStyle = &object;
    }
    std::sort(waypoints.begin(), waypoints.end(),
        [](const LevelObjectData* a, const LevelObjectData* b) {
            return a->stateIndex < b->stateIndex;
        });
    if (pathStyle && waypoints.size() >= 4)
    {
        auto along = [&](int i, float t, bool xAxis) {
            const float p0 = xAxis ? waypoints[i - 1]->x : waypoints[i - 1]->y;
            const float p1 = xAxis ? waypoints[i]->x : waypoints[i]->y;
            const float p2 = xAxis ? waypoints[i + 1]->x : waypoints[i + 1]->y;
            const float p3 = xAxis ? waypoints[i + 2]->x : waypoints[i + 2]->y;
            return 0.5f * (2 * p1 + (p2 - p0) * t +
                (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t +
                (3 * p1 - p0 - 3 * p2 + p3) * t * t * t);
        };
        auto trail = [&](float radius, Col color) {
            for (int i = 1; i < int(waypoints.size()) - 2; i++)
                for (int k = 0; k <= int(pathStyle->spacing); k++)
                {
                    const float t = float(k) / pathStyle->spacing;
                    circle(r, along(i, t, true), along(i, t, false), radius, color);
                }
        };
        trail(pathStyle->width, colorFromHex(pathStyle->color));
        trail(pathStyle->height, colorFromHex(pathStyle->color2));
    }
    for (const auto& stone : _levelData.objects)
        if (stone.scope == "world_path" && stone.type == "rect" && stone.visible)
            draw::rect(r, stone.x, stone.y, stone.width, stone.height,
                       colorFromHex(stone.color));
    // Animali vivi: cane utile, gatto e anatra si muovono.
    const bool dogAsleep = intro || (night && CoccodeGame::game()->progress.stage == 2 && _line < 3);
    // Chi sta piu' in basso sul prato copre chi sta piu' in alto:
    // si disegna tutto in ordine di piedi, cespugli compresi.
    std::vector<std::pair<float, std::function<void()>>> order;
    const bool carrying = CoccodeGame::game()->progress.stage == 2 && _cut < 2;
    const auto& progress = CoccodeGame::game()->progress;
    // Posizione runtime del ladro durante l'intro: viene usata anche
    // dagli oggetti ambientali con behavior "rustle".
    float thiefX = -1000000.0f;
    if (intro)
    {
        for (const auto& thief : _levelData.objects)
        {
            if (thief.id != "hub_thief") continue;
            const float t = _introT;
            if (t >= thief.phase && t <= thief.endTime)
            {
                if (t < thief.targetY)
                {
                    const float duration = std::max(0.001f, thief.targetY - thief.phase);
                    thiefX = thief.targetX - (t - thief.phase) / duration * thief.range;
                }
                else if (t < thief.interactionRange)
                    thiefX = thief.targetX - thief.range;
                else
                    thiefX = thief.x + (t - thief.interactionRange) * thief.speed;
            }
            break;
        }
    }
    for (const auto& object : _levelData.objects)
    {
        if (object.scope != "world" ||
            (object.type != "art" && object.type != "sprite")) continue;
        bool visible = object.visible;
        if (object.condition == "egg_one")
            visible = visible && ((progress.eggs > 0 && !carrying) ||
                (intro && _introT < object.endTime));
        else if (object.condition == "egg_two")
            visible = visible && ((progress.eggs > 1 && !carrying) ||
                (intro && _introT < object.endTime));
        if (!visible) continue;
        float x = object.x;
        if (object.behavior == "rustle")
        {
            const bool crossed = _moving && std::fabs(_px - object.x) < object.interactionRange &&
                _py + _playerFeetOffset > object.y - 36.0f && _py + _playerFeetOffset < object.y + 24.0f;
            if (crossed || std::fabs(thiefX - object.x) < object.range)
                x += coccode_actor::rustle(_time);
        }
        const float base = object.depth > 0.0f ? object.depth : object.y + object.height;
        order.push_back({ base, [&, object, x, base] {
            if (object.type == "art")
                art(r, object.asset, x, object.y, std::max(1, int(object.scale)));
            else
            {
                if (object.shadowSize > 0.0f)
                    shadow(r, x + object.width * 0.5f, base - 3.0f, object.shadowSize);
                spr(r, object.asset, x, object.y, object.width, object.height, object.flipX);
            }
        } });
    }
    const auto actorData = [&](const char* id) -> const LevelObjectData* {
        for (const auto& object : _levelData.objects) if (object.id == id) return &object;
        return nullptr;
    };
    const LevelObjectData* dogData = actorData("hub_dog");
    const LevelObjectData* catData = actorData("hub_cat");
    const LevelObjectData* duckData = actorData("hub_duck");
    if (dogData)
        order.push_back({ _dogY, [&] {
            shadow(r, _dogX, _dogY, dogData->shadowSize);
            if (dogAsleep)
            {
                static SDL_Texture* lying = nullptr;
                if (!lying && !dogData->selectedAsset.empty())
                    lying = IMG_LoadTexture(r, ("assets/art/" + dogData->selectedAsset + ".png").c_str());
                const int frame = std::max(1, dogData->frameSize);
                const int frameCount = std::max(1, dogData->frameCount);
                const float frameRate = dogData->frameRate > 0.0f ? dogData->frameRate : 1.2f;
                const SDL_Rect src{ (int(_time * frameRate) % frameCount) * frame,
                                    0, frame, dogData->frameHeight > 0 ? dogData->frameHeight : frame };
                const int size = int(dogData->height);
                const SDL_Rect dst{ int(_dogX - size * 0.5f),
                                    int(_dogY - dogData->feetOffset), size, size };
                if (lying) SDL_RenderCopyEx(r, lying, &src, &dst, 0.0, nullptr,
                    _dogDir < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
            }
            else
                coccode_actor::drawAnimal(r, dogData->asset + (_dogWalking ? "_walk" : "_idle"),
                    _dogX, _dogY, dogData->height, _dogDir, _time, dogData->opacity);
        } });
    if (!night)
    {
        if (catData)
            order.push_back({ _catY, [&] {
                shadow(r, _catX, _catY, catData->shadowSize);
                coccode_actor::drawAnimal(r, catData->asset + "_walk", _catX, _catY,
                    catData->height, _catDir, _time, catData->opacity);
            } });
        if (duckData)
            order.push_back({ _duckY, [&] {
                shadow(r, _duckX, _duckY, duckData->shadowSize);
                coccode_actor::drawAnimal(r, duckData->asset + "_walk", _duckX, _duckY,
                    duckData->height, _duckDir, _time, duckData->opacity);
            } });
        for (auto& n : _npcs)
            order.push_back({ n.y + n.feetOffset, [&] {
                shadow(r, n.x, n.y + n.feetOffset, n.shadowSize);
                coccode_actor::drawAnimal(r, n.sheet + (n.walking ? "_walk" : "_idle"),
                                          n.x, n.y + n.feetOffset, n.renderSize, n.dir, _time);
            } });
    }
    coccode_actor::State actor;
    actor.time = _time; actor.walk = _walk; actor.dir = _dir;
    actor.run = _moving ? 0.55f : 0.0f; actor.animal = _animal;
    if (CoccodeGame::game()->progress.delivering) actor.time = _time * 0.5f; // passo lento
    if (!intro)
        order.push_back({ _py + _playerFeetOffset, [&] {
            shadow(r, _px, _py + _playerFeetOffset, 24);
            coccode_actor::drawCoccode(r, _px, _py + _playerFeetOffset, coccode_actor::HUB_COCCODE_H, actor,
                                       coccode_actor::HUB_POLLO_H);
        } });
    float thiefX = -999.0f;
    for (const auto& thief : _levelData.objects)
        if (thief.id == "hub_thief")
        {
            if (_introT >= thief.phase && _introT <= thief.endTime)
                thiefX = _introT < thief.targetY
                    ? thief.targetX - (_introT - thief.phase) /
                        std::max(0.001f, thief.targetY - thief.phase) * thief.range
                    : _introT < thief.interactionRange ? thief.x
                    : thief.x + (_introT - thief.interactionRange) * thief.speed;
            break;
        }
    const auto thiefObject = std::find_if(_levelData.objects.begin(), _levelData.objects.end(),
        [](const LevelObjectData& o) { return o.id == "hub_thief"; });
    if (thiefObject != _levelData.objects.end())
        order.push_back({ thiefObject->depth > 0.0f ? thiefObject->depth : thiefObject->y,
                          [&] { renderThief(r); } });
    std::stable_sort(order.begin(), order.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& item : order) item.second();
    if (!night)
        for (const auto& n : _npcs)
            if (std::hypot(_px - n.x, _py - n.y) < n.interactionRange && _talkNpc < 0 &&
                !CoccodeGame::game()->progress.delivering &&
                std::hypot(_px - _dogX, _py + 50 - _dogY) > std::hypot(_px - n.x, _py - n.y))
                textCenter(r, n.x, n.y + n.promptOffsetY, n.promptLabel,
                           colorFromHex(n.promptColor), n.promptScale);
    for (const auto& object : _levelData.objects)
        if (object.scope == "world_front" && object.type == "sprite" && object.visible)
            spr(r, object.asset, object.x, object.y, object.width, object.height, object.flipX);
    const LevelObjectData* gateObject = nullptr;
    for (const auto& object : _levelData.objects)
        if (object.id == "hub_gate") { gateObject = &object; break; }
    static SDL_Texture* gate = nullptr;
    if (!gate && gateObject && !gateObject->asset.empty())
        gate = IMG_LoadTexture(r, ("assets/art/" + gateObject->asset + ".png").c_str());
    if (gateObject && gate)
    {
        if (gateObject->frameSize <= 0 || gateObject->frameHeight <= 0 ||
            gateObject->frameCount <= 0 || gateObject->width <= 0 || gateObject->height <= 0)
            throw std::runtime_error("Configurazione animazione hub_gate non valida nel JSON");
        const SDL_Rect leaf{ int(_gate * (gateObject->frameCount - 1) + 0.5f) *
                             gateObject->frameSize, 0,
                             gateObject->frameSize, gateObject->frameHeight };
        const SDL_Rect spot{ int(gateObject->x), int(gateObject->y),
                             int(gateObject->width), int(gateObject->height) };
        SDL_RenderCopy(r, gate, &leaf, &spot);
    }
    if (_dogBarking && dogData && !dogData->label.empty())
        textCenter(r, _dogX, _dogY + dogData->promptOffsetY,
                   dogData->label, colorFromHex(dogData->color), dogData->scale);
    if (night)
    {
        SDL_SetRenderTarget(r, nullptr);
        const SDL_Rect where{ 0, down, 1280, 720 };
        SDL_RenderCopy(r, layer, nullptr, nullptr);
        lowFog(r, _time, down, _levelData.objects);
        // Le scritte sopra il mondo scendono insieme a lui soltanto
        // durante la cutscene; a down == 0 si conserva la viewport SDL.
        if (down != 0)
            SDL_RenderSetViewport(r, &where);
        for (const auto& effect : _levelData.objects)
            if (effect.scope == "world_fx" && effect.type == "effect" &&
                effect.behavior == "snore" && effect.visible)
            {
                if (effect.parent.empty())
                    snore(r, effect.x, effect.y, _time);
                else if (effect.parent == "hub_dog" && dogAsleep)
                    snore(r, _dogX + effect.offsetX, _dogY + effect.offsetY, _time + effect.phase);
            }
    }
    // Ripristina la viewport logica centrata (1280x720), non quella
    // fisica dell'intera finestra. SDL_RenderSetViewport(nullptr) qui
    // annullava il viewport calcolato da SDL_RenderSetLogicalSize e
    // spostava HUD e dialoghi verso il bordo sinistro in fullscreen.
    SDL_RenderSetLogicalSize(r, 1280, 720);
    SDL_RenderSetIntegerScale(r, SDL_FALSE);
    if (_collidersVisible)
    {
        for (const auto& b : _levelData.objects)
            if (b.scope == "world" && b.type == "collision-box")
            {
                rectOutline(r, b.x, b.y, b.width, b.height,
                            Col{ 255, 235, 0, 255 }, 6);
                rectOutline(r, b.x + 8, b.y + 8, b.width - 16, b.height - 16,
                            Col{ 255, 235, 0, 255 }, 2);
            }
        // Hitbox vera di Coccode, attorno al corpo visibile.
        const float hw = _animal ? 14.0f : 17.0f;
        const float hh = 14.0f;
        rectOutline(r, _px - hw, _py + _playerFeetOffset - hh, hw * 2, hh,
                    Col{ 0, 220, 255, 255 }, 5);
    }
    if (intro) return;
    auto findUI = [&](const char* id) -> const LevelObjectData* {
        for (const auto& object : _levelData.objects)
            if (object.id == id) return &object;
        return nullptr;
    };
    auto drawPanel = [&](const char* id) {
        const LevelObjectData* object = findUI(id);
        if (!object || !object->visible) return;
        roundedRect(r, object->x, object->y, object->width, object->height,
                    object->range, colorFromHex(object->color));
        if (object->thickness > 0.0f)
            rectOutline(r, object->x, object->y, object->width, object->height,
                        colorFromHex(object->color2), object->thickness);
    };
    auto drawText = [&](const char* id, const std::string& value) {
        const LevelObjectData* object = findUI(id);
        if (!object || !object->visible) return;
        const Col color = colorFromHex(object->color);
        if (object->behavior == "center")
            textCenter(r, object->x, object->y, value, color, object->scale);
        else
            text(r, object->x, object->y, value, color, object->scale);
    };

    const LevelObjectData* eggIcon = findUI("hub_egg_icon");
    if (eggIcon)
        spr(r, eggIcon->asset, eggIcon->x, eggIcon->y,
            eggIcon->width, eggIcon->height, eggIcon->flipX);
    const LevelObjectData* eggCount = findUI("hub_egg_count");
    if (eggCount)
        drawText("hub_egg_count", "x " + std::to_string(CoccodeGame::game()->progress.eggs));

    if (CoccodeGame::game()->progress.stage == 2 && (_cut == 2 || _cut == 4))
    {
        drawPanel("hub_cutscene_panel");
        for (const auto& object : _levelData.objects)
            if (object.scope == "hub_cutscene" && object.type == "dialogue" &&
                object.stateIndex == _cut && object.direction == _line)
            {
                drawText("hub_cutscene_name", object.dialogueTitle);
                drawText("hub_cutscene_line", object.dialogueLine1);
                break;
            }
        const LevelObjectData* advance = findUI("hub_cutscene_continue");
        if (advance) drawText("hub_cutscene_continue", advance->label);
    }
    if (_talkNpc >= 0)
    {
        drawPanel("hub_talk_panel");
        if (_talkNpc >= 90)
        {
            const char* actorId = _talkNpc == 90 ? "hub_dog" : (_talkNpc == 91 ? "hub_cat" : "hub_duck");
            const LevelObjectData* actor = findUI(actorId);
            drawText("hub_talk_name", actor ? actor->dialogueTitle : std::string{});
            drawText("hub_talk_line", _dogLine);
        }
        else
        {
            const auto& npc = _npcs[_talkNpc];
            drawText("hub_talk_name", npc.name);
            const auto& lines = _animal ? npc.lines : npc.humanLines;
            const LevelObjectData* textLayout = findUI("hub_talk_line");
            float y = textLayout ? textLayout->y : 576.0f;
            const float spacing = textLayout && textLayout->spacing > 0.0f ? textLayout->spacing : 30.0f;
            for (const auto& lineText : lines)
                if (!lineText.empty())
                {
                    if (textLayout) text(r, textLayout->x, y, lineText,
                        colorFromHex(textLayout->color), textLayout->scale);
                    y += spacing;
                }
        }
        const LevelObjectData* close = findUI("hub_talk_close");
        if (close) drawText("hub_talk_close", close->label);
    }
    const LevelObjectData* heldEgg = findUI("hub_held_egg");
    if (heldEgg && (CoccodeGame::game()->progress.delivering || (!intro && carrying)))
        spr(r, heldEgg->asset, _px + heldEgg->offsetX, _py + heldEgg->offsetY,
            heldEgg->width, heldEgg->height, heldEgg->flipX);
    if (_doneT > 0.0f)
    {
        drawPanel("hub_done_panel");
        const LevelObjectData* doneText = findUI("hub_done_text");
        if (doneText) drawText("hub_done_text", doneText->label);
    }

}
