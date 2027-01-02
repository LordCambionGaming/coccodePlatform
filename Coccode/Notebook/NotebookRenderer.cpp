#include "NotebookRenderer.h"
#include "NotebookFont.h"
#include "NotebookLayout.h"
#include "CoccodeActor.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace notebook
{
    namespace
    {
        const SDL_Color INK_TEXT{ 64, 44, 34, 255 };
        const SDL_Color CREAM{ 255, 243, 214, 255 };
        const SDL_Color WHITE{ 255, 255, 255, 255 };
        // Stessi colori delle boccette in tools/make_taccuino.py.
        const SDL_Color INKS[INK_COLORS] = {
            { 58, 40, 34, 255 }, { 36, 84, 160, 255 }, { 190, 52, 44, 255 }, { 52, 124, 60, 255 }
        };
        constexpr float NIB = 4.6f; // lato del timbro d'inchiostro

        float midX(const SDL_FRect& r) { return r.x + r.w * 0.5f; }
        float midY(const SDL_FRect& r) { return r.y + r.h * 0.5f; }
    }

    void Renderer::update(const Controller& state, float dt)
    {
        const bool hovered = state.onCover() &&
            layout::hit(layout::COVER, state.mouseX(), state.mouseY());
        const float target = hovered ? 1.05f : 1.0f;
        const float step = 0.05f * std::max(0.0f, dt) / 0.15f;
        if (_coverScale < target) _coverScale = std::min(target, _coverScale + step);
        else if (_coverScale > target) _coverScale = std::max(target, _coverScale - step);
    }

    void Renderer::render(const Controller& state, float time) const
    {
        _assets.stretch(Art::Backdrop, { 0, 0, 1280, 720 });
        if (state.onCover())
            cover(_coverScale, time);
        else
        {
            paper(state);
            content(state, time);
            toolbar(state);
        }
        pointer(state);
    }

    void Renderer::wideButton(const SDL_FRect& area, Art face, Art icon, const char* label,
                              SDL_Color ink) const
    {
        _assets.center(face, midX(area), midY(area));
        _assets.center(icon, area.x + 30, midY(area));
        drawHandTextCentered(_assets, midX(area) + 14, midY(area), label, ink, 0.95f);
    }

    void Renderer::cover(float scale, float time) const
    {
        constexpr float BASE_X = layout::COVER.x - 30.0f;
        constexpr float BASE_Y = layout::COVER.y - 20.0f;
        constexpr float CENTER_X = 640.0f;
        constexpr float CENTER_Y = 360.0f;

        _assets.drawScaledOutlined(Art::Cover, BASE_X, BASE_Y, scale, scale > 1.001f);

        // Coccode fa parte visivamente della copertina: usa lo stesso pivot
        // e la stessa scala, cosi' segue l'hover senza disallinearsi.
        const float cx = CENTER_X + (666.0f - CENTER_X) * scale;
        const float feetY = CENTER_Y + (466.0f - CENTER_Y) * scale;
        coccode_actor::drawSprite(_assets.renderer(), "coccode_cover",
                                  cx, feetY, 144.0f * scale, 1, time);
    }

    void Renderer::paper(const Controller& state) const
    {
        const Notebook& book = state.book();
        const float x = layout::PAGE_X, y = layout::PAGE_Y;
        _assets.draw(Art::Book, x - 64, 0);
        _assets.draw(Art::PageBlank, x, y);
        _assets.draw(book.current().paper == Paper::Grid ? Art::RulesGrid : Art::RulesLines, x, y);
        _assets.draw(Art::Binding, x - 30, y);
        _assets.center(Art::Header, x + PAGE_W * 0.5f, y + 21);
        _assets.draw(Art::Bookmark, x + PAGE_W - 61, y - 24);
        _assets.draw(Art::DecorSeal, x - 70, 560);

        const float tagY = y + PAGE_H + 8;
        _assets.center(Art::PageTag, x + PAGE_W * 0.5f, tagY);
        drawHandTextCentered(_assets, x + PAGE_W * 0.5f, tagY,
                             std::to_string(book.currentIndex() + 1), INK_TEXT, 0.8f);
    }

    void Renderer::content(const Controller& state, float time) const
    {
        const Page& page = state.book().current();
        const float x = layout::PAGE_X, y = layout::PAGE_Y;
        const auto dab = [&](float px, float py) {
            _assets.stretch(Art::Brush, { x + px - NIB * 0.5f, y + py - NIB * 0.5f, NIB, NIB });
        };
        for (const auto& stroke : page.strokes)
        {
            _assets.tint(Art::Brush, INKS[stroke.color]);
            const auto& p = stroke.points;
            if (p.size() == 1) dab(p[0].x, p[0].y);
            for (std::size_t i = 1; i < p.size(); ++i)
            {
                const float dx = float(p[i].x - p[i - 1].x), dy = float(p[i].y - p[i - 1].y);
                const int steps = std::max(1, int(std::ceil(std::hypot(dx, dy))));
                for (int s = 0; s <= steps; ++s)
                    dab(p[i - 1].x + dx * s / steps, p[i - 1].y + dy * s / steps);
            }
        }
        for (int row = 0; row < ROWS; ++row)
            drawHandText(_assets, x + TEXT_X, y + TEXT_Y + row * ROW_H + 3, page.rows[row],
                         INK_TEXT);

        if (state.tool() == ToolKind::Write && std::fmod(time, 1.0f) < 0.6f)
        {
            const TextCursor& c = state.cursor();
            _assets.draw(Art::Caret, x + TEXT_X + c.column() * CHAR_W - 4,
                         y + TEXT_Y + c.row() * ROW_H + 2);
        }
    }

    void Renderer::toolbar(const Controller& state) const
    {
        using namespace layout;
        const Notebook& book = state.book();
        _assets.draw(Art::Case, 918, 10);

        const struct { const SDL_FRect& area; ToolKind kind; Art icon; const char* label; } tools[] = {
            { WRITE, ToolKind::Write, Art::IconPencil, "SCRIVI" },
            { PEN, ToolKind::Pen, Art::IconPen, "PENNA" },
            { ERASER, ToolKind::Eraser, Art::IconEraser, "GOMMA" }
        };
        for (const auto& t : tools)
        {
            const bool on = state.tool() == t.kind;
            _assets.center(on ? Art::ButtonToolOn : Art::ButtonTool, midX(t.area), midY(t.area));
            _assets.center(t.icon, midX(t.area), t.area.y + 25);
            drawHandTextCentered(_assets, midX(t.area), t.area.y + 55, t.label,
                                 on ? WHITE : INK_TEXT, 0.72f);
        }
        for (int i = 0; i < INK_COLORS; ++i)
        {
            const SDL_FRect a = ink(i);
            if (i == state.inkColor()) _assets.center(Art::InkSelected, midX(a), midY(a));
            _assets.center(Art(int(Art::Ink0) + i), midX(a), midY(a));
        }

        const bool grid = book.current().paper == Paper::Grid;
        _assets.center(grid ? Art::ButtonLines : Art::ButtonLinesOn, midX(LINES), midY(LINES));
        _assets.center(grid ? Art::ButtonGridOn : Art::ButtonGrid, midX(GRID), midY(GRID));
        drawHandTextCentered(_assets, midX(LINES), LINES.y + 21, "RIGHE", INK_TEXT, 0.85f);
        drawHandTextCentered(_assets, midX(GRID), GRID.y + 21, "QUADRETTI", INK_TEXT, 0.8f);

        _assets.center(Art::ButtonArrow, midX(PREVIOUS), midY(PREVIOUS));
        _assets.center(Art::IconPrevious, midX(PREVIOUS), midY(PREVIOUS));
        _assets.center(Art::ButtonArrow, midX(NEXT), midY(NEXT));
        _assets.center(Art::IconNext, midX(NEXT), midY(NEXT));
        drawHandTextCentered(_assets, 1083, midY(PREVIOUS),
                             std::to_string(book.currentIndex() + 1) + " / " +
                             std::to_string(book.pageCount()), CREAM, 0.95f);

        wideButton(ADD, Art::ButtonWide, Art::IconAdd, "NUOVA PAGINA", INK_TEXT);
        const bool confirm = state.confirmingClear();
        wideButton(CLEAR, confirm ? Art::ButtonWideAlert : Art::ButtonWide, Art::IconClear,
                   confirm ? "SICURO? CLICCA" : "SVUOTA PAGINA", confirm ? WHITE : INK_TEXT);
        const bool confirmTear = state.confirmingTear();
        wideButton(TEAR, confirmTear ? Art::ButtonWideAlert : Art::ButtonWide, Art::IconClear,
                   confirmTear ? "SICURO? CLICCA" : "STRAPPA FOGLIO", confirmTear ? WHITE : INK_TEXT);
        wideButton(CLOSE, Art::ButtonClose, Art::IconClose, "CHIUDI (ESC)", INK_TEXT);

        const std::string& message = state.message();
        if (!message.empty())
        {
            _assets.center(Art::Message, 1083, 612);
            const float scale = std::min(0.85f, 276.0f / (message.size() * CHAR_W));
            drawHandTextCentered(_assets, 1083, 612, message, INK_TEXT, scale);
        }
    }

    void Renderer::pointer(const Controller& state) const
    {
        const float mx = state.mouseX(), my = state.mouseY();
        if (state.onCover() || !layout::hit(layout::PAGE, mx, my)) return;
        if (state.tool() == ToolKind::Pen)
        {
            _assets.draw(Art::CursorPen, mx - 6, my - 50); // il pennino e' in (6, 50)
            _assets.tint(Art::CursorTip, INKS[state.inkColor()]);
            _assets.center(Art::CursorTip, mx, my);
        }
        else if (state.tool() == ToolKind::Eraser)
            _assets.center(Art::CursorEraser, mx, my);
    }
}
