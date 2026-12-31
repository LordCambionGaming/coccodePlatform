#pragma once

namespace lordcambion
{
struct PlatformInput
{
    float move = 0.0f;
    bool jumpHeld = false;
    bool jumpPressed = false;
};

class PlatformController
{
public:
    // In camera manuale le frecce sono riservate alla camera:
    // il personaggio continua a muoversi con A/D.
    static PlatformInput read(bool cameraManual, bool previousJumpHeld);
};
}
