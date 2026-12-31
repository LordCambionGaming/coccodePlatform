#pragma once

#include <SDL.h>

namespace lordcambion
{
// Unico punto di accesso allo stato della tastiera SDL.
// Non possiede il ciclo eventi e non modifica lo stato delle scene.
class InputManager
{
public:
    static bool isDown(SDL_Scancode key);
    static bool wasPressed(const SDL_Event& event, SDL_Keycode key);
};
}
