#include "NotebookRenderer.h"
#include "CoccodeActor.h"
#include "NotebookFont.h"
#include "NotebookLayout.h"
#include <cmath>
#include <string>

namespace notebook
{
    namespace
    {
        using draw::Col;
        const Col INK_TEXT{ 64, 44, 34, 255 };
        const Col PARCHMENT{ 247, 231, 190, 255 };
        const Col PARCHMENT_EDGE{ 224, 199, 148, 255 };
        const Col RULE{ 150, 170, 176, 150 };
        const Col GRID_RULE{ 150, 170, 150, 120 };
        const Col MARGIN{ 200, 90, 70, 170 };
        const Col LEATHER{ 132, 76, 42, 255 };
        const Col LEATHER_DARK{ 86, 48, 28, 255 };
        const Col GOLD{ 240, 194, 86, 255 };
        const Col CREAM{ 248, 232, 196, 255 };
        const Col TEAL{ 22, 128, 124, 255 };
        const Col INKS[INK_COLORS] = {
            { 58, 40, 34, 255 }, { 36, 84, 160, 255 }, { 190, 52, 44, 255 }, { 52, 124, 60, 255 }
        };

        void box(SDL_Renderer* r, const SDL_FRect& b, float radius, Col c)
        {
            draw::roundedRect(r, b.x, b.y, b.w, b.h, radius, c);
        }

        void button(SDL_Renderer* r, const SDL_FRect& b, const std::string& label,
                    bool selected, float scale = 2.0f)
        {
            box(r, { b.x - 3, b.y - 2, b.w + 6, b.h + 7 }, 15, LEATHER_DARK);
            box(r, b, 12, selected ? TEAL : CREAM);
            draw::textCenter(r, b.x + b.w * 0.5f, b.y + b.h * 0.5f - 3.5f * scale, label,
                             selected ? draw::WHITE : INK_TEXT, scale);
        }

        void pencil(SDL_Renderer* r, float x, float y)
        {
            draw::line(r, x + 8, y - 8, x + 28, y - 28, { 240, 180, 50, 255 }, 9);
            draw::triangle(r, x, y, x + 4, y - 12, x + 12, y - 4, { 225, 185, 140, 255 });
            draw::circle(r, x + 1, y - 1, 2, INK_TEXT);
            draw::circle(r, x + 29, y - 29, 5, { 225, 110, 120, 255 });
        }

        void fountainPen(SDL_Renderer* r, float x, float y, Col color)
        {
            draw::line(r, x + 11, y - 11, x + 30, y - 30, LEATHER_DARK, 10);
            draw::line(r, x + 11, y - 11, x + 15, y - 15, GOLD, 11);
            draw::triangle(r, x, y, x + 5, y - 13, x + 13, y - 5, GOLD);
            draw::circle(r, x, y, 3, color);
        }

        void rubber(SDL_Renderer* r, float x, float y)
        {
            draw::line(r, x + 6, y - 8, x + 16, y - 18, { 232, 120, 130, 255 }, 18);
            draw::line(r, x + 17, y - 19, x + 26, y - 28, { 80, 120, 180, 255 }, 18);
        }

        // Stanghette di contorno attorno all'area della gomma.
        void ring(SDL_Renderer* r, float cx, float cy, float radius, Col color)
        {
            draw::set(r, color);
            for (int i = 0; i < 40; ++i)
            {
                const float a = i * 0.15708f, b = (i + 1) * 0.15708f;
                SDL_RenderDrawLineF(r, cx + std::cos(a) * radius, cy + std::sin(a) * radius,
                                    cx + std::cos(b) * radius, cy + std::sin(b) * radius);
            }
        }
    }

    void Renderer::render(SDL_Renderer* r, const Controller& state, float time) const
    {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        draw::rect(r, 0, 0, 1280, 720, { 24, 18, 14, 190 });
        if (state.onCover())
        {
            cover(r, time);
            button(r, layout::CLOSE, "CHIUDI (ESC)", false);
        }
        else
        {
            paper(r, state);
            content(r, state, time);
            toolbar(r, state);
        }
        pointer(r, state);
    }

    void Renderer::cover(SDL_Renderer* r, float time) const
    {
        const SDL_FRect& c = layout::COVER;
        box(r, { c.x + 14, c.y + 14, c.w, c.h }, 28, { 0, 0, 0, 90 });
        box(r, { c.x + 8, c.y + 8, c.w, c.h }, 28, PARCHMENT_EDGE); // pagine sotto
        box(r, c, 28, LEATHER);
        draw::rect(r, c.x + 40, c.y, 16, c.h, LEATHER_DARK);
        for (float y = c.y + 28; y < c.y + c.h - 20; y += 26)
            draw::rect(r, c.x + 20, y, 8, 12, CREAM); // cuciture
        for (int i = 0; i < 2; ++i)
        {
            const float y = i ? c.y + c.h - 18 : c.y + 18;
            draw::circle(r, c.x + c.w - 22, y, 9, GOLD);
        }
        draw::textCenter(r, 652, c.y + 48, "TACCUINO", GOLD, 6.0f);
        draw::textCenter(r, 652, c.y + 102, "D'AVVENTURA", CREAM, 3.0f);

        // Medaglione illustrato: Coccode, l'uovo d'oro e il sentiero.
        draw::circle(r, 652, 330, 132, GOLD);
        draw::circle(r, 652, 330, 122, { 150, 205, 235, 255 });
        draw::circle(r, 700, 282, 20, { 255, 232, 130, 255 });
        draw::ellipse(r, 652, 400, 100, 30, { 105, 170, 80, 255 });
        for (int i = 0; i < 5; ++i)
            draw::circle(r, 598.0f + i * 16, 408.0f - (i % 2) * 8, 3, CREAM);
        coccode_actor::State actor;
        actor.time = time;
        coccode_actor::drawCoccode(r, 636, 400, 112, actor);
        draw::egg(r, 712, 388, 18, true);

        box(r, { c.x + c.w - 70, 370, 90, 34 }, 10, LEATHER_DARK); // linguetta
        draw::circle(r, c.x + c.w - 42, 387, 8, GOLD);
        draw::textCenter(r, 652, 500, "APPUNTI, MAPPE E SEGRETI", CREAM, 2.0f);
        button(r, layout::OPEN, "APRI (INVIO)", false);
    }

    void Renderer::paper(SDL_Renderer* r, const Controller& state) const
    {
        const Notebook& book = state.book();
        const float x = layout::PAGE_X, y = layout::PAGE_Y;
        box(r, { x - 44, y - 18, PAGE_W + 70.0f, PAGE_H + 38.0f }, 24, LEATHER);
        box(r, { x + 6, y + 6, PAGE_W + 6.0f, PAGE_H + 4.0f }, 8, PARCHMENT_EDGE);
        draw::rect(r, x, y, PAGE_W, PAGE_H, PARCHMENT);
        // Segnalibro.
        draw::rect(r, x + PAGE_W - 54, y - 22, 26, 58, MARGIN);
        draw::triangle(r, x + PAGE_W - 54, y + 36, x + PAGE_W - 28, y + 36,
                       x + PAGE_W - 41, y + 48, MARGIN);

        if (book.current().paper == Paper::Lines)
        {
            for (int row = 1; row <= ROWS; ++row)
                draw::rect(r, x, y + TEXT_Y + row * ROW_H - 3, PAGE_W, 1, RULE);
            draw::rect(r, x + TEXT_X - 10, y, 2, PAGE_H, MARGIN);
        }
        else
        {
            for (int gy = TEXT_Y % ROW_H; gy < PAGE_H; gy += ROW_H)
                draw::rect(r, x, y + gy - 3 < y ? y : y + gy - 3, PAGE_W, 1, GRID_RULE);
            for (int gx = TEXT_X % ROW_H; gx < PAGE_W; gx += ROW_H)
                draw::rect(r, x + gx, y, 1, PAGE_H, GRID_RULE);
        }
        // Rilegatura ad anelli.
        for (float ry = y + 36; ry < y + PAGE_H - 20; ry += 60)
        {
            draw::circle(r, x + 14, ry, 7, LEATHER_DARK);
            draw::line(r, x - 24, ry - 4, x + 12, ry, { 196, 190, 176, 255 }, 7);
        }
        draw::textCenter(r, x + PAGE_W * 0.5f, y + 12, "- APPUNTI DI COCCODE -", LEATHER, 2.0f);
        draw::textCenter(r, x + PAGE_W * 0.5f, y + PAGE_H - 17,
                         std::to_string(book.currentIndex() + 1), LEATHER, 2.0f);
    }

    void Renderer::content(SDL_Renderer* r, const Controller& state, float time) const
    {
        const Page& page = state.book().current();
        const float x = layout::PAGE_X, y = layout::PAGE_Y;
        for (const auto& stroke : page.strokes)
        {
            const Col color = INKS[stroke.color];
            const auto& p = stroke.points;
            if (p.size() == 1) draw::circle(r, x + p[0].x, y + p[0].y, 2, color);
            for (std::size_t i = 1; i < p.size(); ++i)
                draw::line(r, x + p[i - 1].x, y + p[i - 1].y, x + p[i].x, y + p[i].y, color, 3);
        }
        for (int row = 0; row < ROWS; ++row)
            drawHandText(r, x + TEXT_X, y + TEXT_Y + row * ROW_H + 5, page.rows[row], INK_TEXT);

        if (state.tool() == ToolKind::Write && std::fmod(time, 1.0f) < 0.6f)
        {
            const TextCursor& c = state.cursor();
            draw::rect(r, x + TEXT_X + c.column() * CHAR_W - 2, y + TEXT_Y + c.row() * ROW_H + 3,
                       2, 22, TEAL);
        }
    }

    void Renderer::toolbar(SDL_Renderer* r, const Controller& state) const
    {
        using namespace layout;
        const Notebook& book = state.book();
        const ToolKind tool = state.tool();
        box(r, { 930, 22, 306, 676 }, 24, LEATHER);

        draw::textCenter(r, 1083, 40, "ASTUCCIO", CREAM, 2.0f);
        const struct { const SDL_FRect& area; ToolKind kind; const char* label; } tools[] = {
            { WRITE, ToolKind::Write, "SCRIVI" }, { PEN, ToolKind::Pen, "PENNA" },
            { ERASER, ToolKind::Eraser, "GOMMA" }
        };
        for (const auto& t : tools)
        {
            button(r, t.area, "", tool == t.kind);
            const float x = t.area.x + 26, y = t.area.y + 42;
            if (t.kind == ToolKind::Write) pencil(r, x, y);
            else if (t.kind == ToolKind::Pen) fountainPen(r, x, y, INKS[state.inkColor()]);
            else rubber(r, x, y);
            draw::textCenter(r, t.area.x + t.area.w * 0.5f, t.area.y + 50, t.label,
                             tool == t.kind ? draw::WHITE : INK_TEXT, 1.4f);
        }
        for (int i = 0; i < INK_COLORS; ++i)
        {
            const SDL_FRect a = ink(i);
            draw::circle(r, a.x + 22, a.y + 22, i == state.inkColor() ? 22.0f : 18.0f,
                         i == state.inkColor() ? GOLD : CREAM);
            draw::circle(r, a.x + 22, a.y + 22, 15, INKS[i]);
        }

        const bool grid = book.current().paper == Paper::Grid;
        draw::textCenter(r, 1083, 228, "CARTA", CREAM, 2.0f);
        button(r, LINES, "RIGHE", !grid);
        button(r, GRID, "QUADRETTI", grid, 1.7f);

        draw::textCenter(r, 1083, 328, "PAGINE", CREAM, 2.0f);
        button(r, PREVIOUS, "", false);
        draw::triangle(r, 994, 364, 994, 388, 974, 376, INK_TEXT);
        button(r, NEXT, "", false);
        draw::triangle(r, 1172, 364, 1172, 388, 1192, 376, INK_TEXT); // frecce disegnate: il font non le ha
        draw::textCenter(r, 1083, 368, std::to_string(book.currentIndex() + 1) + " / " +
                         std::to_string(book.pageCount()), CREAM, 2.6f);
        button(r, ADD, "+ NUOVA PAGINA", false);
        button(r, CLEAR, state.confirmingClear() ? "SICURO? CLICCA" : "SVUOTA PAGINA",
               state.confirmingClear());
        button(r, CLOSE, "CHIUDI (ESC)", false);
        if (!state.message().empty())
            draw::textCenter(r, 1083, 574, state.message(), GOLD, 1.6f);
    }

    void Renderer::pointer(SDL_Renderer* r, const Controller& state) const
    {
        if (state.onCover() || !layout::hit(layout::PAGE, state.mouseX(), state.mouseY())) return;
        if (state.tool() == ToolKind::Pen)
            fountainPen(r, state.mouseX(), state.mouseY(), INKS[state.inkColor()]);
        else if (state.tool() == ToolKind::Eraser)
            ring(r, state.mouseX(), state.mouseY(), ERASER_RADIUS, INK_TEXT);
    }
}
