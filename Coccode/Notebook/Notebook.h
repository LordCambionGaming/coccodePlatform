#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Dati del taccuino: solo pagine, testo e tratti. Niente SDL qui,
// cosi' il modello si salva e si prova senza aprire una finestra.
namespace notebook
{
    // Misure della pagina in coordinate locali (angolo in alto a sinistra).
    constexpr int PAGE_W = 700;
    constexpr int PAGE_H = 640;
    constexpr int ROWS = 19;
    constexpr int COLS = 41;
    constexpr int ROW_H = 30;        // distanza tra le righe e lato dei quadretti
    constexpr int TEXT_X = 66;       // dopo il margine rosso
    constexpr int TEXT_Y = 60;       // bordo alto della prima riga di testo
    constexpr int CHAR_W = 15;

    constexpr int MAX_PAGES = 50;
    constexpr int MAX_POINTS_PER_PAGE = 30000;
    constexpr int INK_COLORS = 4;

    enum class Paper { Lines = 0, Grid = 1 };

    struct Point { std::int16_t x = 0, y = 0; };

    struct Stroke
    {
        int color = 0;
        std::vector<Point> points;
    };

    struct Page
    {
        Paper paper = Paper::Lines;
        std::array<std::u32string, ROWS> rows;
        std::vector<Stroke> strokes;

        bool hasContent() const;
        int pointCount() const;
        void clearContent(); // testo e disegni, il tipo di carta resta
    };

    // Il quaderno: ha sempre almeno una pagina e una pagina corrente.
    class Notebook
    {
    public:
        Notebook() : _pages(1) {}
        explicit Notebook(std::vector<Page> pages, int current = 0);

        int pageCount() const { return int(_pages.size()); }
        int currentIndex() const { return _current; }
        Page& current() { return _pages[_current]; }
        const Page& current() const { return _pages[_current]; }
        const std::vector<Page>& pages() const { return _pages; }

        bool goTo(int index);
        bool next() { return goTo(_current + 1); }
        bool previous() { return goTo(_current - 1); }
        // Aggiunge una pagina in fondo (stessa carta della corrente) e ci va.
        bool addPage();
        // Strappa la pagina corrente, anche se vuota. Il quaderno conserva sempre almeno una pagina.
        bool removeCurrentPage();
        // Alla chiusura elimina le pagine senza testo né disegni.
        // Se il quaderno è interamente vuoto, ne conserva una.
        bool removeEmptyPages();

    private:
        std::vector<Page> _pages;
        int _current = 0;
    };
}
