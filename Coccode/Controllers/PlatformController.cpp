#include "PlatformController.h"
#include "InputManager.h"
#include <SDL.h>
#include <algorithm>

namespace
{
    constexpr float RUN_SPEED = 4.2f;
    constexpr float CHICKEN_SPEED = 2.6f;   // il pollo zampetta piu' piano
    constexpr float GROUND_ACCEL = 18.0f;
    constexpr float AIR_ACCEL = 10.0f;
    constexpr float COYOTE_TIME = 0.12f;
    constexpr float JUMP_SPEED = 8.8f;
    constexpr float WALL_JUMP_SPEED = 8.2f;
    constexpr float WALL_JUMP_PUSH = 3.8f;
    constexpr float JUMP_CUT_SPEED = 3.2f;
    constexpr float GLIDE_SPEED = 4.6f;
    constexpr float GLIDE_BRAKE_SPEED = 1.8f;
    constexpr float GLIDE_SINK_SPEED = -1.4f;
}

namespace lordcambion
{
PlatformJump PlatformController::apply(PlatformMotion& m, const PlatformInput& input,
                                       bool animal, bool grounded, int wallDir, float dt)
{
    PlatformJump jump = PlatformJump::NONE;
    m.coyote = grounded ? COYOTE_TIME : m.coyote - dt;
    if (input.move != 0.0f)
        m.dir = input.move > 0.0f ? 1 : -1;
    const float targetVx = input.move * (animal ? CHICKEN_SPEED : RUN_SPEED);
    const float accel = (grounded ? GROUND_ACCEL : AIR_ACCEL) * dt;
    m.vx += std::clamp(targetVx - m.vx, -accel, accel);

    // Il pollo salta; wall-jump e planata restano solo di Coccode.
    if (input.jumpPressed && m.coyote > 0.0f)
    {
        m.vy = JUMP_SPEED;
        m.coyote = 0.0f;
        jump = PlatformJump::GROUND;
    }
    else if (!animal && input.jumpPressed && wallDir != 0 && !grounded)
    {
        m.vy = WALL_JUMP_SPEED;
        m.vx = -float(wallDir) * WALL_JUMP_PUSH;
        m.dir = -wallDir;
        jump = PlatformJump::WALL;
    }
    if (!input.jumpHeld && m.vy > JUMP_CUT_SPEED)
        m.vy = JUMP_CUT_SPEED;

    // Planata: in aria tieni premuto salto e scendi piano.
    m.gliding = !animal && !grounded && jump == PlatformJump::NONE &&
                input.jumpHeld && m.vy < 1.2f;
    if (m.gliding)
    {
        // Compensa la gravita' applicata dalla scena dopo il controller.
        // Con risposta 7/s, il target interno deve anticipare GRAVITY/7:
        // dopo l'integrazione della gravita' la velocita' si stabilizza a -1.4 m/s.
        constexpr float GLIDE_RESPONSE = 7.0f;
        constexpr float GLIDE_CONTROL_TARGET = GLIDE_SINK_SPEED +
                                                PlatformController::GRAVITY / GLIDE_RESPONSE;
        m.vy += (GLIDE_CONTROL_TARGET - m.vy) * std::min(1.0f, dt * GLIDE_RESPONSE);
        float glideVx = float(m.dir) * GLIDE_SPEED;
        if (input.move == -float(m.dir))
            glideVx = float(m.dir) * GLIDE_BRAKE_SPEED;
        m.vx += (glideVx - m.vx) * std::min(1.0f, dt * 2.6f);
    }
    m.vy = std::max(m.vy, -MAX_FALL_SPEED);
    return jump;
}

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
