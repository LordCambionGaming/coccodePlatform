#include "TextCursor.h"
#include <algorithm>

namespace notebook
{
    namespace
    {
        bool blank(const std::u32string& text)
        {
            return text.find_first_not_of(U' ') == std::u32string::npos;
        }

        void trimRight(std::u32string& text)
        {
            const auto last = text.find_last_not_of(U' ');
            text.resize(last == std::u32string::npos ? 0 : last + 1);
        }
    }

    void TextCursor::place(int row, int column)
    {
        _row = std::clamp(row, 0, ROWS - 1);
        _column = std::clamp(column, 0, COLS);
    }

    void TextCursor::toEndOfText(const Page& page)
    {
        _row = _column = 0;
        for (int row = ROWS - 1; row >= 0; --row)
            if (!blank(page.rows[row]))
            {
                place(row, int(page.rows[row].find_last_not_of(U' ')) + 1);
                return;
            }
    }

    bool TextCursor::insert(Page& page, char32_t c)
    {
        auto& text = page.rows[_row];
        const bool atEnd = _column >= int(text.size());
        if (atEnd && _column < COLS)
        {
            text.resize(_column, U' ');
            text.push_back(c);
            ++_column;
            return true;
        }
        if (!atEnd && int(text.size()) < COLS)
        {
            text.insert(text.begin() + _column, c);
            ++_column;
            return true;
        }
        // Riga piena: si va a capo solo scrivendo in fondo, su una riga libera,
        // per non sovrascrivere appunti gia' presenti.
        if (!atEnd || _row + 1 >= ROWS || !blank(page.rows[_row + 1])) return false;
        std::u32string word;
        const auto space = text.find_last_of(U' ');
        if (c != U' ' && space != std::u32string::npos && space > 0)
        {
            word = text.substr(space + 1);
            text.resize(space);
        }
        ++_row;
        page.rows[_row] = word;
        if (c != U' ') page.rows[_row].push_back(c);
        _column = int(page.rows[_row].size());
        return true;
    }

    bool TextCursor::newLine(Page& page)
    {
        if (_row + 1 >= ROWS) return false;
        bool changed = false;
        if (blank(page.rows[ROWS - 1]))
        {
            // C'e' posto: le righe sotto scorrono e la riga si spezza al cursore.
            auto& text = page.rows[_row];
            std::u32string tail;
            if (_column < int(text.size()))
            {
                tail = text.substr(_column);
                text.resize(_column);
            }
            for (int i = ROWS - 1; i > _row + 1; --i) page.rows[i] = page.rows[i - 1];
            page.rows[_row + 1] = tail;
            changed = true;
        }
        ++_row;
        _column = 0;
        return changed;
    }

    bool TextCursor::backspace(Page& page)
    {
        if (_column > 0)
        {
            auto& text = page.rows[_row];
            --_column;
            if (_column >= int(text.size())) return false;
            text.erase(text.begin() + _column);
            return true;
        }
        if (_row == 0) return false;
        auto& previous = page.rows[_row - 1];
        std::u32string joined = previous;
        trimRight(joined);
        const int join = int(joined.size());
        joined += page.rows[_row];
        --_row;
        if (int(joined.size()) > COLS)
        {
            _column = join;
            return false;
        }
        const bool changed = previous != joined || !blank(page.rows[_row + 1]);
        previous = joined;
        for (int i = _row + 1; i + 1 < ROWS; ++i) page.rows[i] = page.rows[i + 1];
        page.rows[ROWS - 1].clear();
        _column = join;
        return changed;
    }

    bool TextCursor::erase(Page& page)
    {
        auto& text = page.rows[_row];
        if (_column >= int(text.size())) return false;
        text.erase(text.begin() + _column);
        return true;
    }

    void TextCursor::left()
    {
        if (_column > 0) --_column;
        else if (_row > 0) place(_row - 1, COLS);
    }

    void TextCursor::right()
    {
        if (_column < COLS) ++_column;
        else if (_row + 1 < ROWS) place(_row + 1, 0);
    }
}
