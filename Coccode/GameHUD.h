#pragma once
#include <SDL.h>
#include <string>

namespace game_hud
{
    // HUD condiviso: la scena fornisce soltanto i valori di gioco correnti.
    void render(SDL_Renderer* renderer, int eggs, int feathers, int points,
                const std::string& objective);
}
