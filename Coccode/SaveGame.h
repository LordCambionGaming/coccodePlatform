#pragma once
#include "CoccodeGame.h"
#include <SDL.h>
#include <cstdio>
#include <string>

// Salvataggio in un piccolo file di testo nella cartella
// dell'utente, cosi' resta anche se si aggiorna il gioco.
namespace save_game
{
    inline std::string path()
    {
        char* dir = SDL_GetPrefPath("LordCambion", "Coccode");
        std::string p = std::string(dir ? dir : "") + "salvataggio.txt";
        SDL_free(dir);
        return p;
    }

    inline void write(const Progress& g)
    {
        SDL_RWops* f = SDL_RWFromFile(path().c_str(), "w");
        if (!f) return;
        char buf[96];
        const int n = std::snprintf(buf, sizeof(buf), "1 %d %d %d %d\n",
                                    g.stage, g.eggs, int(g.completed[0]), int(g.introSeen));
        SDL_RWwrite(f, buf, 1, size_t(n));
        SDL_RWclose(f);
    }

    inline bool exists()
    {
        SDL_RWops* f = SDL_RWFromFile(path().c_str(), "r");
        if (!f) return false;
        char buf[96] = {};
        SDL_RWread(f, buf, 1, sizeof(buf) - 1);
        SDL_RWclose(f);
        int v = 0, stage = 0, eggs = 0, done = 0, intro = 0;
        return std::sscanf(buf, "%d %d %d %d %d", &v, &stage, &eggs, &done, &intro) == 5 &&
               v == 1 && stage >= 0 && stage <= 3 && eggs >= 0 && eggs <= 16 &&
               (done == 0 || done == 1) && (intro == 0 || intro == 1);
    }

    inline void load(Progress& g)
    {
        SDL_RWops* f = SDL_RWFromFile(path().c_str(), "r");
        if (!f) return;
        char buf[96] = {};
        SDL_RWread(f, buf, 1, sizeof(buf) - 1);
        SDL_RWclose(f);
        int v = 0, stage = 0, eggs = 0, done = 0, intro = 0;
        if (std::sscanf(buf, "%d %d %d %d %d", &v, &stage, &eggs, &done, &intro) != 5 || v != 1)
            return; // file rovinato: si parte da capo
        g.stage = stage; g.eggs = eggs; g.completed[0] = done != 0; g.introSeen = intro != 0;
        // Salvataggi vecchi: dopo la sera nel nido c'e' un solo uovo.
        if (g.stage >= 2 && g.eggs > 1) g.eggs = 1;
    }
}
