#pragma once
#include "Scene.h"
#include "Draw.h"
#include "PauseMenu.h"
#include "MatchPuzzle.h"
#include "LevelData.h"
#include <box2d/box2d.h>
#include <string>
#include <vector>

namespace lordcambion { class PlatformLevelScene; }

// Livello clean temporaneo: colline oblique consecutive, casa,
// ponte e uovo finale. I dati arrivano dal JSON dell'editor web
// tramite LevelCleanData.h. Debug collisioni resta disponibile.
class lordcambion::PlatformLevelScene : public Scene
{
private:
    // Come nel gioco di lordcambion ci sono due tipi di oggetti:
    // Collidable, con corpo Box2D che blocca Coccode, e Scene
    // Object, solo disegnato nella scena senza collisioni.
    enum class ObjectKind { Collidable, SceneObject };

    // Collidable vero Box2D: terreno, piattaforme, pendenze,
    // tetto della casa, ponte e cancello enigma. Per le
    // pendenze la superficie
    // camminabile va da (minX, surfaceLeftY) a
    // (maxX, surfaceRightY).
    struct Solid
    {
        std::vector<b2Vec2> vertices;
        float minX = 0.0f, maxX = 0.0f;
        float minY = 0.0f, maxY = 0.0f;
        float surfaceLeftY = 0.0f, surfaceRightY = 0.0f;
        int collision = 1;
        ObjectKind kind = ObjectKind::Collidable;
        std::string label;
        b2BodyId body{};
    };

    // Scene Object: muri e fondazione casa, alberi,
    // decorazioni, cartelli. Nessun corpo Box2D, debug C non
    // li disegna come collider. Il tetto non sta qui: e'
    // Collidable e Coccode ci cammina sopra.
    struct SceneObject
    {
        ObjectKind kind = ObjectKind::SceneObject;
        std::string label;
    };

    int _levelIndex;
    LevelData _levelData;
    b2WorldId _world{};
    b2BodyId _player{};
    std::vector<Solid> _solids;            // solo Collidable
    std::vector<SceneObject> _sceneObjects;

    float _camX = 10.0f, _camY = 4.5f;
    float _zoom = 1.6f;
    float _walk = 0.0f;
    int _dir = 1;
    bool _grounded = false;
    bool _wasGrounded = false;
    bool _wasAirborne = false;
    float _coyote = 0.0f;
    float _squash = 0.0f;
    float _runBlend = 0.0f;
    float _airBlend = 0.0f;
    float _glideBlend = 0.0f;
    bool _gliding = false;
    bool _animal = false;
    float _penetration = 0.0f;  // massima correzione in questo frame
    float _prevVelY = 0.0f;
    float _time = 0.0f;
    float _accum = 0.0f;
    float _lastDt = 0.0f;
    float _fps = 0.0f;
    float _moveInput = 0.0f;
    bool _jumpHeld = false;
    bool _jumpPressed = false;
    bool _jumpWasHeld = false;
    int _wallDir = 0;
    std::string _toast;
    float _toastTime = 0.0f;
    draw::Particles _particles;
    bool _checkpointActive = false;
    bool _eggCollected = false;
    bool _hasKey = false;
    bool _gateUnlocked = false;
    PauseMenu _pause;
    bool _returning = false;   // ritorno automatico con l'uovo
    bool _leaving = false;

    // Un solo grande enigma del livello: "I fiammiferi del
    // mulino", ragionamento matematico. Nel livello si
    // esplorano hotspot, dialoghi e piume indizio.
    match_puzzle::Puzzle _puzzle;
    bool _puzzleOpen = false;
    bool _matchFound[4] = {};
    float _gateOpenT = 0.0f;   // 0 chiuso, 1 aperto del tutto
    float _mouseX = 0.0f, _mouseY = 0.0f;
    int _dragMatch = -1;       // fiammifero preso: trascinato o a click
    float _dragOffX = 0.0f, _dragOffY = 0.0f;
    float _mouseDownX = 0.0f, _mouseDownY = 0.0f;
    bool _dragMoved = false;
    std::string _puzzleMsg;
    float _puzzleMsgTime = 0.0f;
    // Fiammiferi liberi: centro, angolo, lunghezza per ognuno.
    int _freePhase = -1;
    bool _foundHouseNote = false;
    bool _paperOpen = false; // primo piano foglio ispezionato
    bool _foundTracks = false;

    // Struttura del livello: scena da esplorare con
    // hotspot e dialoghi, piume indizio nascoste, obiettivo e
    // inventario sempre visibili, un solo grande enigma con
    // numero, punti, suggerimenti a piume e Rispondi.
    int _piume = 0;
    bool _piumaFound[3] = { false, false, false };
    bool _examined[7] = { false, false, false, false, false, false, false };
    bool _dialogueOpen = false;
    std::string _dialogueName;
    std::string _dialogueLine1;
    std::string _dialogueLine2;
    int _punti = 60;
    int _wrongAttempts = 0;
    int _moves = 0;
    int _hintLevel[3] = { 0, 0, 0 };
    int _puzzleResult = 0;       // 1 corretto, -1 non e' cosi'
    float _puzzleResultTime = 0.0f;
    float _transitionT = 0.0f;   // chiusura narrativa capitolo
    float _respawnX = 1.25f;
    float _respawnFeetY = 2.0f;

    // Interno casa: scena semplice sopra il livello. Fuori il
    // corpo Box2D resta fermo davanti alla porta, cosi' uscendo
    // Coccode torna esattamente dov'era.
    bool _insideHouse = false;
    float _houseX = 360.0f;       // pixel logici, centro Coccode
    float _houseFeetY = 590.0f;   // pavimento interno
    float _houseVy = 0.0f;
    bool _houseGrounded = true;
    float _outsideX = 0.0f;
    float _outsideFeetY = 0.0f;
    float _outsideVelX = 0.0f;
    float _outsideVelY = 0.0f;

    // Debug ripristinato ma spento in gioco: C collider,
    // G griglia, F1 pannello. Fuori debug niente barre lime.
    bool _collidersVisible = false;  // tasto C
    bool _gridVisible = false;       // tasto G
    bool _cameraManual = false;      // tasto M, frecce + rotella
    bool _debugPanel = false;        // tasto F1

    void buildLevel();
    void addSolid(const Solid& solid);
    float surfaceYAt(const Solid& solid, float x) const;
    void createPlayerBody(float feetX, float feetY, b2Vec2 velocity);
    bool tryTransform();
    void refreshGroundState(b2Vec2 pos, b2Vec2 vel);
    float resolveGroundPenetration(float previousX, float previousFeetY,
                                   float previousVelY);
    void respawn(const char* why);
    bool nearPuzzleStation() const;
    bool nearHouseDoor() const;
    void enterHouse();
    void exitHouse();
    void updateHouse(float dt);
    void renderHouseInterior(SDL_Renderer* r);
    void openPuzzle();
    void closePuzzle();
    void puzzleMouseDown(float mx, float my, int clicks = 1);
    void puzzleMouseUp(float mx, float my);
    int cluesFound() const;
    void checkPuzzleAdvance();
    void answerPuzzle();
    const LevelObjectData* findObject(const std::string& id) const;
    const LevelObjectData* hotspotAt(int index) const;
    float houseObjectX(const std::string& id, float fallback) const;
    float houseObjectY(const std::string& id, float fallback) const;
    int nearestHotspot() const;
    void examineHotspot(int index);
    void openDialogue(const std::string& name, const std::string& line1,
                      const std::string& line2);
    void renderDialogue(SDL_Renderer* r);
    void renderPuzzle(SDL_Renderer* r);
    float groundY(float x) const;
    void renderGround(SDL_Renderer* r, float scale);
    void renderPuzzleWorld(SDL_Renderer* r, float scale);
    void toast(const std::string& msg) { _toast = msg; _toastTime = 2.5f; }

public:
    explicit PlatformLevelScene(int levelIndex);
    ~PlatformLevelScene() override;
    void update(float dt) override;
    void render() override;
    void event(SDL_Event& evt) override;
};
