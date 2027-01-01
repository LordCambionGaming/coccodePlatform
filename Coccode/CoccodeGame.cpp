#include "CoccodeGame.h"
#include "GameHUDScene.h"
#include "Scene.h"
#include "MenuScene.h"
#include "HubScene.h"
#include <cstdlib>
#include "SaveGame.h"
#include "Window.h"

using namespace lordcambion;

// Finestra 1280x720: il Game calcola la larghezza come
// aspectRatio * windowSize.x, quindi passiamo 1280 con aspect 1.
CoccodeGame::CoccodeGame()
    : Game("Coccode - Uova Rubate", { 1280, 720 }, 1.0f, Game::Rendering::SDL)
{
    // Mondo 1: il pollaio. Demo = hub + questi livelli.
    // Mondo 2: orto e serra. Il resto dei mondi e' nel design doc.
    levels = {
        { "Il recinto",      "Pollaio", "ENIGMA 001 - LA SERRATURA DEL MULINO", 46.0f },
        { "Tetti di paglia","Pollaio", "ENIGMA 002 - DA SCRIVERE", 52.0f },
        { "Tracce nella notte","Pollaio", "ENIGMA 003 - DA SCRIVERE", 52.0f },
        { "Tra le zucche",  "Orto",    "ENIGMA 004 - DA SCRIVERE", 56.0f },
        { "La serra",       "Orto",    "ENIGMA 005 - DA SCRIVERE", 56.0f },
        { "Acqua e semi",   "Orto",    "ENIGMA 006 - DA SCRIVERE", 60.0f },
    };
}

void CoccodeGame::pushGameplayScene(Scene* scene)
{
    if (!scene) return;
    pushScene(scene);
    pushScene(new GameHUDScene());
}

void CoccodeGame::popGameplaySceneLater(int additionalScenes)
{
    popSceneLater();
    popSceneLater();
    for (int i = 0; i < additionalScenes; ++i)
        popSceneLater();
}

void CoccodeGame::init()
{
    // Risoluzione logica fissa: il disegno e' sempre in coordinate 1280x720,
    // SDL scala alla finestra. Il mouse va convertito con
    // SDL_RenderWindowToLogical (vedi le scene con minigiochi).
    window()->applyLogicalSize();
    save_game::load(progress);
    pushScene(new MenuScene());
#ifdef DEBUG
    // Prova: COCCODE_CUTSCENE=1 parte dal ritorno serale.
    if (std::getenv("COCCODE_CUTSCENE"))
    {
        progress.stage = 2;
        progress.completed[0] = true;
        progress.eggs = 1;
        progress.introSeen = true;
        pushGameplayScene(new HubScene());
    }
#endif
}
