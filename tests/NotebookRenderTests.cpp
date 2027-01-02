// Texture del taccuino: tutte caricate, e ogni schermata disegnata davvero
// su un renderer software, senza finestra.
#define SDL_MAIN_HANDLED
#include "Notebook/NotebookRenderer.h"
#include "Notebook/NotebookLayout.h"
#include <cstdio>

using namespace notebook;

namespace
{
    int failures = 0, checks = 0;
    #define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
        std::printf("FALLITO riga %d: %s\n", __LINE__, #x); } } while (0)

    void click(Controller& c, const SDL_FRect& r)
    {
        SDL_Event e{}; e.button.button = SDL_BUTTON_LEFT;
        e.button.x = int(r.x + r.w / 2); e.button.y = int(r.y + r.h / 2);
        e.type = SDL_MOUSEBUTTONDOWN; c.handle(e);
        e.type = SDL_MOUSEBUTTONUP; c.handle(e);
    }
}

int main()
{
    SDL_Surface* screen = SDL_CreateRGBSurfaceWithFormat(0, 1280, 720, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer* r = screen ? SDL_CreateSoftwareRenderer(screen) : nullptr;
    if (!r) { std::printf("Renderer non disponibile: %s\n", SDL_GetError()); return 1; }

    {
        Renderer renderer(r);
        for (const auto& path : renderer.assets().missing())
            std::printf("Manca %s\n", path.c_str());
        CHECK(renderer.assets().missing().empty());

        Notebook book;
        Controller c(book);
        // Vero se la schermata cambia qualcosa in quel punto.
        const auto painted = [&](int x, int y) {
            SDL_SetRenderDrawColor(r, 255, 0, 255, 255);
            SDL_RenderClear(r);
            renderer.render(c, 0.0f);
            SDL_RenderFlush(r);
            const Uint8* p = static_cast<const Uint8*>(screen->pixels) + y * screen->pitch + x * 4;
            return !(p[0] == 255 && p[1] == 0 && p[2] == 255);
        };
        CHECK(painted(640, 360));        // copertina
        click(c, layout::COVER);
        CHECK(painted(500, 360));        // pagina
        CHECK(painted(1083, 680));       // astuccio
        click(c, layout::GRID);
        click(c, layout::PEN);
        CHECK(painted(500, 360));
        click(c, layout::ERASER);
        click(c, layout::CLEAR);         // pagina vuota: compare il messaggio
        CHECK(painted(1083, 576));
    } // le texture si liberano qui, prima del renderer

    SDL_DestroyRenderer(r);
    SDL_FreeSurface(screen);
    std::printf("%d controlli, %d falliti\n", checks, failures);
    return failures ? 1 : 0;
}
