#include "NotebookScene.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "SaveGame.h"
#include "Window.h"

using namespace lordcambion;

NotebookScene::NotebookScene()
    : Scene(RectF(0, 0, 1280, 720), Point(1, 1)),
      _controller(CoccodeGame::game()->progress.notebook),
      _renderer(Game::instance()->window()->renderer())
{
    setBlocking(true);
    SDL_StartTextInput();
}

NotebookScene::~NotebookScene()
{
    _controller.prepareToClose();
    save();
    SDL_StopTextInput();
}

void NotebookScene::save()
{
    if (!_controller.dirty()) return;
    if (save_game::writeNotebook(CoccodeGame::game()->progress))
        _controller.saved();
    else
        _controller.saveFailed();
}

void NotebookScene::update(float dt)
{
    _time += dt;
    _controller.update(dt);
    _renderer.update(_controller, dt);
    // Salvataggio automatico: dopo una pausa o al cambio pagina.
    if (_controller.dirty() && !_controller.mouseDown() &&
        (_controller.pageTurned() || _controller.idleTime() > 1.5f))
        save();
}

void NotebookScene::render()
{
    _renderer.render(_controller, _time);
    if (_controller.onCover())
    {
        // Posa idle statica di Coccode: il personaggio resta sulla copertina,
        // ma non avanza alcuna animazione.
        coccode_actor::drawSprite(Game::instance()->window()->renderer(),
                                  "coccode_cover", 666.0f, 466.0f,
                                  144.0f, 1, _time);
    }
}

void NotebookScene::event(SDL_Event& evt)
{
    if (_closing) return;
    _controller.handle(evt);
    if (_controller.closeRequested())
    {
        _closing = true;
        _controller.prepareToClose();
        save();
        Game::instance()->popSceneLater();
    }
}
