#include "CoccodeGame.h"
#include "Singleton.h"
#include <cstdio>
#include <filesystem>
#include <SDL.h>
#include <string>

int main(int argc, char* argv[])
{
    (void)argc; (void)argv;
    printf("Coccode - Uova Rubate\n");
    // Gli asset stanno accanto all'eseguibile, da qualunque cartella parta.
    if (char* base = SDL_GetBasePath())
    {
        std::filesystem::current_path(std::filesystem::u8path(base));
        SDL_free(base);
    }
    try
    {
        lordcambion::Game::setInstance(new lordcambion::CoccodeGame());
        lordcambion::Game::instance()->init();
        lordcambion::Game::instance()->run();
    }
    catch (const char* err)
    {
        printf("ERRORE: %s\n", err);
        return 1;
    }
    catch (std::string err)
    {
        printf("ERRORE: %s\n", err.c_str());
        return 1;
    }
    return 0;
}
