#include "DrawingTools.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace notebook
{
    namespace
    {
        constexpr float SPACING = 3.0f; // distanza massima tra due punti di un tratto

        Point toPoint(float x, float y)
        {
            return { std::int16_t(std::lround(std::clamp(x, 0.0f, float(PAGE_W)))),
                     std::int16_t(std::lround(std::clamp(y, 0.0f, float(PAGE_H)))) };
        }
    }

    bool PenTool::press(Page& page, float x, float y)
    {
        _drawing = page.pointCount() < MAX_POINTS_PER_PAGE;
        if (!_drawing) return false;
        _x = std::clamp(x, 0.0f, float(PAGE_W));
        _y = std::clamp(y, 0.0f, float(PAGE_H));
        page.strokes.push_back({ color, { toPoint(_x, _y) } });
        return true;
    }

    bool PenTool::drag(Page& page, float x, float y)
    {
        if (!_drawing || page.strokes.empty()) return false;
        x = std::clamp(x, 0.0f, float(PAGE_W));
        y = std::clamp(y, 0.0f, float(PAGE_H));
        const float length = std::hypot(x - _x, y - _y);
        if (length < 1.0f) return false;
        const int steps = std::max(1, int(std::ceil(length / SPACING)));
        int room = MAX_POINTS_PER_PAGE - page.pointCount();
        for (int i = 1; i <= steps && room > 0; ++i, --room)
            page.strokes.back().points.push_back(
                toPoint(_x + (x - _x) * i / steps, _y + (y - _y) * i / steps));
        _x = x;
        _y = y;
        return true;
    }

    bool EraserTool::press(Page& page, float x, float y)
    {
        _erasing = true;
        _x = x;
        _y = y;
        return eraseAt(page, x, y);
    }

    bool EraserTool::drag(Page& page, float x, float y)
    {
        if (!_erasing) return false;
        // Passi intermedi: un movimento veloce non lascia buchi.
        const int steps = std::max(1, int(std::ceil(std::hypot(x - _x, y - _y) / (ERASER_RADIUS * 0.5f))));
        bool changed = false;
        for (int i = 1; i <= steps; ++i)
            changed |= eraseAt(page, _x + (x - _x) * i / steps, _y + (y - _y) * i / steps);
        _x = x;
        _y = y;
        return changed;
    }

    bool EraserTool::eraseAt(Page& page, float x, float y)
    {
        bool changed = false;
        const auto inside = [x, y](const Point& p) {
            return std::hypot(p.x - x, p.y - y) <= ERASER_RADIUS;
        };

        std::vector<Stroke> kept;
        kept.reserve(page.strokes.size());
        for (auto& stroke : page.strokes)
        {
            if (std::none_of(stroke.points.begin(), stroke.points.end(), inside))
            {
                kept.push_back(std::move(stroke));
                continue;
            }
            changed = true;
            Stroke piece{ stroke.color, {} };
            for (const auto& p : stroke.points)
            {
                if (!inside(p)) piece.points.push_back(p);
                else if (!piece.points.empty())
                {
                    kept.push_back(piece);
                    piece.points.clear();
                }
            }
            if (!piece.points.empty()) kept.push_back(std::move(piece));
        }
        page.strokes = std::move(kept);

        // Lettere: diventano spazi, cosi' il resto della riga non si sposta.
        for (int row = 0; row < ROWS; ++row)
        {
            auto& text = page.rows[row];
            const float cy = TEXT_Y + row * ROW_H + ROW_H * 0.5f;
            for (int col = 0; col < int(text.size()); ++col)
            {
                if (text[col] == U' ') continue;
                const float cx = TEXT_X + col * CHAR_W + CHAR_W * 0.5f;
                const float dx = std::max(0.0f, std::fabs(x - cx) - CHAR_W * 0.5f);
                const float dy = std::max(0.0f, std::fabs(y - cy) - ROW_H * 0.35f);
                if (std::hypot(dx, dy) > ERASER_RADIUS * 0.6f) continue;
                text[col] = U' ';
                changed = true;
            }
        }
        return changed;
    }
}
