#include "PlatformController.h"
#include "InputManager.h"
#include <SDL.h>

namespace lordcambion
{
PlatformInput PlatformController::read(bool cameraManual, bool previousJumpHeld)
{
    PlatformInput input;

    if (InputManager::isDown(SDL_SCANCODE_A) ||
        (!cameraManual && InputManager::isDown(SDL_SCANCODE_LEFT)))
        input.move -= 1.0f;

    if (InputManager::isDown(SDL_SCANCODE_D) ||
        (!cameraManual && InputManager::isDown(SDL_SCANCODE_RIGHT)))
        input.move += 1.0f;

    input.jumpHeld =
        InputManager::isDown(SDL_SCANCODE_SPACE) ||
        InputManager::isDown(SDL_SCANCODE_W) ||
        (!cameraManual && InputManager::isDown(SDL_SCANCODE_UP));

    input.jumpPressed = input.jumpHeld && !previousJumpHeld;
    return input;
}
}
