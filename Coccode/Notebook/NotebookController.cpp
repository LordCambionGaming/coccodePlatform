#include "NotebookController.h"
#include "NotebookLayout.h"
#include "Utf8.h"
#include <algorithm>
#include <cmath>

namespace notebook
{
    namespace
    {
        // Caratteri che il font del taccuino sa disegnare.
        bool printable(char32_t c)
        {
            if (c >= 32 && c < 127) return true;
            const std::u32string extra =
                U"\u00E0\u00E8\u00E9\u00EC\u00F2\u00F9\u00C0\u00C8\u00C9\u00CC\u00D2\u00D9"
                U"\u00E7\u00B0\u20AC\u00A3\u00A7";
            return extra.find(c) != std::u32string::npos;
        }
    }

    void Controller::update(float dt)
    {
        _idle += dt;
        _messageTime = std::max(0.0f, _messageTime - dt);
        _confirmTime = std::max(0.0f, _confirmTime - dt);
        if (_confirmTime == 0.0f) _confirmAction = ConfirmAction::None;
        if (_messageTime == 0.0f) _message.clear();
    }

    void Controller::prepareToClose()
    {
        // Le pagine vuote possono essere state create volontariamente dal giocatore.
        // Non eliminarle alla chiusura: addPage() le ha già marcate dirty.
        stopDrag();
    }

    void Controller::handle(const SDL_Event& evt)
    {
        if (evt.type == SDL_MOUSEMOTION)
        {
            _mouseX = float(evt.motion.x);
            _mouseY = float(evt.motion.y);
            if (_dragging &&
                _dragging->drag(_book.current(), _mouseX - layout::PAGE_X, _mouseY - layout::PAGE_Y))
                changed();
        }
        else if (evt.type == SDL_MOUSEBUTTONDOWN && evt.button.button == SDL_BUTTON_LEFT)
        {
            _mouseX = float(evt.button.x);
            _mouseY = float(evt.button.y);
            click(_mouseX, _mouseY);
        }
        else if (evt.type == SDL_MOUSEBUTTONUP && evt.button.button == SDL_BUTTON_LEFT)
            stopDrag();
        else if (evt.type == SDL_WINDOWEVENT && evt.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
            stopDrag();
        else if (evt.type == SDL_KEYDOWN)
            key(evt.key.keysym, evt.key.repeat != 0);
        else if (evt.type == SDL_TEXTINPUT && !_onCover && !_dragging)
            type(evt.text.text);
    }

    void Controller::stopDrag()
    {
        if (_dragging) _dragging->release();
        _dragging = nullptr;
    }

    void Controller::turnTo(int index)
    {
        stopDrag();
        if (!_book.goTo(index)) return;
        _cursor.toEndOfText(_book.current());
        _confirmTime = 0.0f;
        _pageTurned = true;
        changed(); // si salva anche l'ultima pagina aperta
    }

    void Controller::addPage()
    {
        stopDrag();
        if (!_book.addPage())
        {
            say("IL TACCUINO E' PIENO");
            return;
        }
        _cursor.toEndOfText(_book.current());
        _confirmTime = 0.0f;
        _pageTurned = true;
        changed();
    }

    void Controller::tearPage()
    {
        stopDrag();
        if (_book.pageCount() <= 1)
        {
            _confirmTime = 0.0f;
            _confirmAction = ConfirmAction::None;
            say("NON PUOI STRAPPARE L'ULTIMO FOGLIO");
            return;
        }
        if (_confirmAction != ConfirmAction::Tear || _confirmTime <= 0.0f)
        {
            _confirmAction = ConfirmAction::Tear;
            _confirmTime = 2.5f;
            return;
        }
        if (_book.removeCurrentPage())
        {
            _cursor.toEndOfText(_book.current());
            _confirmTime = 0.0f;
            _confirmAction = ConfirmAction::None;
            _pageTurned = true;
            changed();
        }
    }

    void Controller::click(float x, float y)
    {
        using namespace layout;
        if (_onCover)
        {
            if (hit(CLOSE, x, y)) _close = true;
            else if (hit(COVER, x, y)) _onCover = false;
            return;
        }
        if (hit(CLEAR, x, y))
        {
            if (!_book.current().hasContent()) say("LA PAGINA E' GIA' VUOTA");
            else if (!confirmingClear())
            {
                _confirmAction = ConfirmAction::Clear;
                _confirmTime = 2.5f; // serve un secondo click
            }
            else
            {
                _book.current().clearContent();
                _cursor.toEndOfText(_book.current());
                _confirmTime = 0.0f;
                _confirmAction = ConfirmAction::None;
                changed();
            }
            return;
        }
        if (hit(TEAR, x, y))
        {
            tearPage();
            return;
        }
        _confirmTime = 0.0f;
        _confirmAction = ConfirmAction::None;

        if (hit(PAGE, x, y))
        {
            const float px = x - PAGE_X, py = y - PAGE_Y;
            if (_tool == ToolKind::Write)
            {
                _cursor.place(int(std::floor((py - TEXT_Y) / ROW_H)),
                              int(std::lround((px - TEXT_X) / CHAR_W)));
                return;
            }
            _dragging = _tool == ToolKind::Pen ? static_cast<Tool*>(&_pen) : &_eraser;
            const bool full = _book.current().pointCount() >= MAX_POINTS_PER_PAGE;
            if (_dragging->press(_book.current(), px, py)) changed();
            else if (full && _tool == ToolKind::Pen) say("PAGINA PIENA DI INCHIOSTRO");
            return;
        }
        if (hit(WRITE, x, y)) _tool = ToolKind::Write;
        else if (hit(PEN, x, y)) _tool = ToolKind::Pen;
        else if (hit(ERASER, x, y)) _tool = ToolKind::Eraser;
        else if (hit(LINES, x, y) || hit(GRID, x, y))
        {
            const Paper paper = hit(GRID, x, y) ? Paper::Grid : Paper::Lines;
            if (_book.current().paper != paper)
            {
                _book.current().paper = paper;
                changed();
            }
        }
        else if (hit(PREVIOUS, x, y)) turnTo(_book.currentIndex() - 1);
        else if (hit(NEXT, x, y)) turnTo(_book.currentIndex() + 1);
        else if (hit(ADD, x, y)) addPage();
        else if (hit(CLOSE, x, y)) _close = true;
        else
            for (int i = 0; i < INK_COLORS; ++i)
                if (hit(ink(i), x, y))
                {
                    _pen.color = i;
                    _tool = ToolKind::Pen;
                }
    }

    void Controller::key(const SDL_Keysym& pressed, bool repeat)
    {
        const SDL_Keycode k = pressed.sym;
        if (k == SDLK_ESCAPE)
        {
            if (!repeat) _close = true;
            return;
        }
        const bool enter = k == SDLK_RETURN || k == SDLK_KP_ENTER;
        if (_onCover)
        {
            if (enter && !repeat) _onCover = false;
            return;
        }
        if (_dragging) return;
        _confirmTime = 0.0f;
        _confirmAction = ConfirmAction::None;
        Page& page = _book.current();
        if (enter) { if (_cursor.newLine(page)) changed(); }
        else if (k == SDLK_BACKSPACE) { if (_cursor.backspace(page)) changed(); }
        else if (k == SDLK_DELETE) { if (_cursor.erase(page)) changed(); }
        else if (k == SDLK_LEFT) _cursor.left();
        else if (k == SDLK_RIGHT) _cursor.right();
        else if (k == SDLK_UP) _cursor.up();
        else if (k == SDLK_DOWN) _cursor.down();
        else if (k == SDLK_HOME) _cursor.home();
        else if (k == SDLK_END) _cursor.end(page);
        else if (k == SDLK_PAGEUP) turnTo(_book.currentIndex() - 1);
        else if (k == SDLK_PAGEDOWN) turnTo(_book.currentIndex() + 1);
    }

    void Controller::type(const char* utf8)
    {
        _confirmTime = 0.0f;
        for (char32_t c : fromUtf8(utf8))
        {
            if (!printable(c)) continue;
            if (_cursor.insert(_book.current(), c)) changed();
            else say("NON C'E' SPAZIO QUI");
        }
    }
}
