#pragma once

#include <string>
#include <vector>

// Definizione universale di un elemento configurabile di una scena.
struct LevelObjectData
{
    std::string id;
    std::string type;
    std::string scope = "world";
    std::string asset;
    std::string selectedAsset;
    std::string shadowAsset;
    std::string animation;
    std::string solvedAnimation;
    std::string interaction;
    std::string behavior;
    std::string condition;
    std::string label;
    std::string dialogueTitle, dialogueLine1, dialogueLine2, dialogueLine3;
    std::string dialogueAltLine1, dialogueAltLine2, dialogueAltLine3;
    std::string dialogueFoundLine1, dialogueFoundLine2;
    std::string dialogueKeyLine2, dialogueOpenLine1, dialogueOpenLine2;
    std::string dialogueNightLine1, dialogueNightAltLine1;
    std::string dialogueHumanLine1, dialogueHumanLine2;
    std::string dialogueExitLine;
    std::string promptLabel;
    std::string clueLine1, clueLine2;
    std::string parent;
    std::string color;
    std::string color2;
    std::string color3;
    std::string borderColor, innerColor, shadowColor;
    std::string destinationType, destinationId;
    float x = 0.0f;
    float y = 0.0f;
    float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
    float interactionX = 0.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float selectedOffsetY = 0.0f;
    float interactionY = 0.0f;
    float interactionOffsetY = 0.0f;
    float triggerWidth = 0.0f, triggerOffsetY = 0.0f, exitOffsetY = 0.0f;
    float trackHeight = 0.0f, trackOffsetY = 0.0f;
    float zoomMin = 0.0f, zoomMax = 0.0f, zoomStep = 0.0f;
    float interactionRange = 0.0f;
    float interactionVerticalRange = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float promptHeight = 0.0f;
    float scale = 1.0f;
    float opacity = 1.0f;
    float shadowOpacity = 0.0f, innerOpacity = 0.0f;
    float shadowSize = 0.0f;
    float shadowWidth = 0.56f, shadowHeight = 0.14f;
    float shadowOffsetX = -0.28f, shadowOffsetY = -0.07f;
    float targetX = 0.0f, targetY = 0.0f;
    float patrolX = 0.0f, patrolY = 0.0f;
    float pauseDuration = 0.0f, pauseInitial = 0.0f;
    float barkRange = 0.0f, barkReleaseRange = 0.0f;
    float followStartRange = 0.0f, followStopRange = 0.0f;
    float stopDistance = 0.0f, directionDeadzone = 0.0f;
    float exitOffsetX = 0.0f, exitWidth = 0.0f, exitY = 0.0f, exitNightY = 0.0f;
    float rangeY = 0.0f, speedY = 0.0f;
    float promptOffsetY = 0.0f;
    float feetOffset = 0.0f;
    float tileSize = 0.0f;
    float startY = 0.0f, endY = 0.0f, peakY = 0.0f;
    float sigmaTop = 0.0f, sigmaBottom = 0.0f;
    float bankStartY = 0.0f, bankCenterY = 0.0f, bankSigma = 0.0f, bankOpacity = 0.0f;
    float breath = 0.0f;
    float thickness = 0.0f;
    float rotation = 0.0f;
    float depth = 0.0f;
    float range = 0.0f;
    float phase = 0.0f;
    float speed = 0.0f;
    float parallax = 1.0f;
    float spacing = 0.0f;
    int direction = 1;
    int requiredHints = 0;
    int stateIndex = -1;
    int frameSize = 0, frameHeight = 0, frameCount = 0;
    float frameRate = 0.0f, frameRateAlt = 0.0f, endTime = 0.0f;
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
    std::string groundColor = "#D69A5C";
    std::string groundBandColor = "#B07048";
    std::string grassColor = "#7ED321";
    std::string grassHighlightColor = "#B8F046";
    std::string outlineColor = "#18120E";
    float deepSoilY = 660.0f;
    float soilOffset = 44.0f;
    float baseY = 672.0f;
    float surfaceOffset = 20.0f;
    float tileSize = 32.0f;
    float dripCellScale = 0.55f;
    float dripMin = 6.0f;
    float dripRange = 20.0f;
    float dripWidth = 0.7f;
    float grassBaseHeight = 16.0f;
    float grassGapStart = 20.0f;
    float grassGapEnd = 24.5f;
    float bandBase = 0.15f;
    float bandAmplitude = 0.18f;
    float bandFrequency = 1.7f;
    float bandThickness = 4.0f;
    // Local surface overrides for the mill level, expressed in world metres.
    float wellSlopeStart = 16.5f;
    float wellSlopeEnd = 17.0f;
    std::string wellSlopeSurface = "art/porcile/erba";
    float waterWheelGroundStart = 20.0f;
    float waterWheelGroundEnd = 24.5f;
    std::string waterWheelGroundSurface = "art/porcile/terra";
};

// Carica il catalogo comune di istanze e lo stile del terreno dal JSON.
// Se "objects" o "terrainStyle" non esistono restituisce valori vuoti/default.
std::vector<LevelObjectData> loadLevelObjects(const std::string& path);
LevelTerrainStyle loadLevelTerrainStyle(const std::string& path);
