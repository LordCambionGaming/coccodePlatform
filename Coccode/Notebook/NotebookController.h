#pragma once
#include "DrawingTools.h"
#include "Notebook.h"
#include "TextCursor.h"
#include <SDL.h>
#include <string>

// Input del taccuino: traduce tastiera e mouse in azioni sul modello.
// Non disegna e non salva: segnala solo cosa e' cambiato.
namespace notebook
{
    enum class ToolKind { Write, Pen, Eraser };

    class Controller
    {
    public:
        explicit Controller(Notebook& book) : _book(book) { _cursor.toEndOfText(book.current()); }

        void handle(const SDL_Event& evt);
        void update(float dt);
        // Da chiamare quando si chiude il taccuino: interrompe eventuali disegni
        // in corso. Le pagine vuote create dal giocatore vengono conservate.
        void prepareToClose();

        const Notebook& book() const { return _book; }
        const TextCursor& cursor() const { return _cursor; }
        ToolKind tool() const { return _tool; }
        int inkColor() const { return _pen.color; }
        bool onCover() const { return _onCover; }
        bool closeRequested() const { return _close; }
        bool confirmingClear() const { return _confirmAction == ConfirmAction::Clear && _confirmTime > 0.0f; }
        bool confirmingTear() const { return _confirmAction == ConfirmAction::Tear && _confirmTime > 0.0f; }
        bool mouseDown() const { return _dragging != nullptr; }
        float mouseX() const { return _mouseX; }
        float mouseY() const { return _mouseY; }
        const std::string& message() const { return _message; }

        // Vero se il modello e' cambiato dall'ultimo salvataggio riuscito.
        bool dirty() const { return _dirty; }
        float idleTime() const { return _idle; }
        bool pageTurned() const { return _pageTurned; }
        void saved() { _dirty = false; _pageTurned = false; }
        void saveFailed() { _idle = 0.0f; _pageTurned = false; say("SALVATAGGIO NON RIUSCITO"); }

    private:
        void click(float x, float y);
        void key(const SDL_Keysym& key, bool repeat);
        void type(const char* utf8);
        void turnTo(int index);
        void addPage();
        void tearPage();
        void stopDrag();
        void changed() { _dirty = true; _idle = 0.0f; }
        void say(const std::string& text) { _message = text; _messageTime = 2.5f; }

        enum class ConfirmAction { None, Clear, Tear };

        Notebook& _book;
        TextCursor _cursor;
        PenTool _pen;
        EraserTool _eraser;
        Tool* _dragging = nullptr;
        ToolKind _tool = ToolKind::Write;
        std::string _message;
        float _messageTime = 0, _confirmTime = 0, _idle = 0;
        float _mouseX = 0, _mouseY = 0;
        bool _onCover = true, _close = false, _dirty = false, _pageTurned = false;
        ConfirmAction _confirmAction = ConfirmAction::None;
    };
}
