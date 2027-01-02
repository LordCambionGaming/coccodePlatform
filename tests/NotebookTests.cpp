// Test del taccuino senza finestra: eventi SDL sintetici sul controller
// e salvataggio su un file temporaneo (mai quello del giocatore).
#define SDL_MAIN_HANDLED
#include "SaveGame.h"
#include "Notebook/NotebookController.h"
#include "Notebook/NotebookLayout.h"
#include "Notebook/Utf8.h"
#include <cstdio>
#include <cstring>
#include <filesystem>

using namespace notebook;

namespace
{
    int failures = 0, checks = 0;
    #define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FALLITO riga %d: %s\n", __LINE__, #x); } } while (0)

    void key(Controller& c, SDL_Keycode code)
    {
        SDL_Event e{}; e.type = SDL_KEYDOWN; e.key.keysym.sym = code; c.handle(e);
    }
    void type(Controller& c, const char* text)
    {
        SDL_Event e{}; e.type = SDL_TEXTINPUT;
        std::strncpy(e.text.text, text, sizeof(e.text.text) - 1); c.handle(e);
    }
    void mouse(Controller& c, Uint32 kind, float x, float y)
    {
        SDL_Event e{}; e.type = kind;
        if (kind == SDL_MOUSEMOTION) { e.motion.x = int(x); e.motion.y = int(y); }
        else { e.button.button = SDL_BUTTON_LEFT; e.button.x = int(x); e.button.y = int(y); }
        c.handle(e);
    }
    void click(Controller& c, const SDL_FRect& r)
    {
        mouse(c, SDL_MOUSEBUTTONDOWN, r.x + r.w / 2, r.y + r.h / 2);
        mouse(c, SDL_MOUSEBUTTONUP, r.x + r.w / 2, r.y + r.h / 2);
    }
    void stroke(Controller& c, float x1, float y1, float x2, float y2)
    {
        mouse(c, SDL_MOUSEBUTTONDOWN, layout::PAGE_X + x1, layout::PAGE_Y + y1);
        mouse(c, SDL_MOUSEMOTION, layout::PAGE_X + x2, layout::PAGE_Y + y2);
        mouse(c, SDL_MOUSEBUTTONUP, layout::PAGE_X + x2, layout::PAGE_Y + y2);
    }
}

int main()
{
    Progress progress;
    Notebook& book = progress.notebook;
    Controller c(book);

    CHECK(book.pageCount() == 1 && book.current().paper == Paper::Lines);
    CHECK(c.onCover());
    type(c, "x");                       // sulla copertina non si scrive
    CHECK(!book.current().hasContent());
    key(c, SDLK_RETURN);
    CHECK(!c.onCover());

    // Scrittura sulle righe, con accentate.
    type(c, "Il maiale \xC3\xA8 qui");
    key(c, SDLK_RETURN);
    type(c, "seconda rigx");
    key(c, SDLK_BACKSPACE);
    type(c, "a");
    CHECK(toUtf8(book.current().rows[0]) == "Il maiale \xC3\xA8 qui");
    CHECK(toUtf8(book.current().rows[1]) == "seconda riga");

    // A capo automatico senza perdere parole.
    key(c, SDLK_RETURN);
    for (int i = 0; i < 12; ++i) type(c, "uovo ");
    CHECK(book.current().rows[2].size() <= std::size_t(COLS));
    CHECK(book.current().rows[3].rfind(U"uovo", 0) == 0);

    // Quadretti e penna.
    click(c, layout::GRID);
    CHECK(book.current().paper == Paper::Grid);
    click(c, layout::PEN);
    stroke(c, 100, 400, 400, 400);
    CHECK(book.current().strokes.size() == 1);
    CHECK(book.current().strokes[0].points.size() > 90); // tratto continuo

    // La gomma taglia il tratto in due e toglie le lettere sotto.
    click(c, layout::ERASER);
    stroke(c, 250, 370, 250, 430);
    CHECK(book.current().strokes.size() == 2);
    stroke(c, TEXT_X + 2, TEXT_Y + 15, TEXT_X + 20, TEXT_Y + 15);
    CHECK(book.current().rows[0].substr(0, 2) == U"  ");
    CHECK(book.current().rows[0].find(U"maiale") != std::u32string::npos);

    // Nuova pagina, cambio pagina, svuota con conferma.
    click(c, layout::ADD);
    CHECK(book.pageCount() == 2 && book.currentIndex() == 1 && !book.current().hasContent());
    click(c, layout::LINES);
    click(c, layout::WRITE);
    type(c, "da cancellare");
    click(c, layout::CLEAR);
    CHECK(book.current().hasContent()); // il primo click chiede conferma
    click(c, layout::CLEAR);
    CHECK(!book.current().hasContent());
    type(c, "  pagina due");
    click(c, layout::PREVIOUS);
    CHECK(book.currentIndex() == 0);
    click(c, layout::NEXT);
    CHECK(book.currentIndex() == 1);

    // Salvataggio e ricarica.
    const auto file = std::filesystem::temp_directory_path() / "coccode_notebook_test.txt";
    std::filesystem::remove(file);
    save_game::pathOverride() = file.string();
    progress.stage = 1; progress.eggs = 1; progress.introSeen = true;
    CHECK(save_game::write(progress));
    Progress loaded;
    save_game::load(loaded);
    CHECK(save_game::exists());
    CHECK(loaded.stage == 1 && loaded.eggs == 1 && loaded.introSeen);
    CHECK(serialize(loaded.notebook) == serialize(book));
    CHECK(loaded.notebook.pageCount() == 2 && loaded.notebook.currentIndex() == 1);
    CHECK(toUtf8(loaded.notebook.current().rows[0]) == "  pagina due");
    CHECK(loaded.notebook.pages()[0].paper == Paper::Grid);
    CHECK(loaded.notebook.pages()[0].strokes.size() == 2);

    // Salvataggio del taccuino non cambia l'avanzamento scritto sul disco.
    Progress transient = loaded;
    transient.stage = 3; transient.eggs = 9;
    CHECK(save_game::writeNotebook(transient));
    Progress again;
    save_game::load(again);
    CHECK(again.stage == 1 && again.eggs == 1);

    // Salvataggio vecchio (solo la riga della partita).
    save_game::writeAll("1 1 1 0 1\n");
    Progress old;
    save_game::load(old);
    CHECK(old.stage == 1 && old.introSeen);
    CHECK(old.notebook.pageCount() == 1 && !old.notebook.current().hasContent());

    // Dati rovinati: niente crash, resta cio' che si legge.
    const Notebook broken = deserialize("1 0 0 0 0\ntaccuino 1\npagine 9 7\npagina 1\n"
        "testo 99 no\ntesto 2 si\ntratto 0 999999999 1 1\ntratto 0 3 1 1\nfine\n");
    CHECK(broken.pageCount() == 1 && broken.currentIndex() == 0);
    CHECK(toUtf8(broken.current().rows[2]) == "si" && broken.current().strokes.empty());

    // Riaprendo, si continua in fondo a quello che c'era gia'.
    {
        Notebook saved = loaded.notebook;
        Controller reopened(saved);
        key(reopened, SDLK_RETURN);
        type(reopened, " ancora");
        CHECK(toUtf8(saved.current().rows[0]) == "  pagina due ancora");
    }

    // Una nuova pagina vuota creata dal giocatore deve sopravvivere alla chiusura
    // e al ciclo di serializzazione/ricaricamento.
    {
        Notebook withNewPage;
        Controller editing(withNewPage);
        key(editing, SDLK_RETURN); // apre il taccuino
        click(editing, layout::ADD);
        CHECK(withNewPage.pageCount() == 2 && withNewPage.currentIndex() == 1);
        CHECK(!withNewPage.current().hasContent());
        CHECK(editing.dirty());

        editing.prepareToClose();
        CHECK(withNewPage.pageCount() == 2 && withNewPage.currentIndex() == 1);
        CHECK(editing.dirty());

        const Notebook reopened = deserialize(serialize(withNewPage));
        CHECK(reopened.pageCount() == 2 && reopened.currentIndex() == 1);
        CHECK(!reopened.current().hasContent());
    }

    // "Strappa foglio" rimuove anche una pagina vuota, ma richiede conferma.
    {
        Notebook tearBook;
        Controller tearing(tearBook);
        key(tearing, SDLK_RETURN); // apre il taccuino
        type(tearing, "pagina da conservare");
        click(tearing, layout::ADD);
        CHECK(tearBook.pageCount() == 2 && tearBook.currentIndex() == 1);
        CHECK(!tearBook.current().hasContent());

        click(tearing, layout::TEAR);
        CHECK(tearBook.pageCount() == 2 && tearing.confirmingTear());
        click(tearing, layout::TEAR);
        CHECK(tearBook.pageCount() == 1 && tearBook.currentIndex() == 0);
        CHECK(toUtf8(tearBook.current().rows[0]) == "pagina da conservare");
        CHECK(tearing.dirty());

        // L'ultima pagina non si può strappare: il quaderno non resta mai senza fogli.
        click(tearing, layout::TEAR);
        click(tearing, layout::TEAR);
        CHECK(tearBook.pageCount() == 1);
        CHECK(tearing.message() == "NON PUOI STRAPPARE L'ULTIMO FOGLIO");
    }

    // Limite di pagine.
    for (int i = 0; i < MAX_PAGES + 5; ++i) click(c, layout::ADD);
    CHECK(book.pageCount() == MAX_PAGES);
    key(c, SDLK_ESCAPE);
    CHECK(c.closeRequested());

    std::filesystem::remove(file);
    std::printf("%d controlli, %d falliti\n", checks, failures);
    return failures ? 1 : 0;
}
