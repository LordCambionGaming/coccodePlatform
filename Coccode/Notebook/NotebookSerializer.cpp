#include "NotebookSerializer.h"
#include "Utf8.h"
#include <algorithm>
#include <sstream>
#include <utility>
#include <vector>

namespace notebook
{
    std::string serialize(const Notebook& book)
    {
        std::ostringstream out;
        out << "taccuino 1\npagine " << book.pageCount() << ' ' << book.currentIndex() << '\n';
        for (const auto& page : book.pages())
        {
            out << "pagina " << int(page.paper) << '\n';
            for (int row = 0; row < ROWS; ++row)
            {
                const auto& text = page.rows[row];
                const auto last = text.find_last_not_of(U' ');
                if (last == std::u32string::npos) continue;
                out << "testo " << row << ' ' << toUtf8(text.substr(0, last + 1)) << '\n';
            }
            for (const auto& stroke : page.strokes)
            {
                out << "tratto " << stroke.color << ' ' << stroke.points.size();
                for (const auto& p : stroke.points) out << ' ' << p.x << ' ' << p.y;
                out << '\n';
            }
        }
        out << "fine\n";
        return out.str();
    }

    Notebook deserialize(const std::string& data)
    {
        std::istringstream in(data);
        std::string line;
        bool found = false;
        std::vector<Page> pages;
        int current = 0;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!found) { found = line == "taccuino 1"; continue; }
            std::istringstream fields(line);
            std::string key;
            fields >> key;
            if (key == "fine") break;
            if (key == "pagine")
            {
                int count = 0;
                fields >> count >> current;
            }
            else if (key == "pagina")
            {
                if (int(pages.size()) >= MAX_PAGES) break;
                int paper = 0;
                fields >> paper;
                Page page;
                page.paper = paper == 1 ? Paper::Grid : Paper::Lines;
                pages.push_back(std::move(page));
            }
            else if (key == "testo" && !pages.empty())
            {
                int row = -1;
                if (!(fields >> row) || row < 0 || row >= ROWS) continue;
                fields.get(); // solo lo spazio separatore: gli altri sono testo
                std::string text;
                std::getline(fields, text);
                pages.back().rows[row] = fromUtf8(text).substr(0, COLS);
            }
            else if (key == "tratto" && !pages.empty())
            {
                Stroke stroke;
                int count = 0;
                if (!(fields >> stroke.color >> count) || count <= 0 ||
                    count > MAX_POINTS_PER_PAGE - pages.back().pointCount())
                    continue;
                stroke.color = std::clamp(stroke.color, 0, INK_COLORS - 1);
                stroke.points.reserve(count);
                for (int i = 0; i < count; ++i)
                {
                    int x = 0, y = 0;
                    if (!(fields >> x >> y)) break;
                    stroke.points.push_back({ std::int16_t(std::clamp(x, 0, PAGE_W)),
                                              std::int16_t(std::clamp(y, 0, PAGE_H)) });
                }
                if (int(stroke.points.size()) == count)
                    pages.back().strokes.push_back(std::move(stroke));
            }
        }
        return Notebook(std::move(pages), current);
    }
}
