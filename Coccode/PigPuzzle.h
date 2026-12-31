#pragma once
#include <array>
#include <cmath>
#include <utility>

// "Dividi il porcile": tre staccionate dritte, da paletto a paletto.
// Solo logica, senza SDL. Coordinate dentro il recinto 620x620.
namespace pig_puzzle
{
    constexpr float SIZE = 620.0f, CLEARANCE = 34.0f;
    constexpr int POSTS = 20, PIGS = 7, ANIMALS = 10;
    // 0..6 maiali, 7 rana, 8 pecora, 9 coniglio.
    constexpr float POS[ANIMALS][2] = {
        { 95, 396 }, { 538, 327 }, { 421, 71 }, { 381, 380 }, { 106, 242 },
        { 536, 542 }, { 249, 537 }, { 269, 154 }, { 412, 544 }, { 496, 127 } };
    constexpr int BOW = 4, MUD = 6, HAT = 2;           // maiali riconoscibili
    constexpr int BUDDY[3] = { BOW, MUD, HAT };        // di rana, pecora, coniglio

    enum Result { OK, MISSING_FENCE, PIGS_TOGETHER, FROG_WRONG, SHEEP_WRONG, RABBIT_WRONG };
    using Fence = std::pair<int, int>;

    // 5 paletti per lato: alto, destra, basso, sinistra.
    inline std::array<float, 2> post(int i)
    {
        const float t = (i % 5 + 1) * SIZE / 6.0f;
        switch (i / 5)
        {
        case 0: return { t, 0 };
        case 1: return { SIZE, t };
        case 2: return { t, SIZE };
        default: return { 0, t };
        }
    }

    inline float side(Fence f, float x, float y)
    {
        const auto a = post(f.first), b = post(f.second);
        const float dx = b[0] - a[0], dy = b[1] - a[1];
        return ((x - a[0]) * dy - (y - a[1]) * dx) / std::hypot(dx, dy);
    }

    // Lati diversi e nessun animale sotto la staccionata.
    inline bool allowed(Fence f)
    {
        if (f.first / 5 == f.second / 5) return false;
        for (const auto& p : POS)
            if (std::fabs(side(f, p[0], p[1])) < CLEARANCE) return false;
        return true;
    }

    // Due animali stanno insieme se sono dalla stessa parte di tutte.
    inline Result check(const Fence* f, int count)
    {
        if (count < 3) return MISSING_FENCE;
        int zone[ANIMALS] = {};
        for (int i = 0; i < ANIMALS; i++)
            for (int j = 0; j < 3; j++)
                zone[i] |= int(side(f[j], POS[i][0], POS[i][1]) > 0) << j;
        for (int i = 0; i < PIGS; i++)
            for (int k = i + 1; k < PIGS; k++)
                if (zone[i] == zone[k]) return PIGS_TOGETHER;
        for (int i = 0; i < 3; i++)
            if (zone[PIGS + i] != zone[BUDDY[i]]) return Result(FROG_WRONG + i);
        return OK;
    }
}
