#pragma once
#include <array>
#include <string>
#include <vector>
#include "LevelObject.h"

struct LevelData
{
    std::string id;
    int width = 0;
    float length = 0.0f;
    int height = 0;
    float tileMeters = 1.0f;
    float spawnX = 0.0f, spawnFeetY = 0.0f;
    float checkpointX = 0.0f, checkpointFeetY = 0.0f;
    std::vector<int> background, decor, scene, front, terrain, collision;
    std::vector<LevelObject> objects;
    std::vector<std::array<float, 2>> ground;
    std::vector<std::array<float, 3>> platforms;
    std::vector<std::array<float, 2>> penPosts, penAnimals;
    std::array<float, 4> penViewport{}; // x, y, width, height dal JSON
    bool hasPenViewport = false;
    std::string penFenceAsset;
    float penFenceSpacing = 32.0f;
    float penFenceThickness = 12.0f;
    float penFenceOffsetY = 6.0f;
    LevelTerrainStyle terrainStyle;

    static LevelData load(const std::string& path);
    static LevelData loadById(const std::string& id);
    void updateObjects(float deltaSeconds);
};
