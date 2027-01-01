#include "PuzzleUI.h"
#include <SDL_image.h>
#include <cstdlib>
#include <algorithm>

PuzzleUI::~PuzzleUI()
{
    for (auto& entry : _textures)
        if (entry.second) SDL_DestroyTexture(entry.second);
}

draw::Col PuzzleUI::color(const std::string& value, draw::Col fallback)
{
    if (value.empty()) return fallback;
    const char* hex = value.c_str();
    const unsigned long rgb = std::strtoul(value[0] == '#' ? hex + 1 : hex, nullptr, 16);
    return { Uint8((rgb >> 16) & 255), Uint8((rgb >> 8) & 255), Uint8(rgb & 255), 255 };
}

SDL_Texture* PuzzleUI::loadTexture(SDL_Renderer* renderer, const std::string& asset)
{
    if (asset.empty()) return nullptr;
    std::string path;
    if (asset.rfind("assets/", 0) == 0) path = asset;
    else if (asset.rfind("art/", 0) == 0) path = "assets/" + asset + ".png";
    else path = "assets/art/porcile/" + asset + ".png";
    auto it = _textures.find(path);
    if (it != _textures.end()) return it->second;
    SDL_Texture* loaded = IMG_LoadTexture(renderer, path.c_str());
    _textures.emplace(path, loaded);
    return loaded;
}

void PuzzleUI::renderPanel(SDL_Renderer* renderer, const LevelObjectData& object)
{
    SDL_Texture* texture = loadTexture(renderer, object.asset);
    if (!texture)
    {
        draw::Col fill = color(object.color);
        fill.a = static_cast<Uint8>(fill.a * std::clamp(object.opacity, 0.0f, 1.0f));
        if (object.range > 0.0f)
            draw::roundedRect(renderer, object.x, object.y, object.width, object.height,
                              object.range, fill);
        else draw::rect(renderer, object.x, object.y, object.width, object.height, fill);
        return;
    }
    int tw = 0, th = 0;
    if (SDL_QueryTexture(texture, nullptr, nullptr, &tw, &th) != 0 || tw < 24 || th < 24) return;
    constexpr int border = 8;
    const int sx[4] = { 0, border, tw - border, tw };
    const float dx[4] = { object.x, object.x + border, object.x + object.width - border,
                          object.x + object.width };
    const float dy[4] = { object.y, object.y + border, object.y + object.height - border,
                          object.y + object.height };
    Uint8 previousAlpha = 255;
    SDL_GetTextureAlphaMod(texture, &previousAlpha);
    SDL_SetTextureAlphaMod(texture, static_cast<Uint8>(
        previousAlpha * std::clamp(object.opacity, 0.0f, 1.0f)));
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
        {
            const SDL_Rect src{ sx[col], sx[row], sx[col + 1] - sx[col], sx[row + 1] - sx[row] };
            const SDL_FRect dst{ dx[col], dy[row], dx[col + 1] - dx[col], dy[row + 1] - dy[row] };
            SDL_RenderCopyF(renderer, texture, &src, &dst);
        }
    SDL_SetTextureAlphaMod(texture, previousAlpha);
}

void PuzzleUI::renderButton(SDL_Renderer* renderer, const LevelObjectData& object,
                            const std::string&, float opacity)
{
    // Le etichette e lo stile dei comandi sono un contratto condiviso:
    // le scene forniscono solo azione, posizione e stato (es. indice indizio).
    enum class Role { Exit, Reset, Hint, Confirm, ClueTab, HintTab, Unknown };
    Role role = Role::Unknown;
    const std::string& action = object.behavior;
    if (action == "exit" || action == "puzzle-exit") role = Role::Exit;
    else if (action == "clear" || action == "puzzle-reset") role = Role::Reset;
    else if (action == "hint" || action == "puzzle-hint") role = Role::Hint;
    else if (action == "confirm" || action == "puzzle-answer") role = Role::Confirm;
    else if (action == "puzzle-tab-clues") role = Role::ClueTab;
    else if (action == "puzzle-tab-hints") role = Role::HintTab;

    if (role == Role::Unknown) return;

    std::string label;
    switch (role)
    {
    case Role::Exit:    label = "ESCI"; break;
    case Role::Reset:   label = "RESET"; break;
    case Role::Hint:
        label = "SUGGERIMENTO";
        if (object.stateIndex >= 0)
            label += " " + std::to_string(object.stateIndex + 1);
        break;
    case Role::Confirm: label = "CONFERMA"; break;
    case Role::ClueTab: label = "APPUNTI"; break;
    case Role::HintTab: label = "INDIZI"; break;
    default: return;
    }

    // Geometria uniforme: il JSON conserva soltanto la posizione.
    const float buttonWidth = object.width > 0.0f ? object.width : 220.0f;
    const float buttonHeight = object.height > 0.0f ? object.height : 52.0f;
    LevelObjectData style = object;
    style.width = buttonWidth;
    style.height = buttonHeight;
    style.asset = (role == Role::Confirm || role == Role::ClueTab || role == Role::HintTab) &&
                  opacity >= 0.95f ? "bottone_arancio" : "bottone";
    style.color = "#F5DEAA";
    style.color2 = "#402D20";
    style.range = 12.0f;
    style.opacity = std::clamp(opacity, 0.0f, 1.0f);
    style.scale = 1.6f;
    style.offsetY = buttonHeight * 0.5f;

    renderPanel(renderer, style);
    renderTextCenteredAt(renderer, style, label,
                         style.x + buttonWidth * 0.5f,
                         style.y + style.offsetY);
}

void PuzzleUI::renderText(SDL_Renderer* renderer, const LevelObjectData& object,
                          const std::string& value)
{
    renderTextAt(renderer, object, value.empty() ? object.label : value, object.x, object.y);
}

void PuzzleUI::renderTextAt(SDL_Renderer* renderer, const LevelObjectData& object,
                            const std::string& value, float x, float y)
{
    draw::text(renderer, x, y, value, color(object.color),
               object.scale > 0.0f ? object.scale : 2.0f);
}

void PuzzleUI::renderTextCentered(SDL_Renderer* renderer, const LevelObjectData& object,
                                  const std::string& value)
{
    renderTextCenteredAt(renderer, object, value.empty() ? object.label : value,
                         object.x, object.y);
}

void PuzzleUI::renderTextCenteredAt(SDL_Renderer* renderer, const LevelObjectData& object,
                                    const std::string& value, float centerX, float y)
{
    draw::Col textColor = color(object.color2, color(object.color));
    textColor.a = static_cast<Uint8>(textColor.a * std::clamp(object.opacity, 0.0f, 1.0f));
    draw::textCenter(renderer, centerX, y, value, textColor,
                     object.scale > 0.0f ? object.scale : 2.0f);
}
