#pragma once
#include "Notebook.h"
#include <SDL.h>

// Posizioni sullo schermo 1280x720, condivise da disegno e input.
namespace notebook::layout
{
    constexpr float PAGE_X = 196, PAGE_Y = 40;
    inline const SDL_FRect PAGE{ PAGE_X, PAGE_Y, float(PAGE_W), float(PAGE_H) };
    inline const SDL_FRect COVER{ 420, 60, 440, 600 };
    inline const SDL_FRect OPEN{ 530, 560, 220, 56 };

    inline const SDL_FRect WRITE{ 950, 66, 82, 66 };
    inline const SDL_FRect PEN{ 1042, 66, 82, 66 };
    inline const SDL_FRect ERASER{ 1134, 66, 82, 66 };
    inline SDL_FRect ink(int i) { return { 962.0f + i * 66.0f, 168, 44, 44 }; }
    inline const SDL_FRect LINES{ 950, 250, 128, 52 };
    inline const SDL_FRect GRID{ 1088, 250, 128, 52 };
    inline const SDL_FRect PREVIOUS{ 950, 350, 70, 52 };
    inline const SDL_FRect NEXT{ 1146, 350, 70, 52 };
    inline const SDL_FRect ADD{ 950, 416, 266, 52 };
    inline const SDL_FRect CLEAR{ 950, 500, 266, 52 };
    inline const SDL_FRect CLOSE{ 950, 600, 266, 56 };

    inline bool hit(const SDL_FRect& r, float x, float y)
    {
        return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
    }
}
