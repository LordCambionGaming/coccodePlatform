#pragma once
#include "Scene.h"
#include "Draw.h"
#include "PauseMenu.h"
#include "LevelData.h"
#include <string>
#include <vector>

namespace lordcambion { class HubScene; }

// Hub RPG: il pollaio-villaggio visto dall'alto.
// Coccode cammina in 4 direzioni, parla con le galline (indizi per i
// catene logiche dei livelli) e dal cancello a destra va alla mappa mondo.
class lordcambion::HubScene : public Scene
{
private:
    struct Npc {
        float x = 0, y = 0;
        int dir = 1;
        std::string sheet, name;
        int frameSize = 0;
        std::vector<std::string> lines, alternateLines, humanLines;
        float homeX = 0, homeY = 0, phase = 0, range = 34, speed = 0.45f;
        float renderSize = 78, shadowSize = 24, feetOffset = 44, interactionRange = 105, promptOffsetY = -34, promptScale = 3;
        std::string promptColor;
        bool walking = false;
    };
    float _px = 300, _py = 460;    // posizione Coccode (pixel logici)
    int _dir = 1;
    float _walk = 0;
    bool _moving = false;
    bool _animal = false;    // forma pollo normale (tasto T)
    int _talkNpc = -1;             // NPC con dialogo aperto, -1 nessuno
    std::vector<Npc> _npcs;
    float _time = 0;
    bool _collidersVisible = false; // tasto C, come nel livello
    // Cane utile: gironzola, abbaia e segue Coccode vero,
    // ignora la forma pollo. Gatto e anatra si muovono piano.
    float _dogX = 1060, _dogY = 560, _dogTx = 980, _dogTy = 540;
    int _dogDir = -1;
    bool _dogBarking = false;
    bool _dogWalking = false;
    PauseMenu _pause;
    LevelData _levelData;
    int _deliverStep = 0;          // 0 libero, 1-2 cammina al nido
    float _doneT = 0.0f;
    int _cut = 0;                  // passo della cutscene serale
    int _line = 0;                 // battuta mostrata
    float _introT = 0.0f;
    float _gate = 0.0f;            // cancelletto: 0 chiuso, 1 aperto
    int _savedKey = -1;            // ultimo stato scritto su disco
    void renderWorld(SDL_Renderer* r, int down = 0);
    void renderThief(SDL_Renderer* r);
    void updateCutscene(float dt);
    void advanceCutscene();
    bool walkTo(float x, float y, float dt);
    void hintForest();
    void updateGate(float dt);
    float _dogPause = 1.0f;
    float _catX = 430, _catY = 580, _duckX = 660, _duckY = 430;
    int _catDir = 1, _duckDir = -1;
    std::string _dogLine;
    float _dogIntroX = 600.0f, _dogIntroY = 480.0f;
    float _dogRangeX = 240.0f, _dogRangeY = 110.0f;
    float _catCenterX = 430.0f, _catCenterY = 580.0f, _catRangeX = 55.0f, _catRangeY = 12.0f, _catSpeedX = 0.35f, _catSpeedY = 0.28f;
    float _duckCenterX = 660.0f, _duckCenterY = 430.0f, _duckRangeX = 45.0f, _duckRangeY = 18.0f, _duckSpeedX = 0.5f, _duckSpeedY = 0.4f;

public:
    HubScene();
    virtual void update(float dt) override;
    virtual void render() override;
    virtual void event(SDL_Event& evt) override;
};
