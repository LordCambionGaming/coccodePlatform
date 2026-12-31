#pragma once
#include "Scene.h"
#include "Draw.h"
#include "PauseMenu.h"
#include <string>
#include <vector>

namespace lordcambion { class ForestScene; }

// Il bosco: platform a scorrimento continuo, con nemici, spine,
// lanterne di salvataggio e l'enigma delle campane.
// La mappa e' una griglia di caselle: per allungarla basta
// aggiungere pezzi nel costruttore.
class lordcambion::ForestScene : public Scene
{
private:
    static constexpr int T = 40, COLS = 220, ROWS = 18;
    struct Enemy { float x, y, minX, maxX, v; bool alive = true; };
    struct Bell { float x, y; int size; float swing = 0.0f; };

    char _map[ROWS][COLS];  // ' ' vuoto, '#' terreno, '=' tronco, '^' spine
    std::vector<Enemy> _enemies;
    std::vector<Bell> _bells;
    std::vector<float> _lanterns;
    PauseMenu _pause;
    float _x = 120, _y = 560, _vx = 0, _vy = 0;  // _y = piedi
    float _camX = 0, _time = 0, _walk = 0;
    float _spawnX = 120, _spawnY = 560;
    float _hurt = 0, _peck = 0, _toastTime = 0;
    int _dir = 1, _hearts = 3, _bellStep = 0;
    bool _animal = false, _grounded = false, _jumpWasHeld = false;
    bool _gateOpen = false, _finished = false, _leaving = false;
    float _endT = 0.0f;
    std::string _toast;

    bool solid(int c, int r) const;
    bool blocked(float x, float feet, float w, float h) const;
    void toast(const std::string& t) { _toast = t; _toastTime = 3.0f; }
    void damage(bool fell);
    void interact();

public:
    ForestScene();
    virtual void update(float dt) override;
    virtual void render() override;
    virtual void event(SDL_Event& evt) override;
};
