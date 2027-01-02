#pragma once
#include "Scene.h"
#include "Notebook/NotebookAssets.h"
#include <string>

namespace lordcambion { class InventoryScene; }

// Zaino: mostra gli oggetti di CoccodeGame::backpack sopra il gioco.
class lordcambion::InventoryScene : public Scene
{
public:
    static constexpr const char* NOTEBOOK_ITEM = "taccuino";

    InventoryScene();
    void render() override;
    void event(SDL_Event& evt) override;

private:
    void use(const std::string& item);
    void close();

    notebook::Assets _notebookAssets;
    int _selected = 0;
    float _mouseX = 0, _mouseY = 0;
    bool _closing = false;
};
