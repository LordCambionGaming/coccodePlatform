#pragma once
#include "Draw.h"
#include <string>

// Font a quadretti per gli appunti: maiuscole, minuscole e accentate.
// draw::text resta per l'interfaccia (solo maiuscole).
namespace notebook
{
    // (x,y) = angolo in alto a sinistra delle maiuscole; avanzamento CHAR_W.
    void drawHandText(SDL_Renderer* r, float x, float y, const std::u32string& text,
                      draw::Col color);
}
