#pragma once
#include "Scene.h"
#include "Draw.h"
#include "PauseMenu.h"
#include "PigPuzzle.h"
#include "PuzzleUI.h"
#include "LevelData.h"
#include "OutlinedTextStyle.h"
#include "Controllers/PlatformController.h"
#include "Physics/PlatformPhysics.h"
#include <string>
#include <vector>

namespace lordcambion { class PorcileScene; }

// Livello 2, il porcile di Sora Setola: esplorazione a
// piattaforme, indizi da collegare ed enigma "Dividi il porcile".
class lordcambion::PorcileScene : public Scene
{
private:
    PauseMenu _pause;
    PuzzleUI _puzzleUI;
    OutlinedTextStyle _outlinedTextStyle;
    LevelData _levelData;
    PlatformPhysics _physics{};
    float _x = 90, _y = 560, _vx = 0, _vy = 0, _camX = 0, _coyote = 0;
    float _time = 0, _walk = 0, _msgTime = 0, _endT = 0;
    int _dir = 1;
    bool _animal = false, _grounded = true, _jumpWas = false, _gliding = false, _leaving = false, _solved = false;
    bool _puzzleOpen = false, _hammer = false;
#ifdef DEBUG
    bool _collidersVisible = false;
#endif
    bool _clue[5] = {}, _feather[3] = {};
    int _hints = 0, _first = -1, _count = 0;
    int _notebookTab = 0; // 0: appunti raccolti, 1: suggerimenti acquistati
    pig_puzzle::Fence _fences[3];
    std::string _msg, _name, _line1, _line2;   // dialogo aperto se _name non vuoto

    void buildPhysics();
    void createPlayerBody(float feetX, float feetY, PlatformPhysics::Vec2 velocity);
    void transformPlayer();
    float groundY(float x) const;
    float resolveGroundPenetration(float previousX, float previousFeetY,
                                   float previousVelocityY);
    float penOriginX() const;
    float penOriginY() const;
    float penWidth() const;
    float penHeight() const;
    int nearest() const;
    void step(float dt, const PlatformInput& input);
    void examine(int spot);
    void say(const std::string& name, const std::string& a, const std::string& b);
    void message(const std::string& t) { _msg = t; _msgTime = 3.5f; }
    void puzzleClick(float mx, float my);
    void renderWorld(SDL_Renderer* r);
    void renderPuzzle(SDL_Renderer* r);

public:
    PorcileScene();
    ~PorcileScene() override;
    void update(float dt) override;
    void render() override;
    void event(SDL_Event& evt) override;
};
