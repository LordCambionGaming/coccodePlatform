#pragma once
#include <array>
#include <string>
#include <vector>

// Geometria e punti di interazione del livello porcile.
struct PorcileLevelData
{
    float length = 0.0f;
    float spawnX = 0.0f;
    float spawnFeetY = 0.0f;
    std::vector<std::array<float, 2>> ground;
    std::vector<std::array<float, 3>> ledges;
    std::vector<std::array<float, 2>> spots;
    static PorcileLevelData load(const std::string& path);
};
