#pragma once
#include "Scene.h"
#include "Draw.h"
#include "PauseMenu.h"
#include "LevelData.h"
#include "OutlinedTextStyle.h"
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
        float renderSize = 78, shadowSize = 24, feetOffset = 44, interactionRange = 105, promptOffsetY = -29;
        std::string promptLabel;
        bool walking = false;
    };
    float _px = 0, _py = 0, _playerFeetOffset = 52.0f; // posizione e ingombro dal JSON
    int _dir = 1;
    float _walk = 0;
    bool _moving = false;
    bool _animal = false;    // forma pollo normale (tasto T)
    int _talkNpc = -1;             // NPC con dialogo aperto, -1 nessuno
    std::vector<Npc> _npcs;
    float _time = 0;
#ifdef DEBUG
    bool _collidersVisible = false; // tasto C, solo build Debug
#endif
    // Cane utile: gironzola, abbaia e segue Coccode vero,
    // ignora la forma pollo. Gatto e anatra si muovono piano.
    float _dogX = 0, _dogY = 0, _dogTx = 0, _dogTy = 0;
    int _dogDir = -1;
    bool _dogBarking = false;
    bool _dogWalking = false;
    PauseMenu _pause;
    OutlinedTextStyle _outlinedTextStyle;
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
    float _dogPause = 0.0f;
    float _catX = 0, _catY = 0, _duckX = 0, _duckY = 0;
    int _catDir = 1, _duckDir = -1;
    std::string _dogLine;
    float _dogIntroX = 0, _dogIntroY = 0;
    float _dogRangeX = 0, _dogRangeY = 0, _dogPatrolX = 0, _dogPatrolY = 0;
    float _catCenterX = 0, _catCenterY = 0, _catRangeX = 0, _catRangeY = 0, _catSpeedX = 0, _catSpeedY = 0;
    float _duckCenterX = 0, _duckCenterY = 0, _duckRangeX = 0, _duckRangeY = 0, _duckSpeedX = 0, _duckSpeedY = 0;

public:
    HubScene();
    virtual void update(float dt) override;
    virtual void render() override;
    virtual void event(SDL_Event& evt) override;
};
