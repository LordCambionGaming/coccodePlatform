#pragma once

#include "Draw.h"
#include <string>

namespace lordcambion
{
    // Stile condiviso per prompt d'interazione e notifiche brevi:
    // pannello "etichetta" del Porcile, ridimensionato con nove sezioni.
    class OutlinedTextStyle final
    {
    public:
        explicit OutlinedTextStyle(
            std::string panelAssetPath = "assets/art/porcile/etichetta.png");
        ~OutlinedTextStyle();

        OutlinedTextStyle(const OutlinedTextStyle&) = delete;
        OutlinedTextStyle& operator=(const OutlinedTextStyle&) = delete;
        OutlinedTextStyle(OutlinedTextStyle&&) = delete;
        OutlinedTextStyle& operator=(OutlinedTextStyle&&) = delete;

        void render(SDL_Renderer* renderer, const std::string& text,
                    float x, float y, float width, float height,
                    float textScale = 1.8f,
                    draw::Col textColor = draw::YELLOW,
                    float textOffsetX = 0.0f,
                    float textOffsetY = -1.0f);

        void renderCentered(SDL_Renderer* renderer, const std::string& text,
                            float centerX, float y,
                            float minimumWidth, float height,
                            float textScale = 2.0f,
                            draw::Col textColor = draw::YELLOW);

    private:
        bool ensurePanelTexture(SDL_Renderer* renderer);
        void renderPanel(SDL_Renderer* renderer,
                         float x, float y, float width, float height);

        std::string _panelAssetPath;
        SDL_Renderer* _renderer = nullptr;
        SDL_Texture* _panelTexture = nullptr;
        bool _textureLoadAttempted = false;
        int _textureWidth = 0;
        int _textureHeight = 0;
    };
}
