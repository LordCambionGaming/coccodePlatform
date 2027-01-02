#pragma once
#include "NotebookAssets.h"
#include <SDL.h>
#include <string>

// Scrittura a mano del taccuino: l'atlante font.png, con lettere
// minuscole e accentate. Ogni carattere occupa CHAR_W x scale.
namespace notebook
{
    void drawHandText(const Assets& assets, float x, float y, const std::u32string& text,
                      SDL_Color color, float scale = 1.0f);

    // Riga centrata: (cx, cy) e' il centro delle maiuscole. Testo in UTF-8.
    void drawHandTextCentered(const Assets& assets, float cx, float cy, const std::string& text,
                              SDL_Color color, float scale = 1.0f);
}
