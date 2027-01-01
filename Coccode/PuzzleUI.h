#pragma once
#include "Draw.h"
#include "LevelObjectData.h"
#include <SDL.h>
#include <map>
#include <string>

// Rendering condiviso della UI degli enigmi. Layout e contenuti restano nei dati JSON.
class PuzzleUI
{
public:
    PuzzleUI() = default;
    ~PuzzleUI();
    PuzzleUI(const PuzzleUI&) = delete;
    PuzzleUI& operator=(const PuzzleUI&) = delete;
    void renderPanel(SDL_Renderer*, const LevelObjectData&);
    void renderButton(SDL_Renderer*, const LevelObjectData&, const std::string& label = {},
                      float opacity = 1.0f);
    void renderText(SDL_Renderer*, const LevelObjectData&, const std::string& value = {});
    void renderTextAt(SDL_Renderer*, const LevelObjectData&, const std::string&, float x, float y);
    void renderTextCentered(SDL_Renderer*, const LevelObjectData&, const std::string& value = {});
    void renderTextCenteredAt(SDL_Renderer*, const LevelObjectData&, const std::string&, float centerX, float y);
private:
    std::map<std::string, SDL_Texture*> _textures;
    SDL_Texture* loadTexture(SDL_Renderer*, const std::string& asset);
    static draw::Col color(const std::string&, draw::Col fallback = draw::CREAM);
};
