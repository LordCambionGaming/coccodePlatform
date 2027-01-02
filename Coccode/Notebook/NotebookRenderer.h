#pragma once
#include "NotebookAssets.h"
#include "NotebookController.h"
#include <SDL.h>

// Disegno del quaderno: copertina, carta, appunti e strumenti.
// Possiede le texture, che vivono quanto la schermata del taccuino.
namespace notebook
{
    class Renderer
    {
    public:
        explicit Renderer(SDL_Renderer* r) : _assets(r) {}

        void update(const Controller& state, float dt);
        void render(const Controller& state, float time) const;
        const Assets& assets() const { return _assets; }

    private:
        void cover(float scale, float time) const;
        void paper(const Controller& state) const;
        void content(const Controller& state, float time) const;
        void toolbar(const Controller& state) const;
        void pointer(const Controller& state) const;
        void wideButton(const SDL_FRect& area, Art face, Art icon, const char* label,
                        SDL_Color ink) const;

        Assets _assets;
        float _coverScale = 1.0f;
    };
}
