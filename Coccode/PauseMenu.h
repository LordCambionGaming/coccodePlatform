#pragma once
#include "Draw.h"

// Menu di pausa (Esc): riprendi, menu principale, esci dal gioco.
struct PauseMenu
{
    enum Action { NONE, MAIN_MENU };
    bool open = false;
    int sel = 0;

    static float itemY(int i) { return 270.0f + i * 84.0f; }

    static void quit()
    {
        SDL_Event q{};
        q.type = SDL_QUIT;
        SDL_PushEvent(&q);
    }

    // true se l'evento e' della pausa e la scena non deve usarlo.
    bool handle(SDL_Renderer* r, const SDL_Event& evt, Action& action)
    {
        action = NONE;
        const bool key = evt.type == SDL_KEYDOWN && !evt.key.repeat;
        if (!open)
            return false;
        int chosen = -1;
        if (key)
        {
            const SDL_Keycode k = evt.key.keysym.sym;
            if (k == SDLK_ESCAPE) open = false;
            else if (k == SDLK_UP || k == SDLK_w) sel = (sel + 2) % 3;
            else if (k == SDLK_DOWN || k == SDLK_s) sel = (sel + 1) % 3;
            else if (k == SDLK_RETURN || k == SDLK_e) chosen = sel;
        }
        else if (evt.type == SDL_MOUSEMOTION || evt.type == SDL_MOUSEBUTTONDOWN)
        {
            const bool motion = evt.type == SDL_MOUSEMOTION;
            float mx, my;
            draw::mouseLogical(r, motion ? evt.motion.x : evt.button.x,
                               motion ? evt.motion.y : evt.button.y, &mx, &my);
            for (int i = 0; i < 3; i++)
                if (mx >= 470 && mx <= 810 && my >= itemY(i) && my <= itemY(i) + 64)
                {
                    sel = i;
                    if (!motion && evt.button.button == SDL_BUTTON_LEFT) chosen = i;
                }
        }
        if (chosen == 0) open = false;
        if (chosen == 1) { open = false; action = MAIN_MENU; }
        if (chosen == 2) quit();
        return true;
    }

    void render(SDL_Renderer* r) const
    {
        if (!open)
            return;
        draw::rect(r, 0, 0, 1280, 720, draw::Col{ 20, 16, 14, 160 });
        draw::textCenter(r, 640, 190, "PAUSA", draw::Col{ 255, 240, 205, 255 }, 5.0f);
        const char* labels[3] = { "RIPRENDI", "MENU PRINCIPALE", "ESCI DAL GIOCO" };
        for (int i = 0; i < 3; i++)
        {
            draw::roundedRect(r, 470, itemY(i), 340, 64, 14,
                              i == sel ? draw::Col{ 22, 128, 124, 255 } : draw::Col{ 248, 232, 196, 255 });
            draw::textCenter(r, 640, itemY(i) + 22, labels[i],
                             i == sel ? draw::Col{ 255, 255, 255, 255 } : draw::Col{ 90, 62, 34, 255 }, 2.4f);
        }
    }
};
