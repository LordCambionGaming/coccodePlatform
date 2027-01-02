#include "NotebookFont.h"
#include "Notebook.h"
#include "Utf8.h"

namespace notebook
{
    namespace
    {
        // Disposizione dell'atlante, uguale a tools/make_taccuino.py.
        constexpr int ATLAS_COLS = 16;
        constexpr int CELL_W = 19, CELL_H = ROW_H; // 2 px di margine per lato
        constexpr float MARGIN = 2.0f;
        constexpr float CAPS_MIDDLE = 13.1f;      // dal bordo alto della cella

        // Dopo l'ASCII stampabile (32..126) vengono questi.
        const std::u32string EXTRA =
            U"\u00E0\u00E8\u00E9\u00EC\u00F2\u00F9\u00C0\u00C8\u00C9\u00CC\u00D2\u00D9"
            U"\u00E7\u00B0\u20AC\u00A3\u00A7";

        int cellOf(char32_t c)
        {
            if (c >= 32 && c < 127) return int(c) - 32;
            const auto i = EXTRA.find(c);
            return i == std::u32string::npos ? -1 : 95 + int(i);
        }
    }

    void drawHandText(const Assets& assets, float x, float y, const std::u32string& text,
                      SDL_Color color, float scale)
    {
        constexpr int D = Assets::DENSITY;
        assets.tint(Art::Font, color);
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            const int cell = cellOf(text[i]);
            if (cell <= 0) continue; // spazio o carattere sconosciuto
            assets.region(Art::Font,
                { (cell % ATLAS_COLS) * CELL_W * D, (cell / ATLAS_COLS) * CELL_H * D,
                  CELL_W * D, CELL_H * D },
                { x + (i * CHAR_W - MARGIN) * scale, y, CELL_W * scale, CELL_H * scale });
        }
    }

    void drawHandTextCentered(const Assets& assets, float cx, float cy, const std::string& text,
                              SDL_Color color, float scale)
    {
        const std::u32string wide = fromUtf8(text);
        drawHandText(assets, cx - wide.size() * CHAR_W * scale * 0.5f, cy - CAPS_MIDDLE * scale,
                     wide, color, scale);
    }
}
