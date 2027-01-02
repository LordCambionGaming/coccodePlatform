#include "OutlinedTextStyle.h"

#include <SDL_image.h>
#include <algorithm>
#include <utility>

namespace lordcambion
{
    namespace
    {
        constexpr int SOURCE_CORNER = 8;
        constexpr float DESTINATION_CORNER = 16.0f;
        constexpr float TEXT_VERTICAL_RATIO = 11.0f / 36.0f;
    }

    OutlinedTextStyle::OutlinedTextStyle(std::string panelAssetPath)
        : _panelAssetPath(std::move(panelAssetPath))
    {
    }

    OutlinedTextStyle::~OutlinedTextStyle()
    {
        if (_panelTexture)
            SDL_DestroyTexture(_panelTexture);
    }

    bool OutlinedTextStyle::ensurePanelTexture(SDL_Renderer* renderer)
    {
        if (!renderer)
            return false;

        if (_renderer != renderer)
        {
            if (_panelTexture)
                SDL_DestroyTexture(_panelTexture);
            _panelTexture = nullptr;
            _textureLoadAttempted = false;
            _textureWidth = 0;
            _textureHeight = 0;
            _renderer = renderer;
        }

        if (_panelTexture)
            return true;
        if (_textureLoadAttempted)
            return false;

        _textureLoadAttempted = true;
        _panelTexture = IMG_LoadTexture(renderer, _panelAssetPath.c_str());
        if (!_panelTexture)
            return false;

        if (SDL_QueryTexture(_panelTexture, nullptr, nullptr,
                             &_textureWidth, &_textureHeight) != 0 ||
            _textureWidth < SOURCE_CORNER * 3 ||
            _textureHeight < SOURCE_CORNER * 3)
        {
            SDL_DestroyTexture(_panelTexture);
            _panelTexture = nullptr;
            _textureWidth = 0;
            _textureHeight = 0;
            return false;
        }

        return true;
    }

    void OutlinedTextStyle::renderPanel(SDL_Renderer* renderer,
                                        float x, float y,
                                        float width, float height)
    {
        if (ensurePanelTexture(renderer))
        {
            const int sourceX[4] = {
                0, SOURCE_CORNER,
                _textureWidth - SOURCE_CORNER * 2,
                _textureWidth - SOURCE_CORNER
            };
            const int sourceY[4] = {
                0, SOURCE_CORNER,
                _textureHeight - SOURCE_CORNER * 2,
                _textureHeight - SOURCE_CORNER
            };
            const float destinationX[4] = {
                x, x + DESTINATION_CORNER,
                x + width - DESTINATION_CORNER, x + width
            };
            const float destinationY[4] = {
                y, y + DESTINATION_CORNER,
                y + height - DESTINATION_CORNER, y + height
            };

            for (int column = 0; column < 3; ++column)
                for (int row = 0; row < 3; ++row)
                {
                    const SDL_Rect source{
                        sourceX[column], sourceY[row],
                        sourceX[column + 1] - sourceX[column],
                        sourceY[row + 1] - sourceY[row]
                    };
                    const SDL_FRect destination{
                        destinationX[column], destinationY[row],
                        destinationX[column + 1] - destinationX[column],
                        destinationY[row + 1] - destinationY[row]
                    };
                    SDL_RenderCopyF(renderer, _panelTexture, &source, &destination);
                }
            return;
        }

        // Fallback leggibile se l'asset non è disponibile.
        draw::roundedRect(renderer, x, y, width, height, 8.0f,
                          draw::Col{ 24, 24, 28, 230 });
        draw::rectOutline(renderer, x, y, width, height, draw::YELLOW, 3.0f);
    }

    void OutlinedTextStyle::render(SDL_Renderer* renderer,
                                   const std::string& text,
                                   float x, float y, float width, float height,
                                   float textScale, draw::Col textColor,
                                   float textOffsetX, float textOffsetY)
    {
        if (!renderer || text.empty() || width <= 0.0f || height <= 0.0f)
            return;

        renderPanel(renderer, x, y, width, height);
        const float verticalOffset = textOffsetY >= 0.0f
            ? textOffsetY : height * TEXT_VERTICAL_RATIO;
        draw::textCenter(renderer, x + width * 0.5f + textOffsetX,
                         y + verticalOffset, text, textColor, textScale);
    }

    void OutlinedTextStyle::renderCentered(SDL_Renderer* renderer,
                                           const std::string& text,
                                           float centerX, float y,
                                           float minimumWidth, float height,
                                           float textScale, draw::Col textColor)
    {
        if (text.empty())
            return;
        const float contentWidth = draw::textWidth(text, textScale) + 32.0f;
        const float width = std::max(minimumWidth, contentWidth);
        render(renderer, text, centerX - width * 0.5f, y, width, height,
               textScale, textColor);
    }
}
