#pragma once
#include "Draw.h"

// Tasto ESCI in alto a destra: il primo click chiede conferma, il
// secondo (entro 2,5 secondi) chiude il gioco.
namespace exit_button
{
    constexpr float X = 1150.0f, Y = 14.0f, W = 116.0f, H = 38.0f;
    inline Uint32 armedAt = 0;

    inline bool armed() { return armedAt != 0 && SDL_GetTicks() - armedAt < 2500; }

    inline void render(SDL_Renderer* r)
    {
        draw::roundedRect(r, X, Y, W, H, 10, armed() ? draw::Col{ 190, 60, 46, 255 } : draw::Col{ 60, 40, 30, 255 });
        draw::textCenter(r, X + W / 2, Y + 11, armed() ? "SICURO?" : "X ESCI", draw::Col{ 255, 240, 205, 255 }, 1.6f);
    }

    inline void quit()
    {
        SDL_Event q{};
        q.type = SDL_QUIT;
        SDL_PushEvent(&q);
    }

    // true se il click era sul tasto.
    inline bool click(SDL_Renderer* r, const SDL_Event& evt)
    {
        if (evt.type != SDL_MOUSEBUTTONDOWN || evt.button.button != SDL_BUTTON_LEFT)
            return false;
        float mx, my;
        draw::mouseLogical(r, evt.button.x, evt.button.y, &mx, &my);
        if (mx < X || mx > X + W || my < Y || my > Y + H)
            return false;
        if (armed())
            quit();
        else
            armedAt = SDL_GetTicks();
        return true;
    }
}
