#include "LevelObjectData.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <unordered_set>

namespace
{
    // Posizione dei due punti dopo la CHIAVE. Una stringa uguale usata
    // come valore (es. "type": "interaction") non e' una chiave.
    std::size_t keyColon(const std::string& json, const std::string& key)
    {
        const std::string token = "\"" + key + "\"";
        for (auto pos = json.find(token); pos != std::string::npos;
             pos = json.find(token, pos + 1))
        {
            const auto next = json.find_first_not_of(" \t\r\n", pos + token.size());
            if (next != std::string::npos && json[next] == ':') return next;
        }
        return std::string::npos;
    }

    bool hasKey(const std::string& json, const std::string& key)
    {
        return keyColon(json, key) != std::string::npos;
    }

    std::string readJson(const std::string& path)
    {
        std::ifstream file(path);
        if (!file) throw std::runtime_error("Impossibile aprire il livello JSON: " + path);
        return std::string((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
    }

    std::string fieldTail(const std::string& json, const std::string& key, bool required)
    {
        const auto colon = keyColon(json, key);
        if (colon == std::string::npos)
        {
            if (required) throw std::runtime_error("Level JSON: campo mancante: " + key);
            return {};
        }
        return json.substr(colon + 1);
    }

    float numberField(const std::string& json, const std::string& key, float fallback, bool required)
    {
        const std::string tail = fieldTail(json, key, required);
        if (tail.empty()) return fallback;
        const char* p = tail.c_str();
        while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
        char* end = nullptr;
        const float value = std::strtof(p, &end);
        if (end == p) throw std::runtime_error("Level JSON: numero non valido: " + key);
        return value;
    }

    std::string stringField(const std::string& json, const std::string& key,
                            const std::string& fallback = {})
    {
        const std::string tail = fieldTail(json, key, false);
        if (tail.empty()) return fallback;
        const auto first = tail.find('"');
        if (first == std::string::npos) return fallback;
        const auto last = tail.find('"', first + 1);
        if (last == std::string::npos)
            throw std::runtime_error("Level JSON: stringa non valida: " + key);
        return tail.substr(first + 1, last - first - 1);
    }

    bool boolField(const std::string& json, const std::string& key, bool fallback)
    {
        const std::string tail = fieldTail(json, key, false);
        if (tail.empty()) return fallback;
        const auto p = tail.find_first_not_of(" \t\r\n");
        if (p == std::string::npos) return fallback;
        if (tail.compare(p, 4, "true") == 0) return true;
        if (tail.compare(p, 5, "false") == 0) return false;
        throw std::runtime_error("Level JSON: booleano non valido: " + key);
    }

    std::vector<std::string> objectEntries(const std::string& json)
    {
        const auto key = json.find("\"objects\"");
        if (key == std::string::npos) return {};
        const auto arrayStart = json.find('[', key);
        if (arrayStart == std::string::npos)
            throw std::runtime_error("Level JSON: array objects non valido");

        std::vector<std::string> result;
        int squareDepth = 1;
        int objectDepth = 0;
        bool inString = false;
        bool escaped = false;
        std::size_t objectStart = std::string::npos;

        for (std::size_t i = arrayStart + 1; i < json.size(); ++i)
        {
            const char c = json[i];
            if (inString)
            {
                if (escaped) escaped = false;
                else if (c == '\\') escaped = true;
                else if (c == '"') inString = false;
                continue;
            }
            if (c == '"') { inString = true; continue; }
            if (c == '[') ++squareDepth;
            else if (c == ']')
            {
                if (--squareDepth == 0) break;
            }
            else if (c == '{')
            {
                if (objectDepth++ == 0) objectStart = i;
            }
            else if (c == '}' && objectDepth > 0)
            {
                if (--objectDepth == 0)
                    result.push_back(json.substr(objectStart, i - objectStart + 1));
            }
        }
        if (squareDepth != 0 || objectDepth != 0)
            throw std::runtime_error("Level JSON: objects non chiusi");
        return result;
    }
}

std::vector<LevelObjectData> loadLevelObjects(const std::string& path)
{
    const std::string json = readJson(path);
    std::vector<LevelObjectData> objects;
    std::unordered_set<std::string> objectIds;
    std::unordered_set<int> matchSlotIndices;
    std::unordered_set<int> matchStartIndices;
    std::unordered_set<std::string> matchSolutionIndices;
    for (const std::string& entry : objectEntries(json))
    {
        LevelObjectData object;
        object.id = stringField(entry, "id");
        object.type = stringField(entry, "type");
        object.scope = stringField(entry, "scope", "world");
        object.asset = stringField(entry, "asset");
        object.selectedAsset = stringField(entry, "selectedAsset");
        object.shadowAsset = stringField(entry, "shadowAsset");
        object.animation = stringField(entry, "animation", "idle");
        object.solvedAnimation = stringField(entry, "solvedAnimation");
        object.interaction = stringField(entry, "interaction");
        object.behavior = stringField(entry, "behavior");
        object.condition = stringField(entry, "condition");
        object.label = stringField(entry, "label");
        object.dialogueTitle = stringField(entry, "dialogueTitle");
        object.dialogueLine1 = stringField(entry, "dialogueLine1");
        object.dialogueLine2 = stringField(entry, "dialogueLine2");
        object.dialogueLine3 = stringField(entry, "dialogueLine3");
        object.dialogueAltLine1 = stringField(entry, "dialogueAltLine1");
        object.dialogueAltLine2 = stringField(entry, "dialogueAltLine2");
        object.dialogueAltLine3 = stringField(entry, "dialogueAltLine3");
        object.dialogueFoundLine1 = stringField(entry, "dialogueFoundLine1");
        object.dialogueFoundLine2 = stringField(entry, "dialogueFoundLine2");
        object.dialogueKeyLine2 = stringField(entry, "dialogueKeyLine2");
        object.dialogueOpenLine1 = stringField(entry, "dialogueOpenLine1");
        object.dialogueOpenLine2 = stringField(entry, "dialogueOpenLine2");
        object.dialogueNightLine1 = stringField(entry, "dialogueNightLine1");
        object.dialogueNightAltLine1 = stringField(entry, "dialogueNightAltLine1");
        object.dialogueHumanLine1 = stringField(entry, "dialogueHumanLine1");
        object.dialogueHumanLine2 = stringField(entry, "dialogueHumanLine2");
        object.dialogueExitLine = stringField(entry, "dialogueExitLine");
        object.promptLabel = stringField(entry, "promptLabel");
        object.clueLine1 = stringField(entry, "clueLine1");
        object.clueLine2 = stringField(entry, "clueLine2");
        object.parent = stringField(entry, "parent");
        object.color = stringField(entry, "color");
        object.color2 = stringField(entry, "color2");
        object.color3 = stringField(entry, "color3");
        object.borderColor = stringField(entry, "borderColor");
        object.innerColor = stringField(entry, "innerColor");
        object.shadowColor = stringField(entry, "shadowColor");
        object.shadowOpacity = numberField(entry, "shadowOpacity", 0.0f, false);
        object.innerOpacity = numberField(entry, "innerOpacity", 0.0f, false);
        object.destinationType = stringField(entry, "destinationType");
        object.destinationId = stringField(entry, "destinationId");
        const bool positionOptional = object.type == "dialogue" ||
            object.type == "camera" || object.type == "fog-gradient" ||
            object.type == "fog-layer" || object.type == "effect" ||
            object.type == "starfield" || object.type == "sky" ||
            object.type == "ui-message" || object.type == "match-slot" || object.type == "match-start" || object.type == "match-solution" || object.type == "exit" ||
            (object.type == "rect" && object.scope == "world_path_config");
        object.x = numberField(entry, "x", 0.0f, !positionOptional);
        object.y = numberField(entry, "y", 0.0f, !positionOptional);
        object.interactionX = numberField(entry, "interactionX", object.x, false);
        object.offsetX = numberField(entry, "offsetX", 0.0f, false);
        object.offsetY = numberField(entry, "offsetY", 0.0f, false);
        object.selectedOffsetY = numberField(entry, "selectedOffsetY", 0.0f, false);
        object.interactionY = numberField(entry, "interactionY", object.y, false);
        object.interactionOffsetY = numberField(entry, "interactionOffsetY", 0.0f, false);
        object.triggerWidth = numberField(entry, "triggerWidth", 0.0f, false);
        object.triggerOffsetY = numberField(entry, "triggerOffsetY", 0.0f, false);
        object.exitOffsetY = numberField(entry, "exitOffsetY", 0.0f, false);
        object.trackHeight = numberField(entry, "trackHeight", 0.0f, false);
        object.trackOffsetY = numberField(entry, "trackOffsetY", 0.0f, false);
        object.zoomMin = numberField(entry, "zoomMin", 0.0f, false);
        object.zoomMax = numberField(entry, "zoomMax", 0.0f, false);
        object.zoomStep = numberField(entry, "zoomStep", 0.0f, false);
        object.interactionRange = numberField(entry, "interactionRange", 70.0f, false);
        object.interactionVerticalRange = numberField(entry, "interactionVerticalRange", 40.0f, false);
        object.width = numberField(entry, "width", 0.0f, false);
        object.height = numberField(entry, "height", 0.0f, false);
        object.x1 = numberField(entry, "x1", 0.0f, false);
        object.y1 = numberField(entry, "y1", 0.0f, false);
        object.x2 = numberField(entry, "x2", 0.0f, false);
        object.y2 = numberField(entry, "y2", 0.0f, false);
        object.promptHeight = numberField(entry, "promptHeight", 0.0f, false);
        object.scale = numberField(entry, "scale", 1.0f, false);
        object.opacity = numberField(entry, "opacity", 1.0f, false);
        object.shadowSize = numberField(entry, "shadowSize", 0.0f, false);
        object.shadowWidth = numberField(entry, "shadowWidth", 0.56f, false);
        object.shadowHeight = numberField(entry, "shadowHeight", 0.14f, false);
        object.shadowOffsetX = numberField(entry, "shadowOffsetX", -0.28f, false);
        object.shadowOffsetY = numberField(entry, "shadowOffsetY", -0.07f, false);
        object.targetX = numberField(entry, "targetX", 0.0f, false);
        object.targetY = numberField(entry, "targetY", 0.0f, false);
        object.patrolX = numberField(entry, "patrolX", 0.0f, false);
        object.patrolY = numberField(entry, "patrolY", 0.0f, false);
        object.pauseDuration = numberField(entry, "pauseDuration", 0.0f, false);
        object.pauseInitial = numberField(entry, "pauseInitial", 0.0f, false);
        object.barkRange = numberField(entry, "barkRange", 0.0f, false);
        object.barkReleaseRange = numberField(entry, "barkReleaseRange", 0.0f, false);
        object.followStartRange = numberField(entry, "followStartRange", 0.0f, false);
        object.followStopRange = numberField(entry, "followStopRange", 0.0f, false);
        object.stopDistance = numberField(entry, "stopDistance", 0.0f, false);
        object.directionDeadzone = numberField(entry, "directionDeadzone", 0.0f, false);
        object.exitOffsetX = numberField(entry, "exitOffsetX", 0.0f, false);
        object.exitWidth = numberField(entry, "exitWidth", 0.0f, false);
        object.exitY = numberField(entry, "exitY", 0.0f, false);
        object.exitNightY = numberField(entry, "exitNightY", 0.0f, false);
        object.rangeY = numberField(entry, "rangeY", 0.0f, false);
        object.speedY = numberField(entry, "speedY", 0.0f, false);
        object.promptOffsetY = numberField(entry, "promptOffsetY", 0.0f, false);
        object.feetOffset = numberField(entry, "feetOffset", 0.0f, false);
        object.tileSize = numberField(entry, "tileSize", 0.0f, false);
        object.startY = numberField(entry, "startY", 0.0f, false);
        object.endY = numberField(entry, "endY", 0.0f, false);
        object.peakY = numberField(entry, "peakY", 0.0f, false);
        object.sigmaTop = numberField(entry, "sigmaTop", 0.0f, false);
        object.sigmaBottom = numberField(entry, "sigmaBottom", 0.0f, false);
        object.bankStartY = numberField(entry, "bankStartY", 0.0f, false);
        object.bankCenterY = numberField(entry, "bankCenterY", 0.0f, false);
        object.bankSigma = numberField(entry, "bankSigma", 0.0f, false);
        object.bankOpacity = numberField(entry, "bankOpacity", 0.0f, false);
        object.breath = numberField(entry, "breath", 0.0f, false);
        object.thickness = numberField(entry, "thickness", 0.0f, false);
        object.rotation = numberField(entry, "rotation", 0.0f, false);
        object.depth = numberField(entry, "depth", 0.0f, false);
        object.range = numberField(entry, "range", 0.0f, false);
        object.phase = numberField(entry, "phase", 0.0f, false);
        object.speed = numberField(entry, "speed", 0.0f, false);
        object.parallax = numberField(entry, "parallax", 1.0f, false);
        object.spacing = numberField(entry, "spacing", 0.0f, false);
        object.direction = static_cast<int>(numberField(entry, "direction", 1.0f, false));
        object.requiredHints = static_cast<int>(numberField(entry, "requiredHints", 0.0f, false));
        object.stateIndex = static_cast<int>(numberField(entry, "stateIndex", -1.0f, false));
        object.frameSize = static_cast<int>(numberField(entry, "frameSize", 0.0f, false));
        object.frameHeight = static_cast<int>(numberField(entry, "frameHeight", 0.0f, false));
        object.frameCount = static_cast<int>(numberField(entry, "frameCount", 0.0f, false));
        object.frameRate = numberField(entry, "frameRate", 0.0f, false);
        object.frameRateAlt = numberField(entry, "frameRateAlt", 0.0f, false);
        object.endTime = numberField(entry, "endTime", 0.0f, false);
        object.repeatX = static_cast<int>(numberField(entry, "repeatX", 1.0f, false));
        object.visible = boolField(entry, "visible", true);
        object.flipX = boolField(entry, "flipX", false);

        const bool assetOptional = object.type == "interaction" ||
            object.type == "rect" || object.type == "water" ||
            object.type == "bridge" || object.type == "bridge-support" || object.type == "gradient" ||
            object.type == "hotspot" || object.type == "pickup" ||
            object.type == "anchor" || object.type == "collision-box" ||
            object.type == "viewport" || object.type == "light" || object.type == "ui-button" || object.type == "ui-text" || object.type == "ui-panel" || object.type == "ui-message" || object.type == "ui-sprite" || object.type == "ui-icon" || object.type == "ui-line" || object.type == "dialogue" || object.type == "ui-prompt" || object.type == "path-point" || object.type == "waypoint" || object.type == "camera" || object.type == "fog-gradient" || object.type == "effect" || object.type == "starfield" || object.type == "match-slot" || object.type == "match-start" || object.type == "match-solution" || object.type == "exit";
        if (object.id.empty() || object.type.empty() ||
            (object.asset.empty() && !assetOptional))
            throw std::runtime_error("Level JSON: ogni oggetto richiede id, type e asset");
        if (!objectIds.insert(object.id).second)
            throw std::runtime_error("Level JSON: id oggetto duplicato: " + object.id);
        if (object.type == "match-slot" &&
            (object.stateIndex < 0 || !hasKey(entry, "x1") || !hasKey(entry, "y1") ||
             !hasKey(entry, "x2") || !hasKey(entry, "y2")))
            throw std::runtime_error("Level JSON: segmento match-slot incompleto: " + object.id);
        if (object.type == "match-slot" && !matchSlotIndices.insert(object.stateIndex).second)
            throw std::runtime_error("Level JSON: stateIndex duplicato tra match-slot");
        if ((object.type == "match-start" || object.type == "match-solution") &&
            (object.stateIndex < 0 || object.stateIndex >= 4 ||
             object.targetX < 0.0f || std::floor(object.targetX) != object.targetX))
            throw std::runtime_error("Level JSON: configurazione match puzzle non valida: " + object.id);
        if (object.type == "match-solution" &&
            object.condition != "solution-a" && object.condition != "solution-b")
            throw std::runtime_error("Level JSON: tipo di soluzione match non valido: " + object.id);
        if (object.type == "match-solution" &&
            !matchSolutionIndices.insert(object.condition + ":" + std::to_string(object.stateIndex)).second)
            throw std::runtime_error("Level JSON: indice soluzione match duplicato: " + object.id);
        if (object.type == "match-start" && !matchStartIndices.insert(object.stateIndex).second)
            throw std::runtime_error("Level JSON: stateIndex duplicato tra match-start");
        if (object.scale <= 0.0f)
            throw std::runtime_error("Level JSON: scala non valida per " + object.id);
        if (!positionOptional && object.width < 0.0f)
            throw std::runtime_error("Level JSON: larghezza non valida per " + object.id);
        if (object.opacity < 0.0f || object.opacity > 1.0f)
            throw std::runtime_error("Level JSON: opacita' non valida per " + object.id);
        auto requireSize = [&](const char* type) {
            if (object.width <= 0.0f || object.height <= 0.0f)
                throw std::runtime_error(std::string("Level JSON: dimensioni mancanti per ") +
                                         type + ": " + object.id);
        };
        if (object.type == "animal" && object.width <= 0.0f)
            throw std::runtime_error("Level JSON: larghezza mancante per animal: " + object.id);
        if (object.type == "image" || object.type == "platform" ||
            object.type == "tile-strip" || object.type == "parallax-layer" ||
            object.type == "fog-layer")
            requireSize(object.type.c_str());
        if (object.type == "bird" &&
            (object.scope == "sky" || object.behavior == "porcile-flight"))
        {
            requireSize("bird");
            if (object.range <= 0.0f || object.frameRate <= 0.0f || object.frameCount <= 0)
                throw std::runtime_error("Level JSON: animazione bird incompleta: " + object.id);
        }
        if (object.type == "starfield" &&
            (object.width <= 0.0f || object.height <= 0.0f || object.frameCount <= 0 ||
             object.speed <= 0.0f || object.range <= 0.0f || object.speedY <= 0.0f))
            throw std::runtime_error("Level JSON: configurazione starfield incompleta: " + object.id);
        if (object.type == "tile-grid" && object.tileSize <= 0.0f)
            throw std::runtime_error("Level JSON: tileSize mancante per " + object.id);
        if (object.type == "fence" &&
            (object.asset.empty() || object.spacing <= 0.0f || object.thickness <= 0.0f))
            throw std::runtime_error("Level JSON: configurazione fence incompleta: " + object.id);
        objects.push_back(std::move(object));
    }
    return objects;
}

LevelTerrainStyle loadLevelTerrainStyle(const std::string& path)
{
    const std::string json = readJson(path);
    LevelTerrainStyle style;
    if (json.find("\"terrainStyle\"") == std::string::npos)
        return style;
    const std::string tail = fieldTail(json, "terrainStyle", true);
    style.soil = stringField(tail, "soil", style.soil);
    style.deepSoil = stringField(tail, "deepSoil", style.deepSoil);
    style.base = stringField(tail, "base", style.base);
    style.flatSurfaceA = stringField(tail, "flatSurfaceA", style.flatSurfaceA);
    style.flatSurfaceB = stringField(tail, "flatSurfaceB", style.flatSurfaceB);
    style.slopeSurface = stringField(tail, "slopeSurface", style.slopeSurface);
    style.groundColor = stringField(tail, "groundColor", style.groundColor);
    style.groundBandColor = stringField(tail, "groundBandColor", style.groundBandColor);
    style.grassColor = stringField(tail, "grassColor", style.grassColor);
    style.grassHighlightColor = stringField(tail, "grassHighlightColor", style.grassHighlightColor);
    style.outlineColor = stringField(tail, "outlineColor", style.outlineColor);
    style.deepSoilY = numberField(tail, "deepSoilY", style.deepSoilY, false);
    style.soilOffset = numberField(tail, "soilOffset", style.soilOffset, false);
    style.baseY = numberField(tail, "baseY", style.baseY, false);
    style.surfaceOffset = numberField(tail, "surfaceOffset", style.surfaceOffset, false);
    style.tileSize = numberField(tail, "tileSize", style.tileSize, false);
    style.dripCellScale = numberField(tail, "dripCellScale", style.dripCellScale, false);
    style.dripMin = numberField(tail, "dripMin", style.dripMin, false);
    style.dripRange = numberField(tail, "dripRange", style.dripRange, false);
    style.dripWidth = numberField(tail, "dripWidth", style.dripWidth, false);
    style.grassBaseHeight = numberField(tail, "grassBaseHeight", style.grassBaseHeight, false);
    style.grassGapStart = numberField(tail, "grassGapStart", style.grassGapStart, false);
    style.grassGapEnd = numberField(tail, "grassGapEnd", style.grassGapEnd, false);
    style.bandBase = numberField(tail, "bandBase", style.bandBase, false);
    style.bandAmplitude = numberField(tail, "bandAmplitude", style.bandAmplitude, false);
    style.bandFrequency = numberField(tail, "bandFrequency", style.bandFrequency, false);
    style.bandThickness = numberField(tail, "bandThickness", style.bandThickness, false);
    style.wellSlopeStart = numberField(tail, "wellSlopeStart", style.wellSlopeStart, false);
    style.wellSlopeEnd = numberField(tail, "wellSlopeEnd", style.wellSlopeEnd, false);
    style.wellSlopeSurface = stringField(tail, "wellSlopeSurface", style.wellSlopeSurface);
    style.waterWheelGroundStart = numberField(tail, "waterWheelGroundStart", style.waterWheelGroundStart, false);
    style.waterWheelGroundEnd = numberField(tail, "waterWheelGroundEnd", style.waterWheelGroundEnd, false);
    style.waterWheelGroundSurface = stringField(tail, "waterWheelGroundSurface", style.waterWheelGroundSurface);
    if (style.tileSize <= 0.0f)
        throw std::runtime_error("Level JSON: tileSize del terreno non valido");
    return style;
}
