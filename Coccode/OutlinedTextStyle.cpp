#include "OutlinedTextStyle.h"
#include <SDL_image.h>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace lordcambion
{
    namespace
    {
        constexpr int SOURCE_CORNER = 8;
        constexpr float DESTINATION_CORNER = 16.0f;
        constexpr float PROMPT_TEXT_SCALE = 1.8f;
        constexpr float NOTICE_HEIGHT = 46.0f;
        constexpr float NOTICE_RADIUS = 12.0f;
        constexpr float NOTICE_PADDING = 24.0f;
        constexpr float NOTICE_MAX_WIDTH = 1248.0f;
        constexpr float NOTICE_TEXT_SCALE = 2.0f;
        const draw::Col NOTICE_FILL{ 24, 24, 28, 240 };
        const draw::Col NOTICE_TEXT{ 246, 211, 101, 255 };
        constexpr int GLYPH_ROWS = 7;

        void fillRoundedPanel(SDL_Renderer* renderer, float x, float y,
                              float width, float height, float radius,
                              draw::Col fill)
        {
            constexpr int SEGMENTS = 8;
            constexpr float HALF_PI = 1.57079632679f;
            const SDL_Color color{ fill.r, fill.g, fill.b, fill.a };
            const SDL_FPoint centers[4] = {
                { x + width - radius, y + height - radius },
                { x + radius, y + height - radius },
                { x + radius, y + radius },
                { x + width - radius, y + radius }
            };
            std::vector<SDL_Vertex> vertices;
            vertices.push_back({ { x + width * 0.5f, y + height * 0.5f }, color, {} });
            for (int corner = 0; corner < 4; ++corner)
                for (int step = 0; step <= SEGMENTS; ++step)
                {
                    const float angle = (corner + float(step) / SEGMENTS) * HALF_PI;
                    vertices.push_back({
                        { centers[corner].x + std::cos(angle) * radius,
                          centers[corner].y + std::sin(angle) * radius },
                        color, {} });
                }
            std::vector<int> indices;
            const int outline = int(vertices.size()) - 1;
            for (int i = 0; i < outline; ++i)
            {
                indices.push_back(0);
                indices.push_back(1 + i);
                indices.push_back(1 + (i + 1) % outline);
            }
            SDL_BlendMode previous = SDL_BLENDMODE_NONE;
            SDL_GetRenderDrawBlendMode(renderer, &previous);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_RenderGeometry(renderer, nullptr, vertices.data(), int(vertices.size()),
                               indices.data(), int(indices.size()));
            SDL_SetRenderDrawBlendMode(renderer, previous);
        }

        void textInBox(SDL_Renderer* renderer, const std::string& text,
                       float x, float y, float width, float height,
                       float scale, draw::Col color)
        {
            const float inkWidth = draw::textWidth(text, scale) - scale;
            draw::text(renderer,
                       std::round(x + (width - inkWidth) * 0.5f),
                       std::floor(y + (height - GLYPH_ROWS * scale) * 0.5f),
                       text, color, scale);
        }
    }

    OutlinedTextStyle::OutlinedTextStyle(std::string promptAssetPath)
        : _promptAssetPath(std::move(promptAssetPath))
    {
    }

    OutlinedTextStyle::~OutlinedTextStyle()
    {
        if (_promptTexture)
            SDL_DestroyTexture(_promptTexture);
    }

    bool OutlinedTextStyle::ensurePromptTexture(SDL_Renderer* renderer)
    {
        if (_renderer != renderer)
        {
            if (_promptTexture)
                SDL_DestroyTexture(_promptTexture);
            _promptTexture = nullptr;
            _textureLoadAttempted = false;
            _renderer = renderer;
        }
        if (_promptTexture)
            return true;
        if (_textureLoadAttempted)
            return false;
        _textureLoadAttempted = true;
        _promptTexture = IMG_LoadTexture(renderer, _promptAssetPath.c_str());
        if (!_promptTexture)
            return false;
        if (SDL_QueryTexture(_promptTexture, nullptr, nullptr,
                             &_textureWidth, &_textureHeight) != 0 ||
            _textureWidth < SOURCE_CORNER * 3 ||
            _textureHeight < SOURCE_CORNER * 3)
        {
            SDL_DestroyTexture(_promptTexture);
            _promptTexture = nullptr;
            return false;
        }
        return true;
    }

    void OutlinedTextStyle::renderPromptPanel(SDL_Renderer* renderer,
                                              float x, float y,
                                              float width, float height)
    {
        if (!ensurePromptTexture(renderer))
        {
            fillRoundedPanel(renderer, x, y, width, height, 8.0f, NOTICE_FILL);
            return;
        }
        const int sourceX[4] = {
            0, SOURCE_CORNER, _textureWidth - SOURCE_CORNER, _textureWidth
        };
        const int sourceY[4] = {
            0, SOURCE_CORNER, _textureHeight - SOURCE_CORNER, _textureHeight
        };
        const float destinationX[4] = {
            x, x + DESTINATION_CORNER, x + width - DESTINATION_CORNER, x + width
        };
        const float destinationY[4] = {
            y, y + DESTINATION_CORNER, y + height - DESTINATION_CORNER, y + height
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
                SDL_RenderCopyF(renderer, _promptTexture, &source, &destination);
            }
    }

    void OutlinedTextStyle::renderPrompt(SDL_Renderer* renderer,
                                         const std::string& label,
                                         float x, float y,
                                         float width, float height)
    {
        if (!renderer || label.empty() || width <= 0.0f || height <= 0.0f)
            return;
        x = std::round(x);
        y = std::round(y);
        renderPromptPanel(renderer, x, y, width, height);
        textInBox(renderer, label, x, y, width, height,
                  PROMPT_TEXT_SCALE, draw::YELLOW);
    }

    void OutlinedTextStyle::renderNotification(SDL_Renderer* renderer,
                                               const std::string& message,
                                               float centerX, float y)
    {
        if (!renderer || message.empty())
            return;
        float scale = NOTICE_TEXT_SCALE;
        const float available = NOTICE_MAX_WIDTH - NOTICE_PADDING * 2.0f;
        if (draw::textWidth(message, scale) > available)
            scale = available / draw::textWidth(message, 1.0f);
        const float width = std::ceil(draw::textWidth(message, scale) - scale) +
            NOTICE_PADDING * 2.0f;
        const float x = std::round(centerX - width * 0.5f);
        fillRoundedPanel(renderer, x, y, width, NOTICE_HEIGHT,
                         NOTICE_RADIUS, NOTICE_FILL);
        textInBox(renderer, message, x, y, width, NOTICE_HEIGHT,
                  scale, NOTICE_TEXT);
    }
}
