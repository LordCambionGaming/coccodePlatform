#include "NotebookFont.h"
#include "Notebook.h"
#include <cstring>

namespace notebook
{
    namespace
    {
        constexpr float PIXEL = 2.5f;

        // 5 colonne x 9 righe: le ultime due sono le discendenti.
        const char* lowerOrSymbol(char32_t c)
        {
            switch (c)
            {
            case 'a': return "...........###.....#.#####...#.####";
            case 'b': return "#....#....####.#...##...##...#####.";
            case 'c': return "...........###.#....#....#...#.###.";
            case 'd': return "....#....#.#####...##...##...#.####";
            case 'e': return "...........###.#...#######.....###.";
            case 'f': return "..##..#..#.#...###...#....#....#...";
            case 'g': return "...........#####...##...##...#.####....#.###.";
            case 'h': return "#....#....####.#...##...##...##...#";
            case 'i': return "..#........##....#....#....#...###.";
            case 'j': return "...#........##....#....#....#....#.#..#..##..";
            case 'k': return "#....#....#..#.#.#..##...#.#..#..#.";
            case 'l': return ".##....#....#....#....#....#...###.";
            case 'm': return "..........##.#.#.#.##.#.##.#.##...#";
            case 'n': return "..........####.#...##...##...##...#";
            case 'o': return "...........###.#...##...##...#.###.";
            case 'p': return "..........####.#...##...##...#####.#....#....";
            case 'q': return "...........#####...##...##...#.####....#....#";
            case 'r': return "..........#.##.##..##....#....#....";
            case 's': return "...........#####.....###.....#####.";
            case 't': return ".#....#...###...#....#....#..#..##.";
            case 'u': return "..........#...##...##...##..##.##.#";
            case 'v': return "..........#...##...##...#.#.#...#..";
            case 'w': return "..........#...##...##.#.##.#.#.#.#.";
            case 'x': return "..........#...#.#.#...#...#.#.#...#";
            case 'y': return "..........#...##...##...##...#.####....#.###.";
            case 'z': return "..........#####...#...#...#...#####";
            case ';': return ".......#...................#...#...";
            case '"': return ".#.#..#.#..........................";
            case '_': return "..............................#####";
            case '=': return "..........#####.....#####..........";
            case '*': return ".....#.#.#.###.#####.###.#.#.#.....";
            case '#': return ".#.#..#.#.#####.#.#.#####.#.#..#.#.";
            case '%': return "##..###.#....#...#...#....#.###..##";
            case '&': return ".##..#..#.#.#...#...#.#.##..#..##.#";
            case '@': return ".###.#...##.####.#.##.####.....####";
            case '<': return "...#...#...#...#.....#.....#.....#.";
            case '>': return ".#.....#.....#.....#...#...#...#...";
            case '[': return ".###..#....#....#....#....#....###.";
            case ']': return ".###....#....#....#....#....#..###.";
            case '{': return "..##..#....#...#.....#....#.....##.";
            case '}': return ".##.....#....#.....#...#....#..##..";
            case '|': return "..#....#....#....#....#....#....#..";
            case '\\': return "#....#.....#.....#.....#.....#....#";
            case '^': return "..#...#.#.#...#....................";
            case '~': return "...............##..##..#...........";
            case '$': return "..#...#####.#...###...#.#####...#..";
            case '`': return ".#.....#...........................";
            case 0x00B0: return ".##..#..#..##......................";
            case 0x20AC: return "..###.#...####..#...####..#.....###";
            case 0x00A3: return "..##..#..#.#...###...#....#...#####";
            case 0x00A7: return ".###.#.....##..#...#.##.....#.###..";
            case 0x00E7: return "...........###.#....#....#...#.###...#...##..";
            default: return nullptr;
            }
        }

        void pixels(SDL_Renderer* r, float x, float y, const char* g, draw::Col color)
        {
            const int length = int(std::strlen(g));
            for (int i = 0; i < length; ++i)
                if (g[i] == '#')
                    draw::rect(r, x + (i % 5) * PIXEL, y + (i / 5) * PIXEL, PIXEL, PIXEL, color);
        }

        void glyph(SDL_Renderer* r, float x, float y, char32_t c, draw::Col color)
        {
            // Accentate = lettera base + accento disegnato sopra.
            char32_t base = c;
            int accent = 0; // -1 grave, +1 acuto
            switch (c)
            {
            case 0x00E0: base = 'a'; accent = -1; break;
            case 0x00E8: base = 'e'; accent = -1; break;
            case 0x00E9: base = 'e'; accent = 1; break;
            case 0x00EC: base = 'i'; accent = -1; break;
            case 0x00F2: base = 'o'; accent = -1; break;
            case 0x00F9: base = 'u'; accent = -1; break;
            case 0x00C0: base = 'A'; accent = -1; break;
            case 0x00C8: base = 'E'; accent = -1; break;
            case 0x00C9: base = 'E'; accent = 1; break;
            case 0x00CC: base = 'I'; accent = -1; break;
            case 0x00D2: base = 'O'; accent = -1; break;
            case 0x00D9: base = 'U'; accent = -1; break;
            default: break;
            }
            if (const char* own = lowerOrSymbol(base))
            {
                // La i accentata perde il puntino.
                if (base == 'i' && accent) own = "...........##....#....#....#...###.";
                pixels(r, x, y, own, color);
            }
            else if (base < 127)
                pixels(r, x, y, draw::glyph(char(base)), color);

            if (accent)
            {
                const float top = y - (base >= 'a' ? 0.5f : 2.0f) * PIXEL;
                const float first = accent < 0 ? 1.0f : 3.0f;
                draw::rect(r, x + first * PIXEL, top, PIXEL, PIXEL, color);
                draw::rect(r, x + (first - accent) * PIXEL, top + PIXEL, PIXEL, PIXEL, color);
            }
        }
    }

    void drawHandText(SDL_Renderer* r, float x, float y, const std::u32string& text,
                      draw::Col color)
    {
        for (std::size_t i = 0; i < text.size(); ++i)
            glyph(r, x + i * CHAR_W, y, text[i], color);
    }
}
