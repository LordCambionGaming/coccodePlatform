#include "InputManager.h"

namespace lordcambion
{
bool InputManager::isDown(SDL_Scancode key)
{
    const Uint8* state = SDL_GetKeyboardState(nullptr);
    return state && state[key] != 0;
}

bool InputManager::wasPressed(const SDL_Event& event, SDL_Keycode key)
{
    return event.type == SDL_KEYDOWN &&
           event.key.repeat == 0 &&
           event.key.keysym.sym == key;
}
}
