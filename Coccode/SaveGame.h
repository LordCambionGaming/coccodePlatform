#pragma once
#include "CoccodeGame.h"
#include "Notebook/NotebookSerializer.h"
#include <SDL.h>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Salvataggio in un piccolo file di testo nella cartella
// dell'utente, cosi' resta anche se si aggiorna il gioco.
namespace save_game
{
    // Vuoto = cartella dell'utente. I test lo puntano a un file temporaneo.
    inline std::string& pathOverride()
    {
        static std::string value;
        return value;
    }

    inline std::string path()
    {
        if (!pathOverride().empty()) return pathOverride();
        char* dir = SDL_GetPrefPath("LordCambion", "Coccode");
        std::string p = std::string(dir ? dir : "") + "salvataggio.txt";
        SDL_free(dir);
        return p;
    }

    // Tutto il file: la riga della partita e, sotto, il taccuino.
    inline std::string readAll()
    {
        std::string data;
        SDL_RWops* f = SDL_RWFromFile(path().c_str(), "rb");
        if (!f) return data;
        char buf[4096];
        for (size_t n; (n = SDL_RWread(f, buf, 1, sizeof(buf))) > 0;)
            data.append(buf, n);
        SDL_RWclose(f);
        return data;
    }

    // Scrive su un file provvisorio e poi lo sostituisce: un'interruzione
    // a meta' non rovina il salvataggio precedente.
    inline bool writeAll(const std::string& data)
    {
        const std::string target = path();
        const std::string temporary = target + ".tmp";
        SDL_RWops* f = SDL_RWFromFile(temporary.c_str(), "wb");
        if (!f) return false;
        const bool written = SDL_RWwrite(f, data.data(), 1, data.size()) == data.size();
        const bool closed = SDL_RWclose(f) == 0;
        if (!written || !closed)
        {
            std::error_code cleanupError;
            std::filesystem::remove(std::filesystem::u8path(temporary), cleanupError);
            return false;
        }

        const auto temporaryPath = std::filesystem::u8path(temporary);
        const auto targetPath = std::filesystem::u8path(target);
#ifdef _WIN32
        // std::filesystem::rename non sostituisce in modo affidabile un file
        // gia' esistente su Windows: il salvataggio falliva dal secondo update.
        if (!MoveFileExW(temporaryPath.c_str(), targetPath.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            std::error_code cleanupError;
            std::filesystem::remove(temporaryPath, cleanupError);
            return false;
        }
#else
        std::error_code error;
        std::filesystem::rename(temporaryPath, targetPath, error);
        if (error)
        {
            std::error_code cleanupError;
            std::filesystem::remove(temporaryPath, cleanupError);
            return false;
        }
#endif
        return true;
    }

    inline std::string progressLine(const Progress& g)
    {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "1 %d %d %d %d\n",
                      g.stage, g.eggs, int(g.completed[0]), int(g.introSeen));
        return buf;
    }

    inline bool write(const Progress& g)
    {
        return writeAll(progressLine(g) + notebook::serialize(g.notebook));
    }

    // Salva solo il taccuino: la riga della partita sul disco resta com'era,
    // cosi' scrivere appunti a meta' livello non cambia l'avanzamento.
    inline bool writeNotebook(const Progress& g)
    {
        const std::string old = readAll();
        const auto end = old.find('\n');
        const std::string first = old.compare(0, 2, "1 ") == 0 && end != std::string::npos
            ? old.substr(0, end + 1) : progressLine(g);
        return writeAll(first + notebook::serialize(g.notebook));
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
        const std::string data = readAll();
        int v = 0, stage = 0, eggs = 0, done = 0, intro = 0;
        if (std::sscanf(data.c_str(), "%d %d %d %d %d", &v, &stage, &eggs, &done, &intro) != 5 || v != 1)
            return; // file rovinato: si parte da capo
        g.notebook = notebook::deserialize(data);
        g.stage = stage; g.eggs = eggs; g.completed[0] = done != 0; g.introSeen = intro != 0;
        // Salvataggi vecchi: dopo la sera nel nido c'e' un solo uovo.
        if (g.stage >= 2 && g.eggs > 1) g.eggs = 1;
    }
}
