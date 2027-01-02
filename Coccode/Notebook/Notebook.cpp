#include "Notebook.h"
#include <algorithm>
#include <utility>

namespace notebook
{
    bool Page::hasContent() const
    {
        // Conserva anche le pagine con solo testo, senza disegni.
        for (const auto& row : rows)
        {
            for (const char32_t ch : row)
            {
                if (ch != U' ' && ch != U'\t' && ch != U'\r' &&
                    ch != U'\n' && ch != U'\v' && ch != U'\f')
                    return true;
            }
        }

        return std::any_of(strokes.begin(), strokes.end(),
            [](const Stroke& stroke) { return !stroke.points.empty(); });
    }

    int Page::pointCount() const
    {
        int total = 0;
        for (const auto& stroke : strokes) total += int(stroke.points.size());
        return total;
    }

    void Page::clearContent()
    {
        for (auto& row : rows) row.clear();
        strokes.clear();
    }

    Notebook::Notebook(std::vector<Page> pages, int current) : _pages(std::move(pages))
    {
        if (_pages.empty()) _pages.resize(1);
        if (int(_pages.size()) > MAX_PAGES) _pages.resize(MAX_PAGES);
        _current = std::clamp(current, 0, pageCount() - 1);
    }

    bool Notebook::goTo(int index)
    {
        if (index < 0 || index >= pageCount() || index == _current) return false;
        _current = index;
        return true;
    }

    bool Notebook::addPage()
    {
        if (pageCount() >= MAX_PAGES) return false;
        Page page;
        page.paper = current().paper;
        _pages.push_back(std::move(page));
        _current = pageCount() - 1;
        return true;
    }

    bool Notebook::removeCurrentPage()
    {
        if (pageCount() <= 1) return false;
        _pages.erase(_pages.begin() + _current);
        if (_current >= pageCount()) _current = pageCount() - 1;
        return true;
    }

    bool Notebook::removeEmptyPages()
    {
        if (pageCount() <= 1) return false;

        const bool hasAnyContent = std::any_of(_pages.begin(), _pages.end(),
            [](const Page& page) { return page.hasContent(); });

        // Non cancellare l'ultima pagina del quaderno: se sono tutte vuote,
        // conserva quella attualmente aperta e il suo tipo di carta.
        if (!hasAnyContent)
        {
            Page onlyPage;
            onlyPage.paper = current().paper;
            _pages.assign(1, std::move(onlyPage));
            _current = 0;
            return true;
        }

        const int oldCurrent = _current;
        std::vector<Page> kept;
        kept.reserve(_pages.size());
        int newCurrent = -1;
        int previousKept = -1;

        for (int i = 0; i < pageCount(); ++i)
        {
            if (!_pages[i].hasContent()) continue;

            const int newIndex = int(kept.size());
            if (i < oldCurrent) previousKept = newIndex;
            if (i == oldCurrent) newCurrent = newIndex;
            kept.push_back(std::move(_pages[i]));
        }

        if (int(kept.size()) == pageCount()) return false;
        _pages = std::move(kept);
        _current = newCurrent >= 0 ? newCurrent
                 : previousKept >= 0 ? previousKept : 0;
        return true;
    }
}
