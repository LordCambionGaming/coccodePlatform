#pragma once
#include <string>
#include <vector>
#include "LevelObjectData.h"

struct LevelData
{
    int width = 0;
    int height = 0;
    float tileMeters = 1.0f;
    float spawnX = 0.0f, spawnFeetY = 0.0f;
    float checkpointX = 0.0f, checkpointFeetY = 0.0f;
    float eggX = 0.0f, eggY = 0.0f;
    std::vector<int> background, decor, scene, front, terrain, collision;
    std::vector<LevelObjectData> objects;
    LevelTerrainStyle terrainStyle;

    static LevelData load(const std::string& path);
};
