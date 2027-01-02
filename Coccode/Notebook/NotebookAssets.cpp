#include "NotebookAssets.h"
#include "graphicsUtils.h" // Color, usato da sdlUtils.h
#include "sdlUtils.h"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <iterator>

namespace notebook
{
    namespace
    {
        const char* const FOLDER = "assets/taccuino/";

        // Stesso ordine di Art. Le sprite si rigenerano con tools/make_taccuino.py.
        const char* const FILES[] = {
            "backdrop", "cover", "book", "page_blank", "rules_lines", "rules_grid",
            "binding", "header", "bookmark", "decor_seal", "case", "page_tag",
            "message", "font",
            "btn_tool", "btn_tool_on", "btn_lines", "btn_lines_on", "btn_grid",
            "btn_grid_on", "btn_arrow", "btn_wide", "btn_wide_alert", "btn_close",
            "icon_pencil", "icon_pen", "icon_eraser", "icon_prev", "icon_next",
            "icon_add", "icon_clear", "icon_close",
            "ink_0", "ink_1", "ink_2", "ink_3", "ink_selected",
            "brush", "caret", "cursor_pen", "cursor_tip", "cursor_eraser"
        };
        static_assert(std::size(FILES) == std::size_t(Art::Count),
                      "Ogni Art deve avere il suo file");
    }

    const char* Assets::file(Art art) { return FILES[std::size_t(art)]; }

    Assets::Assets(SDL_Renderer* renderer) : _renderer(renderer)
    {
        // Come SpriteFactory: prima accanto all'eseguibile, poi nella cartella corrente.
        char* base = SDL_GetBasePath();
        const std::string root = base ? base : "";
        SDL_free(base);

        for (std::size_t i = 0; i < COUNT; ++i)
        {
            const std::string path = std::string(FOLDER) + FILES[i] + ".png";
            try { _textures[i] = lordcambion::loadTexture(renderer, root + path); }
            catch (const std::string&)
            {
                try { _textures[i] = lordcambion::loadTexture(renderer, path); }
                catch (const std::string& error)
                {
                    std::cerr << error << "\n";
                    _missing.push_back(path);
                    continue;
                }
            }
            // Disegni a mano ridotti a meta': filtro morbido, non a pixel netti.
            SDL_SetTextureBlendMode(_textures[i], SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(_textures[i], SDL_ScaleModeLinear);
        }
    }

    Assets::~Assets()
    {
        for (SDL_Texture* t : _textures)
            if (t) SDL_DestroyTexture(t);
    }

    SDL_FPoint Assets::size(Art art) const
    {
        int w = 0, h = 0;
        if (texture(art)) SDL_QueryTexture(texture(art), nullptr, nullptr, &w, &h);
        return { float(w) / DENSITY, float(h) / DENSITY };
    }

    void Assets::draw(Art art, float x, float y) const
    {
        const SDL_FPoint s = size(art);
        stretch(art, { x, y, s.x, s.y });
    }

    void Assets::center(Art art, float cx, float cy) const
    {
        const SDL_FPoint s = size(art);
        stretch(art, { cx - s.x * 0.5f, cy - s.y * 0.5f, s.x, s.y });
    }

    void Assets::drawScaledOutlined(Art art, float x, float y, float scale, bool outline) const
    {
        SDL_Texture* image = texture(art);
        if (!image) return;

        const SDL_FPoint natural = size(art);
        const float width = natural.x * scale;
        const float height = natural.y * scale;
        const SDL_FRect area{ x + (natural.x - width) * 0.5f,
                              y + (natural.y - height) * 0.5f, width, height };

        if (outline)
        {
            Uint8 oldR = 255, oldG = 255, oldB = 255, oldA = 255;
            SDL_GetTextureColorMod(image, &oldR, &oldG, &oldB);
            SDL_GetTextureAlphaMod(image, &oldA);
            SDL_SetTextureColorMod(image, 255, 255, 255);
            SDL_SetTextureAlphaMod(image, 230);

            constexpr float EDGE = 2.0f;
            const SDL_FPoint offsets[] = {
                { -EDGE, 0 }, { EDGE, 0 }, { 0, -EDGE }, { 0, EDGE },
                { -EDGE, -EDGE }, { EDGE, -EDGE }, { -EDGE, EDGE }, { EDGE, EDGE }
            };
            for (const SDL_FPoint& offset : offsets)
            {
                SDL_FRect halo = area;
                halo.x += offset.x;
                halo.y += offset.y;
                SDL_RenderCopyF(_renderer, image, nullptr, &halo);
            }

            SDL_SetTextureColorMod(image, oldR, oldG, oldB);
            SDL_SetTextureAlphaMod(image, oldA);
        }

        SDL_RenderCopyF(_renderer, image, nullptr, &area);
    }

    void Assets::stretch(Art art, const SDL_FRect& area) const
    {
        if (texture(art)) SDL_RenderCopyF(_renderer, texture(art), nullptr, &area);
    }

    void Assets::region(Art art, const SDL_Rect& source, const SDL_FRect& area) const
    {
        if (texture(art)) SDL_RenderCopyF(_renderer, texture(art), &source, &area);
    }

    void Assets::tint(Art art, SDL_Color color) const
    {
        if (!texture(art)) return;
        SDL_SetTextureColorMod(texture(art), color.r, color.g, color.b);
    }
}
