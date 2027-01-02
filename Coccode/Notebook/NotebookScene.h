#pragma once
#include "NotebookController.h"
#include "NotebookRenderer.h"
#include "Scene.h"

namespace lordcambion { class NotebookScene; }

// Schermata del taccuino sopra il gioco: e' bloccante, quindi le scene
// sotto restano ferme e intatte. Coordina input, disegno e salvataggio.
class lordcambion::NotebookScene : public Scene
{
public:
    NotebookScene();
    ~NotebookScene() override; // salva anche se si chiude la finestra
    void update(float dt) override;
    void render() override;
    void event(SDL_Event& evt) override;

private:
    void save();

    notebook::Controller _controller;
    notebook::Renderer _renderer;
    float _time = 0;
    bool _closing = false;
};
