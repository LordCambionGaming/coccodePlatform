#pragma once
#include "SDL.h"
#include <cmath>
#include <string>
#include <algorithm>
#include <vector>
#include <cstdlib>

// Disegno procedurale con SDL_Renderer: niente sprite esterne per ora.
// Coordinate logiche del gioco: 1280x720 (vedi CoccodeGame).
namespace draw
{
    struct Col { Uint8 r, g, b, a; };
    inline const Col CREAM  = { 255, 243, 214, 255 };
    inline const Col BROWN  = { 122,  72,  32, 255 };
    inline const Col DBROWN = {  74,  42,  18, 255 };
    inline const Col ORANGE = { 240, 140,  40, 255 };
    inline const Col PETROL = {   0, 105, 110, 255 };
    inline const Col RED    = { 205,  45,  45, 255 };
    inline const Col YELLOW = { 250, 200,  60, 255 };
    inline const Col GREEN  = { 105, 170,  80, 255 };
    inline const Col DGREEN = {  62, 120,  58, 255 };
    inline const Col SKY    = { 150, 205, 235, 255 };
    inline const Col WHITE  = { 255, 255, 255, 255 };
    inline const Col DARK   = {  40,  28,  20, 255 };
    inline const Col GREY   = { 150, 150, 155, 255 };
    inline const Col BRASS  = { 190, 145,  60, 255 };

    inline void set(SDL_Renderer* r, Col c) { SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a); }

    // Mouse sempre in coordinate logiche 1280x720, anche a
    // schermo intero o con finestra ridimensionata.
    inline void mouseLogical(SDL_Renderer* r, int windowX, int windowY,
                             float* logicalX, float* logicalY)
    {
        // Con la risoluzione logica SDL converte gia' le coordinate
        // degli eventi mouse: convertirle di nuovo le sfalsa.
        (void)r;
        *logicalX = float(windowX);
        *logicalY = float(windowY);
    }

    inline void rect(SDL_Renderer* r, float x, float y, float w, float h, Col c)
    {
        set(r, c);
        SDL_FRect fr = { x, y, w, h };
        SDL_RenderFillRectF(r, &fr);
    }

    inline void rectOutline(SDL_Renderer* r, float x, float y, float w, float h, Col c, float t = 3)
    {
        rect(r, x, y, w, t, c); rect(r, x, y + h - t, w, t, c);
        rect(r, x, y, t, h, c); rect(r, x + w - t, y, t, h, c);
    }

    inline void circle(SDL_Renderer* r, float cx, float cy, float rad, Col c)
    {
        set(r, c);
        for (float dy = -rad; dy <= rad; dy += 1.0f)
        {
            float dx = std::sqrt(std::max(0.0f, rad * rad - dy * dy));
            SDL_RenderDrawLineF(r, cx - dx, cy + dy, cx + dx, cy + dy);
        }
    }

    inline void ellipse(SDL_Renderer* r, float cx, float cy, float rx, float ry, Col c)
    {
        set(r, c);
        for (float dy = -ry; dy <= ry; dy += 1.0f)
        {
            float t = dy / ry;
            float dx = rx * std::sqrt(std::max(0.0f, 1.0f - t * t));
            SDL_RenderDrawLineF(r, cx - dx, cy + dy, cx + dx, cy + dy);
        }
    }

    inline void line(SDL_Renderer* r, float x1, float y1, float x2, float y2, Col c, float t = 3)
    {
        set(r, c);
        float len = std::hypot(x2 - x1, y2 - y1);
        int steps = std::max(1, int(len));
        for (int i = 0; i <= steps; i++)
        {
            float x = x1 + (x2 - x1) * i / steps;
            float y = y1 + (y2 - y1) * i / steps;
            SDL_FRect fr = { x - t / 2, y - t / 2, t, t };
            SDL_RenderFillRectF(r, &fr);
        }
    }

    inline void triangle(SDL_Renderer* r, float x1, float y1, float x2, float y2, float x3, float y3, Col c)
    {
        SDL_Vertex v[3] = {};
        v[0].position = { x1, y1 }; v[1].position = { x2, y2 }; v[2].position = { x3, y3 };
        for (auto& p : v) p.color = { c.r, c.g, c.b, c.a };
        SDL_RenderGeometry(r, nullptr, v, 3, nullptr, 0);
    }

    inline void egg(SDL_Renderer* r, float cx, float cy, float s, bool gold)
    {
        ellipse(r, cx, cy, s * 0.78f, s, gold ? YELLOW : CREAM);
        ellipse(r, cx - s * 0.25f, cy - s * 0.35f, s * 0.18f, s * 0.3f, WHITE);
        if (gold) circle(r, cx + s * 0.3f, cy + s * 0.2f, s * 0.12f, ORANGE);
    }

    // Mini font 5x7 disegnata a rettangoli: serve finche' non colleghiamo un TTF.
    // Solo maiuscole, cifre e punteggiatura base. Le minuscole vengono alzate.
    inline const char* glyph(char ch)
    {
        switch (ch)
        {
        case 'A': return ".###.#...##...#######...##...##...#";
        case 'B': return "####.#...##...#####.#...##...#####.";
        case 'C': return ".#####....#....#....#....#.....####";
        case 'D': return "###..#..#.#...##...##...##..#.###..";
        case 'E': return "######....#....####.#....#....#####";
        case 'F': return "######....#....####.#....#....#....";
        case 'G': return ".#####....#....#.####...##...#.###.";
        case 'H': return "#...##...##...#######...##...##...#";
        case 'I': return ".###...#....#....#....#....#...###.";
        case 'J': return "..###...#....#....#....#.#..#..##..";
        case 'K': return "#...##..#.#.#..##...#.#..#..#.#...#";
        case 'L': return "#....#....#....#....#....#....#####";
        case 'M': return "#...###.###.#.##.#.##...##...##...#";
        case 'N': return "#...###..##.#.##..###...##...##...#";
        case 'O': return ".###.#...##...##...##...##...#.###.";
        case 'P': return "####.#...##...#####.#....#....#....";
        case 'Q': return ".###.#...##...##...##.#.##..#..##.#";
        case 'R': return "####.#...##...#####.#.#..#..#.#...#";
        case 'S': return ".#####....#.....###.....#....#####.";
        case 'T': return "#####..#....#....#....#....#....#..";
        case 'U': return "#...##...##...##...##...##...#.###.";
        case 'V': return "#...##...##...##...##...#.#.#...#..";
        case 'W': return "#...##...##...##.#.##.#.###.###...#";
        case 'X': return "#...#.#.#...#....#....#...#.#.#...#";
        case 'Y': return "#...##...#.#.#...#....#....#....#..";
        case 'Z': return "#####....#...#...#...#...#....#####";
        case '0': return ".###.#..###.#.###..##...##...#.###.";
        case '1': return "..#...##....#....#....#....#...###.";
        case '2': return ".###.#...#....#...#...#...#...#####";
        case '3': return "#####...#...#...###.....##...#.###.";
        case '4': return "...#...##..#.#.#..#.#####...#....#.";
        case '5': return "######....####.....#....##...#.###.";
        case '6': return ".###.#....#....####.#...##...#.###.";
        case '7': return "#####....#...#...#....#....#....#..";
        case '8': return ".###.#...##...#.###.#...##...#.###.";
        case '9': return ".###.#...##...#.####....#....#.###.";
        case '.': return "................................#..";
        case ',': return "...........................#...#...";
        case '!': return "..#....#....#....#....#.........#..";
        case '?': return ".###.#...#....#...#...#.........#..";
        case ':': return ".......#...................#.......";
        case '-': return "...............#####...............";
        case '+': return ".......#....#..#####..#....#.......";
        case '/': return "....#....#...#...#...#...#....#....";
        case '(': return "...#...#...#....#....#.....#.....#.";
        case ')': return ".#.....#.....#....#....#...#...#...";
        case '\'': return "..#....#...#.......................";
        default:  return "...................................";
        }
    }

    inline float textWidth(const std::string& s, float scale) { return float(s.size()) * 6.0f * scale; }

    inline void text(SDL_Renderer* r, float x, float y, const std::string& s, Col c, float scale = 2.0f)
    {
        float cx = x;
        for (char raw : s)
        {
            char ch = (raw >= 'a' && raw <= 'z') ? char(raw - 'a' + 'A') : raw;
            const char* g = glyph(ch);
            for (int row = 0; row < 7; row++)
                for (int col = 0; col < 5; col++)
                    if (g[row * 5 + col] == '#')
                        rect(r, cx + col * scale, y + row * scale, scale, scale, c);
            cx += 6.0f * scale;
        }
    }

    inline void textCenter(SDL_Renderer* r, float cx, float y, const std::string& s, Col c, float scale = 2.0f)
    {
        text(r, cx - textWidth(s, scale) / 2, y, s, c, scale);
    }

    // Coccode a forme: corpo marrone, coda verde petrolio, cresta e bargigli rossi.
    // (x,y) = centro del corpo, s = scala circa in pixel, dir = +1 destra / -1 sinistra,
    // walk = fase camminata (radianti), airborne = in aria (ala aperta, gambe raccolte).
    inline void coccode(SDL_Renderer* r, float x, float y, float s, int dir, float walk, bool airborne)
    {
        float d = float(dir);
        // gambe alternate con ginocchio, una avanti e una dietro
        for (int i = 0; i < 2; i++)
        {
            float phase = walk + (i ? 3.14159f : 0.0f);
            float hipX = x + d * s * 0.05f, hipY = y + s * 0.42f;
            float footX, footY;
            if (airborne) { footX = hipX - d * s * (0.25f + 0.15f * i); footY = hipY + s * 0.55f; }
            else
            {
                footX = hipX + d * std::sin(phase) * s * 0.55f;
                footY = hipY + s * 0.85f - std::max(0.0f, std::cos(phase)) * s * 0.25f;
            }
            float kneeX = (hipX + footX) / 2 + d * s * 0.18f;
            float kneeY = (hipY + footY) / 2;
            line(r, hipX, hipY, kneeX, kneeY, ORANGE, s * 0.13f);
            line(r, kneeX, kneeY, footX, footY, ORANGE, s * 0.11f);
            line(r, footX, footY, footX + d * s * 0.3f, footY, ORANGE, s * 0.1f);
        }
        // coda verde petrolio, tre piume
        for (int i = -1; i <= 1; i++)
            line(r, x - d * s * 0.75f, y - s * 0.1f,
                 x - d * s * 1.45f, y - s * (0.85f + 0.25f * i), PETROL, s * 0.2f);
        // corpo e ala
        ellipse(r, x, y, s * 0.95f, s * 0.72f, BROWN);
        float wingLift = airborne ? -s * 0.45f : 0.0f;
        ellipse(r, x - d * s * 0.1f, y + s * 0.05f + wingLift, s * 0.55f, s * 0.38f, DBROWN);
        // collo e testa
        float hx = x + d * s * 0.95f, hy = y - s * 0.75f;
        line(r, x + d * s * 0.55f, y - s * 0.3f, hx, hy + s * 0.25f, BROWN, s * 0.5f);
        circle(r, hx, hy, s * 0.42f, BROWN);
        // cresta
        circle(r, hx - d * s * 0.22f, hy - s * 0.45f, s * 0.2f, RED);
        circle(r, hx + d * s * 0.05f, hy - s * 0.55f, s * 0.24f, RED);
        circle(r, hx + d * s * 0.3f,  hy - s * 0.42f, s * 0.18f, RED);
        // bargiglio e becco
        ellipse(r, hx + d * s * 0.28f, hy + s * 0.42f, s * 0.16f, s * 0.3f, RED);
        triangle(r, hx + d * s * 0.35f, hy - s * 0.08f,
                    hx + d * s * 0.95f, hy + s * 0.08f,
                    hx + d * s * 0.35f, hy + s * 0.22f, YELLOW);
        // occhio
        circle(r, hx + d * s * 0.15f, hy - s * 0.12f, s * 0.11f, WHITE);
        circle(r, hx + d * s * 0.2f,  hy - s * 0.12f, s * 0.06f, DARK);
    }

    // Gallina NPC semplice (variante chiara, senza cresta grande)
    inline void hen(SDL_Renderer* r, float x, float y, float s, int dir, Col body)
    {
        float d = float(dir);
        line(r, x, y + s * 0.4f, x - s * 0.2f, y + s * 1.1f, ORANGE, s * 0.1f);
        line(r, x, y + s * 0.4f, x + s * 0.25f, y + s * 1.1f, ORANGE, s * 0.1f);
        line(r, x - d * s * 0.7f, y, x - d * s * 1.2f, y - s * 0.6f, body, s * 0.22f);
        ellipse(r, x, y, s * 0.9f, s * 0.68f, body);
        float hx = x + d * s * 0.85f, hy = y - s * 0.65f;
        circle(r, hx, hy, s * 0.36f, body);
        circle(r, hx, hy - s * 0.42f, s * 0.16f, RED);
        triangle(r, hx + d * s * 0.3f, hy - s * 0.05f, hx + d * s * 0.8f, hy + s * 0.08f,
                 hx + d * s * 0.3f, hy + s * 0.18f, YELLOW);
        circle(r, hx + d * s * 0.12f, hy - s * 0.1f, s * 0.06f, DARK);
    }
    // Stile moderno: forme arrotondate, gradienti, ombre morbide, easing.
    inline float easeOutCubic(float t) { t = std::max(0.0f, std::min(1.0f, t)); float u = 1 - t; return 1 - u * u * u; }
    inline float easeInOut(float t) { t = std::max(0.0f, std::min(1.0f, t)); return t * t * (3 - 2 * t); }

    inline void roundedRect(SDL_Renderer* r, float x, float y, float w, float h, float rad, Col c)
    {
        rad = std::min(rad, std::min(w, h) / 2);
        rect(r, x + rad, y, w - 2 * rad, h, c);
        rect(r, x, y + rad, w, h - 2 * rad, c);
        circle(r, x + rad, y + rad, rad, c);
        circle(r, x + w - rad, y + rad, rad, c);
        circle(r, x + rad, y + h - rad, rad, c);
        circle(r, x + w - rad, y + h - rad, rad, c);
    }

    inline Col mix(Col a, Col b, float t)
    {
        return { Uint8(a.r + (b.r - a.r) * t), Uint8(a.g + (b.g - a.g) * t),
                 Uint8(a.b + (b.b - a.b) * t), Uint8(a.a + (b.a - a.a) * t) };
    }

    inline void vGradient(SDL_Renderer* r, float x, float y, float w, float h, Col top, Col bottom)
    {
        int steps = std::max(1, int(h / 4));
        for (int i = 0; i < steps; i++)
            rect(r, x, y + h * i / steps, w, h / steps + 1, mix(top, bottom, float(i) / steps));
    }

    inline void softShadow(SDL_Renderer* r, float cx, float cy, float rx, float ry)
    {
        for (int i = 3; i >= 1; i--)
            ellipse(r, cx, cy, rx * i / 3.0f, ry * i / 3.0f, { 40, 28, 20, Uint8(28 + (3 - i) * 22) });
    }

    // Particelle semplici: polvere in corsa/atterraggio, foglie, scintille uovo.
    struct Particles
    {
        struct P { float x, y, vx, vy, life, maxLife, size; Col col; float grav; };
        std::vector<P> ps;
        void burst(float x, float y, int n, Col col, float speed, float size, float grav = 300.0f)
        {
            for (int i = 0; i < n; i++)
            {
                float a = float(rand() % 628) / 100.0f;
                float sp = speed * (0.3f + float(rand() % 70) / 100.0f);
                ps.push_back({ x, y, std::cos(a) * sp, std::sin(a) * sp - speed * 0.4f,
                               0.0f, 0.5f + float(rand() % 50) / 100.0f, size, col, grav });
            }
        }
        void update(float dt)
        {
            for (auto& p : ps) { p.life += dt; p.vy += p.grav * dt; p.x += p.vx * dt; p.y += p.vy * dt; }
            ps.erase(std::remove_if(ps.begin(), ps.end(),
                     [](const P& p) { return p.life >= p.maxLife; }), ps.end());
        }
        void render(SDL_Renderer* r, float camX = 0, float camY = 0)
        {
            for (auto& p : ps)
            {
                Col c = p.col;
                c.a = Uint8(220 * (1.0f - p.life / p.maxLife));
                circle(r, p.x - camX, p.y - camY, p.size, c);
            }
        }
    };

}
