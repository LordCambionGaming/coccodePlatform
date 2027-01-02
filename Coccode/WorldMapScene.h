#pragma once
#include "Scene.h"

namespace lordcambion { class WorldMapScene; }

// Mappa mondo stile Super Mario: nodi-livello collegati da un sentiero.
// Frecce/A-D per scegliere, Invio o click per entrare, Esc torna all'hub.
class lordcambion::WorldMapScene : public Scene
{
private:
    int _sel = 0;
    float _time = 0;
    float _enterAnim = 0;    // 0..1 transizione di entrata (easing UI)

public:
    WorldMapScene();
    virtual void update(float dt) override;
    virtual void render() override;
    virtual void event(SDL_Event& evt) override;
};
