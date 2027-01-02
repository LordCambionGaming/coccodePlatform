#pragma once
#include <SDL.h>
#include <array>
#include <string>
#include <vector>

// Le texture del taccuino: un solo elenco dei file (in NotebookAssets.cpp),
// caricate tutte insieme e distrutte con questo oggetto.
namespace notebook
{
    enum class Art
    {
        Backdrop, Cover, Book, PageBlank, RulesLines, RulesGrid, Binding, Header,
        Bookmark, DecorSeal, Case, PageTag, Message, Font,
        ButtonTool, ButtonToolOn, ButtonLines, ButtonLinesOn, ButtonGrid, ButtonGridOn,
        ButtonArrow, ButtonWide, ButtonWideAlert, ButtonClose,
        IconPencil, IconPen, IconEraser, IconPrevious, IconNext, IconAdd, IconClear,
        IconClose,
        Ink0, Ink1, Ink2, Ink3, InkSelected, // le boccette seguono INK_COLORS
        Brush, Caret, CursorPen, CursorTip, CursorEraser,
        Count
    };

    class Assets
    {
    public:
        // I PNG hanno il doppio dei pixel rispetto allo schermo 1280x720.
        static constexpr int DENSITY = 2;

        explicit Assets(SDL_Renderer* renderer);
        ~Assets();
        Assets(const Assets&) = delete;
        Assets& operator=(const Assets&) = delete;

        // File che non si sono caricati (vuoto = tutto a posto).
        const std::vector<std::string>& missing() const { return _missing; }
        SDL_Renderer* renderer() const { return _renderer; }
        static const char* file(Art art);

        void draw(Art art, float x, float y) const;        // angolo in alto a sinistra
        void center(Art art, float cx, float cy) const;    // misura naturale
        void drawScaledOutlined(Art art, float x, float y, float scale, bool outline) const;
        void stretch(Art art, const SDL_FRect& area) const;
        void region(Art art, const SDL_Rect& source, const SDL_FRect& area) const;
        void tint(Art art, SDL_Color color) const;         // bianco = colori originali

    private:
        static constexpr std::size_t COUNT = std::size_t(Art::Count);
        SDL_Texture* texture(Art art) const { return _textures[std::size_t(art)]; }
        SDL_FPoint size(Art art) const;

        SDL_Renderer* _renderer;
        std::array<SDL_Texture*, COUNT> _textures{};
        std::vector<std::string> _missing;
    };
}
