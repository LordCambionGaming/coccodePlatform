#include "PorcileLevelData.h"
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace
{
    std::string fieldTail(const std::string& json, const std::string& key)
    {
        const std::string token = "\"" + key + "\"";
        const auto pos = json.find(token);
        if (pos == std::string::npos) throw std::runtime_error("Porcile JSON: campo mancante: " + key);
        const auto colon = json.find(':', pos + token.size());
        if (colon == std::string::npos) throw std::runtime_error("Porcile JSON: campo non valido: " + key);
        return json.substr(colon + 1);
    }
    float number(const std::string& json, const std::string& key)
    {
        const std::string tail = fieldTail(json, key);
        const char* p = tail.c_str();
        while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
        char* end = nullptr;
        const float result = std::strtof(p, &end);
        if (end == p) throw std::runtime_error("Porcile JSON: numero non valido: " + key);
        return result;
    }
    std::string stringValue(const std::string& json, const std::string& key,
                            const std::string& fallback = {})
    {
        if (json.find("\"" + key + "\"") == std::string::npos) return fallback;
        const std::string tail = fieldTail(json, key);
        const auto first = tail.find('"');
        if (first == std::string::npos) return fallback;
        const auto last = tail.find('"', first + 1);
        if (last == std::string::npos) throw std::runtime_error("Porcile JSON: stringa non valida: " + key);
        return tail.substr(first + 1, last - first - 1);
    }
    float optionalNumber(const std::string& json, const std::string& key, float fallback)
    {
        if (json.find("\"" + key + "\"") == std::string::npos) return fallback;
        return number(json, key);
    }
    bool optionalBool(const std::string& json, const std::string& key, bool fallback)
    {
        if (json.find("\"" + key + "\"") == std::string::npos) return fallback;
        const std::string tail = fieldTail(json, key);
        const auto p = tail.find_first_not_of(" \t\r\n");
        if (p == std::string::npos) return fallback;
        if (tail.compare(p, 4, "true") == 0) return true;
        if (tail.compare(p, 5, "false") == 0) return false;
        throw std::runtime_error("Porcile JSON: booleano non valido: " + key);
    }
    template<std::size_t N>
    std::vector<std::array<float, N>> tuples(const std::string& json, const std::string& key)
    {
        const std::string tail = fieldTail(json, key);
        const auto start = tail.find('[');
        if (start == std::string::npos) throw std::runtime_error("Porcile JSON: array mancante: " + key);
        const char* p = tail.c_str() + start;
        int depth = 0;
        std::vector<float> values;
        for (; *p; ++p)
        {
            if (*p == '[') { ++depth; continue; }
            if (*p == ']') { if (--depth == 0) break; continue; }
            if (*p == '-' || (*p >= '0' && *p <= '9'))
            {
                char* end = nullptr;
                const float v = std::strtof(p, &end);
                if (end == p) throw std::runtime_error("Porcile JSON: valore non valido: " + key);
                values.push_back(v);
                p = end - 1;
            }
        }
        if (depth != 0 || values.empty() || values.size() % N != 0)
            throw std::runtime_error("Porcile JSON: dimensioni array non valide: " + key);
        std::vector<std::array<float, N>> result;
        for (std::size_t i = 0; i < values.size(); i += N)
        {
            std::array<float, N> item{};
            for (std::size_t j = 0; j < N; ++j) item[j] = values[i + j];
            result.push_back(item);
        }
        return result;
    }

    std::vector<std::string> objectEntries(const std::string& json)
    {
        const auto key = json.find("\"objects\"");
        if (key == std::string::npos) return {};
        const auto arrayStart = json.find('[', key);
        if (arrayStart == std::string::npos) throw std::runtime_error("Porcile JSON: array objects non valido");
        std::vector<std::string> result;
        int squareDepth = 1, objectDepth = 0;
        bool inString = false, escaped = false;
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
            throw std::runtime_error("Porcile JSON: objects non chiusi");
        return result;
    }

    std::vector<LevelObjectData> loadObjects(const std::string& json)
    {
        std::vector<LevelObjectData> result;
        for (const std::string& entry : objectEntries(json))
        {
            LevelObjectData object;
            object.id = stringValue(entry, "id");
            object.type = stringValue(entry, "type");
            object.asset = stringValue(entry, "asset");
            object.animation = stringValue(entry, "animation", "idle");
            object.interaction = stringValue(entry, "interaction");
            object.behavior = stringValue(entry, "behavior");
            object.condition = stringValue(entry, "condition");
            object.color = stringValue(entry, "color");
            object.x = number(entry, "x");
            object.y = number(entry, "y");
            object.interactionX = optionalNumber(entry, "interactionX", object.x);
            object.interactionY = optionalNumber(entry, "interactionY", object.y);
            object.width = optionalNumber(entry, "width", 0.0f);
            object.height = optionalNumber(entry, "height", 0.0f);
            object.scale = optionalNumber(entry, "scale", 1.0f);
            object.rotation = optionalNumber(entry, "rotation", 0.0f);
            object.depth = optionalNumber(entry, "depth", 0.0f);
            object.range = optionalNumber(entry, "range", 0.0f);
            object.phase = optionalNumber(entry, "phase", 0.0f);
            object.speed = optionalNumber(entry, "speed", 0.0f);
            object.parallax = optionalNumber(entry, "parallax", 1.0f);
            object.repeatX = static_cast<int>(optionalNumber(entry, "repeatX", 1.0f));
            object.direction = static_cast<int>(optionalNumber(entry, "direction", 1.0f));
            object.visible = optionalBool(entry, "visible", true);
            object.flipX = optionalBool(entry, "flipX", false);
            if (object.id.empty() || object.type.empty() ||
                (object.asset.empty() && object.type != "interaction" && object.type != "rect"))
                throw std::runtime_error("Porcile JSON: ogni oggetto richiede id, type e asset");
            if (object.scale <= 0.0f)
                throw std::runtime_error("Porcile JSON: scala non valida per " + object.id);
            result.push_back(std::move(object));
        }
        return result;
    }
}

PorcileLevelData PorcileLevelData::load(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Impossibile aprire il livello porcile: " + path);
    const std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    PorcileLevelData data;
    data.length = number(json, "length");
    data.spawnX = number(json, "spawnX");
    data.spawnFeetY = number(json, "spawnFeetY");
    data.ground = tuples<2>(json, "ground");
    data.objects = loadObjects(json);
    if (json.find("\"terrainStyle\"") != std::string::npos)
    {
        const std::string style = fieldTail(json, "terrainStyle");
        data.terrainStyle.soil = stringValue(style, "soil", data.terrainStyle.soil);
        data.terrainStyle.deepSoil = stringValue(style, "deepSoil", data.terrainStyle.deepSoil);
        data.terrainStyle.base = stringValue(style, "base", data.terrainStyle.base);
        data.terrainStyle.flatSurfaceA = stringValue(style, "flatSurfaceA", data.terrainStyle.flatSurfaceA);
        data.terrainStyle.flatSurfaceB = stringValue(style, "flatSurfaceB", data.terrainStyle.flatSurfaceB);
        data.terrainStyle.slopeSurface = stringValue(style, "slopeSurface", data.terrainStyle.slopeSurface);
        data.terrainStyle.deepSoilY = optionalNumber(style, "deepSoilY", data.terrainStyle.deepSoilY);
        data.terrainStyle.soilOffset = optionalNumber(style, "soilOffset", data.terrainStyle.soilOffset);
        data.terrainStyle.baseY = optionalNumber(style, "baseY", data.terrainStyle.baseY);
        data.terrainStyle.surfaceOffset = optionalNumber(style, "surfaceOffset", data.terrainStyle.surfaceOffset);
        data.terrainStyle.tileSize = optionalNumber(style, "tileSize", data.terrainStyle.tileSize);
    }
    for (const auto& object : data.objects)
        if (object.type == "platform")
            data.ledges.push_back({ object.x, object.width, object.y });
    if (data.length <= 0.0f || data.ground.size() < 2 || data.ledges.empty() || data.terrainStyle.tileSize <= 0.0f)
        throw std::runtime_error("Dati geometrici del porcile incompleti o non validi");
    for (std::size_t i = 1; i < data.ground.size(); ++i)
        if (data.ground[i][0] <= data.ground[i - 1][0])
            throw std::runtime_error("Coordinate terreno porcile non crescenti");
    return data;
}
