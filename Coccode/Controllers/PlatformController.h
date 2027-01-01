#pragma once

namespace lordcambion
{
struct PlatformInput
{
    float move = 0.0f;
    bool jumpHeld = false;
    bool jumpPressed = false;
};

// Stato di movimento in metri (y verso l'alto).
struct PlatformMotion
{
    float vx = 0.0f, vy = 0.0f, coyote = 0.0f;
    int dir = 1;
    bool gliding = false;
};

enum class PlatformJump { NONE, GROUND, WALL };

class PlatformController
{
public:
    static constexpr float PIXELS_PER_METER = 64.0f;
    static constexpr float GRAVITY = 28.0f;
    static constexpr float MAX_FALL_SPEED = 10.0f;

    // Regole di corsa, salto e planata comuni a tutti i livelli.
    // Gravita' e collisioni restano alla scena.
    static PlatformJump apply(PlatformMotion& motion, const PlatformInput& input,
                              bool animal, bool grounded, int wallDir, float dt);

    // In camera manuale le frecce sono riservate alla camera:
    // il personaggio continua a muoversi con A/D.
    static PlatformInput read(bool cameraManual, bool previousJumpHeld);
};
}
