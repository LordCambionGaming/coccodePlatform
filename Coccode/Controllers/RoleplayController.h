#pragma once

namespace lordcambion
{
struct RoleplayInput
{
    float x = 0.0f;
    float y = 0.0f;
    bool moving = false;
};

class RoleplayController
{
public:
    // Movimento RPG a quattro direzioni; la normalizzazione
    // della diagonale e la velocita' restano responsabilita' della scena.
    static RoleplayInput read();
};
}
