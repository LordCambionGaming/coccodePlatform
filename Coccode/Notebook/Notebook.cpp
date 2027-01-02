#include "Notebook.h"
#include <algorithm>
#include <utility>

namespace notebook
{
    bool Page::hasContent() const
    {
        if (!strokes.empty()) return true;
        return std::any_of(rows.begin(), rows.end(), [](const std::u32string& row) {
            return row.find_first_not_of(U' ') != std::u32string::npos;
        });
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
}
