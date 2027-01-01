#include "GameHUD.h"
#include "Draw.h"
#include <algorithm>
#include <string>

namespace game_hud
{
    void render(SDL_Renderer* r, int eggs, int feathers, int points,
                const std::string& objective)
    {
        if (!r) return;
        using namespace draw;
        const Col panel{ 35, 39, 48, 225 };
        const Col outline{ 245, 220, 166, 230 };
        const Col cream{ 255, 246, 220, 255 };
        const Col muted{ 194, 190, 174, 255 };
        roundedRect(r, 238, 14, 804, 70, 13, panel);
        rectOutline(r, 238, 14, 804, 70, outline, 2);
        const float xs[] = { 260.0f, 390.0f, 520.0f };
        const char* labels[] = { "UOVA", "PIUME", "PUNTI" };
        const int values[] = { std::max(0, eggs), std::max(0, feathers), std::max(0, points) };
        const Col accents[] = { Col{255,213,92,255}, Col{238,238,224,255}, Col{126,211,100,255} };
        for (int i = 0; i < 3; ++i)
        {
            circle(r, xs[i] + 8.0f, 38.0f, 7.0f, accents[i]);
            text(r, xs[i] + 22.0f, 27.0f, labels[i], muted, 1.0f);
            text(r, xs[i] + 22.0f, 46.0f, std::to_string(values[i]), cream, 1.5f);
        }
        line(r, 650, 25, 650, 73, Col{255,255,255,65}, 1.0f);
        text(r, 674, 24, "OBIETTIVO", muted, 1.0f);
        text(r, 674, 45, objective.empty() ? "—" : objective, cream, 1.0f);
    }
}
