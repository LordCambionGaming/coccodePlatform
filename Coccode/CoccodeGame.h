#pragma once
#include "Game.h"
#include "Inventory.h"
#include "Notebook/Notebook.h"
#include <array>
#include <string>
#include <vector>

namespace lordcambion { class CoccodeGame; class Scene; }

struct GameHUDData
{
    int eggs = 0;
    int feathers = 0;
    bool showFeathers = false;
    std::string objective;
    std::array<bool, 4> matchesFound{};
    bool showMatchProgress = false;
    bool visible = true;
};

// Un livello sulla mappa mondo. Per ora i livelli sono generati da
// PlatformLevelScene con parametri diversi; in seguito diventeranno dati.
struct LevelDef
{
    std::string name;
    std::string world;
    std::string chain; // catena logica del livello: trova -> abbina -> usa
    float length;      // lunghezza livello in metri Box2D
};

// Stato di avanzamento condiviso tra hub, mappa e livelli.
// TODO: salvataggio su file (JSON) quando la struttura si stabilizza.
struct Progress
{
    int unlocked = 1;              // quanti livelli sono sbloccati
    int eggs = 0;                  // uova d'oro recuperate
    bool completed[16] = {};
    int stage = 0;                 // 0 villaggio, 1 bosco, 2 cutscene, 3 oltre
    bool introSeen = false;        // intro gia' vista
    bool delivering = false;       // uovo da portare al nido nell'hub
    notebook::Notebook notebook;   // taccuino del giocatore (tutti i livelli)
};

// Gioco Coccode: hub RPG (pollaio) -> mappa mondo -> livelli platform.
// Usa lo scene stack di lordcambioncore: ogni schermata e' una Scene,
// i minigiochi si aprono sopra il livello e lo bloccano (blocking).
class lordcambion::CoccodeGame : public Game
{
public:
    CoccodeGame();
    virtual void init() override;
    // Apre lo zaino sopra il livello (tasto I o pulsante dell'HUD).
    virtual void dispatchEvent(SDL_Event& evt) override;

    Progress progress;
    GameHUDData hud;
    Inventory backpack; // oggetti che restano con Coccode in ogni livello
    int sfxVolume = 70; // solo effetti, nessuna musica
    bool muted = false;
    std::vector<LevelDef> levels;

    void pushGameplayScene(Scene* scene);
    void popGameplaySceneLater(int additionalScenes = 0);

    static CoccodeGame* game() { return static_cast<CoccodeGame*>(Game::instance()); }
};
