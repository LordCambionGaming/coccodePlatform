#include "RoleplayController.h"
#include "InputManager.h"
#include <SDL.h>

namespace lordcambion
{
RoleplayInput RoleplayController::read()
{
    RoleplayInput input;

    if (InputManager::isDown(SDL_SCANCODE_A) ||
        InputManager::isDown(SDL_SCANCODE_LEFT))
        input.x -= 1.0f;

    if (InputManager::isDown(SDL_SCANCODE_D) ||
        InputManager::isDown(SDL_SCANCODE_RIGHT))
        input.x += 1.0f;

    if (InputManager::isDown(SDL_SCANCODE_W) ||
        InputManager::isDown(SDL_SCANCODE_UP))
        input.y -= 1.0f;

    if (InputManager::isDown(SDL_SCANCODE_S) ||
        InputManager::isDown(SDL_SCANCODE_DOWN))
        input.y += 1.0f;

    input.moving = input.x != 0.0f || input.y != 0.0f;
    return input;
}
}
