#pragma once
#include "NotebookController.h"
#include <SDL.h>

// Disegno del quaderno: copertina, carta, appunti e strumenti.
namespace notebook
{
    class Renderer
    {
    public:
        void render(SDL_Renderer* r, const Controller& state, float time) const;

    private:
        void cover(SDL_Renderer* r, float time) const;
        void paper(SDL_Renderer* r, const Controller& state) const;
        void content(SDL_Renderer* r, const Controller& state, float time) const;
        void toolbar(SDL_Renderer* r, const Controller& state) const;
        void pointer(SDL_Renderer* r, const Controller& state) const;
    };
}
