#pragma once
#include "Scene.h"
namespace lordcambion { class MenuScene; }
class lordcambion::MenuScene : public Scene
{
private:
    int _page = 0; // 0 menu, 1 opzioni, 2 crediti
    bool _confirmReset = false;
    float _time = 0;
    float _mx = 0, _my = 0;
public:
    MenuScene();
    void update(float dt) override;
    void render() override;
    void event(SDL_Event& evt) override;
};
