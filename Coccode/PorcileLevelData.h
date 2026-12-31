#pragma once
#include <array>
#include <string>
#include <vector>

// Definizione serializzabile di un elemento visuale/interattivo del livello.
// x/y sono coordinate mondo; per "art" y rappresenta il punto d'appoggio.
struct LevelObjectData
{
    std::string id;
    std::string type;
    std::string asset;
    std::string animation;
    std::string interaction;
    std::string behavior;
    std::string condition;
    std::string color;
    float interactionX = 0.0f;
    float interactionY = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float scale = 1.0f;
    float rotation = 0.0f;
    float depth = 0.0f;
    float range = 0.0f;
    float phase = 0.0f;
    float speed = 0.0f;
    float parallax = 1.0f;
    int direction = 1;
    int repeatX = 1;
    bool visible = true;
    bool flipX = false;
};

struct LevelTerrainStyle
{
    std::string soil = "terra";
    std::string deepSoil = "terra_fonda";
    std::string base = "strato";
    std::string flatSurfaceA = "art/porcile/erba";
    std::string flatSurfaceB = "art/porcile/erba2";
    std::string slopeSurface = "art/porcile/erba_salita";
    float deepSoilY = 660.0f;
    float soilOffset = 44.0f;
    float baseY = 672.0f;
    float surfaceOffset = 20.0f;
};

// Dati del livello porcile. La struttura verra' progressivamente assorbita
// dal formato universale LevelData quando tutti i livelli saranno migrati.
struct PorcileLevelData
{
    float length = 0.0f;
    float spawnX = 0.0f;
    float spawnFeetY = 0.0f;
    std::vector<std::array<float, 2>> ground;
    std::vector<std::array<float, 3>> ledges;
    std::vector<std::array<float, 2>> spots;
    std::vector<LevelObjectData> objects;
    LevelTerrainStyle terrainStyle;
    static PorcileLevelData load(const std::string& path);
};
