#pragma once
#include "Notebook.h"

// Scrittura da tastiera sulle righe di una pagina.
namespace notebook
{
    class TextCursor
    {
    public:
        int row() const { return _row; }
        int column() const { return _column; }
        void place(int row, int column);
        // In fondo agli appunti gia' scritti, per continuare senza infilarsi in mezzo.
        void toEndOfText(const Page& page);

        // Le funzioni di modifica ritornano true se la pagina cambia.
        bool insert(Page& page, char32_t c); // false anche se non c'e' spazio
        bool newLine(Page& page);
        bool backspace(Page& page);
        bool erase(Page& page);              // tasto Canc

        void left();
        void right();
        void up() { place(_row - 1, _column); }
        void down() { place(_row + 1, _column); }
        void home() { _column = 0; }
        void end(const Page& page) { place(_row, int(page.rows[_row].size())); }

    private:
        int _row = 0;
        int _column = 0;
    };
}
