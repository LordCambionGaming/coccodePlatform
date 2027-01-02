#pragma once

#include "Scene.h"

namespace lordcambion { class GameHUDScene; }

// Overlay trasparente: la scena di gioco sottostante continua a ricevere
// input e aggiornamenti. I dati arrivano dal modello condiviso di CoccodeGame.
class lordcambion::GameHUDScene : public Scene
{
public:
    GameHUDScene();
    void render() override;
    static bool isBackpackButton(float x, float y);
};
