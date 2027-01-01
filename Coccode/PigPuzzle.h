#pragma once
#include <array>
#include <cmath>
#include <utility>
#include <vector>

// Regole dell'enigma. Coordinate e istanze di animali/paletti
// vengono fornite dal JSON del livello.
namespace pig_puzzle
{
    constexpr float SIZE = 620.0f, CLEARANCE = 34.0f;
    constexpr int POSTS = 20, PIGS = 7, ANIMALS = 10;
    constexpr int BOW = 4, MUD = 6, HAT = 2;
    constexpr int BUDDY[3] = { BOW, MUD, HAT };

    enum Result { OK, MISSING_FENCE, PIGS_TOGETHER, FROG_WRONG, SHEEP_WRONG, RABBIT_WRONG };
    using Fence = std::pair<int, int>;
    using Point = std::array<float, 2>;
    using Points = std::vector<Point>;

    inline float side(Fence f, float x, float y, const Points& posts)
    {
        if (f.first < 0 || f.second < 0 ||
            f.first >= static_cast<int>(posts.size()) ||
            f.second >= static_cast<int>(posts.size()))
            return 0.0f;
        const auto& a = posts[f.first];
        const auto& b = posts[f.second];
        const float dx = b[0] - a[0], dy = b[1] - a[1];
        return ((x - a[0]) * dy - (y - a[1]) * dx) / std::hypot(dx, dy);
    }

    inline bool allowed(Fence f, const Points& animals, const Points& posts)
    {
        if (f.first / 5 == f.second / 5 ||
            f.first < 0 || f.second < 0 ||
            f.first >= static_cast<int>(posts.size()) ||
            f.second >= static_cast<int>(posts.size()))
            return false;
        for (const auto& p : animals)
            if (std::fabs(side(f, p[0], p[1], posts)) < CLEARANCE) return false;
        return true;
    }

    inline Result check(const Fence* fences, int count,
                        const Points& animals, const Points& posts)
    {
        if (count < 3 || animals.size() < ANIMALS || posts.size() < POSTS)
            return MISSING_FENCE;
        int zone[ANIMALS] = {};
        for (int i = 0; i < ANIMALS; i++)
            for (int j = 0; j < 3; j++)
                zone[i] |= int(side(fences[j], animals[i][0], animals[i][1], posts) > 0) << j;
        for (int i = 0; i < PIGS; i++)
            for (int k = i + 1; k < PIGS; k++)
                if (zone[i] == zone[k]) return PIGS_TOGETHER;
        for (int i = 0; i < 3; i++)
            if (zone[PIGS + i] != zone[BUDDY[i]]) return Result(FROG_WRONG + i);
        return OK;
    }
}
