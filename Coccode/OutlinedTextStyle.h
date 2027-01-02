#pragma once
#include "Draw.h"
#include <string>
namespace lordcambion
{
    // Stile unico per i prompt E e le notifiche dei livelli.
    class OutlinedTextStyle final
    {
    public:
        explicit OutlinedTextStyle(
            std::string promptAssetPath = "assets/art/porcile/etichetta.png");
        ~OutlinedTextStyle();
        OutlinedTextStyle(const OutlinedTextStyle&) = delete;
        OutlinedTextStyle& operator=(const OutlinedTextStyle&) = delete;
        OutlinedTextStyle(OutlinedTextStyle&&) = delete;
        OutlinedTextStyle& operator=(OutlinedTextStyle&&) = delete;

        void renderPrompt(SDL_Renderer* renderer, const std::string& label,
                          float x, float y, float width, float height);
        void renderNotification(SDL_Renderer* renderer, const std::string& message,
                                float centerX, float y);

    private:
        bool ensurePromptTexture(SDL_Renderer* renderer);
        void renderPromptPanel(SDL_Renderer* renderer,
                               float x, float y, float width, float height);
        std::string _promptAssetPath;
        SDL_Renderer* _renderer = nullptr;
        SDL_Texture* _promptTexture = nullptr;
        bool _textureLoadAttempted = false;
        int _textureWidth = 0;
        int _textureHeight = 0;
    };
}
