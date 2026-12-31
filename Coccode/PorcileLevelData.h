#pragma once
#include <array>
#include <string>
#include <vector>
#include "LevelObjectData.h"

// Dati del livello porcile. La struttura verra' progressivamente assorbita
// dal formato universale LevelData quando tutti i livelli saranno migrati.
struct PorcileLevelData
{
    float length = 0.0f;
    float spawnX = 0.0f;
    float spawnFeetY = 0.0f;
    std::vector<std::array<float, 2>> ground;
    std::vector<std::array<float, 3>> ledges;
    std::vector<LevelObjectData> objects;
    std::vector<std::array<float, 2>> penPosts;
    std::vector<std::array<float, 2>> penAnimals;
    LevelTerrainStyle terrainStyle;
    static PorcileLevelData load(const std::string& path);
};
