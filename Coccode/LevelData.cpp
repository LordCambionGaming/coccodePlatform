#include "LevelData.h"
#include <cctype>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
    std::string valueAfter(const std::string& json, const std::string& key)
    {
        const std::string token = "\"" + key + "\"";
        const auto keyPos = json.find(token);
        if (keyPos == std::string::npos)
            throw std::runtime_error("Level JSON: campo mancante: " + key);
        const auto colon = json.find(':', keyPos + token.size());
        if (colon == std::string::npos)
            throw std::runtime_error("Level JSON: campo non valido: " + key);
        auto begin = json.find_first_not_of(" \t\r\n", colon + 1);
        if (begin == std::string::npos)
            throw std::runtime_error("Level JSON: valore mancante: " + key);
        return json.substr(begin);
    }

    float number(const std::string& json, const std::string& key)
    {
        const std::string tail = valueAfter(json, key);
        std::size_t used = 0;
        const float result = std::stof(tail, &used);
        if (used == 0) throw std::runtime_error("Level JSON: numero non valido: " + key);
        return result;
    }

    std::vector<int> array(const std::string& json, const std::string& key)
    {
        const std::string tail = valueAfter(json, key);
        const auto open = tail.find('[');
        const auto close = tail.find(']', open == std::string::npos ? 0 : open + 1);
        if (open == std::string::npos || close == std::string::npos)
            throw std::runtime_error("Level JSON: array non valido: " + key);
        std::vector<int> values;
        std::size_t i = open + 1;
        while (i < close)
        {
            while (i < close && (std::isspace(static_cast<unsigned char>(tail[i])) || tail[i] == ',')) ++i;
            if (i >= close) break;
            std::size_t used = 0;
            const int v = std::stoi(tail.substr(i, close - i), &used);
            values.push_back(v);
            i += used;
        }
        return values;
    }
}

LevelData LevelData::load(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Impossibile aprire il livello JSON: " + path);
    const std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    LevelData data;
    data.width = static_cast<int>(number(json, "width"));
    data.height = static_cast<int>(number(json, "height"));
    data.tileMeters = number(json, "tileMeters");
    const std::string spawn = valueAfter(json, "spawn");
    data.spawnX = number(spawn, "x");
    data.spawnFeetY = number(spawn, "feetY");
    const std::string checkpoint = valueAfter(json, "checkpoint");
    data.checkpointX = number(checkpoint, "x");
    data.checkpointFeetY = number(checkpoint, "feetY");
    const std::string egg = valueAfter(json, "egg");
    data.eggX = number(egg, "x");
    data.eggY = number(egg, "y");
    data.background = array(json, "background");
    data.decor = array(json, "decor");
    data.scene = array(json, "scene");
    data.front = array(json, "front");
    data.terrain = array(json, "terrain");
    data.collision = array(json, "collision");
    data.objects = loadLevelObjects(path);
    data.terrainStyle = loadLevelTerrainStyle(path);
    const std::size_t expected = static_cast<std::size_t>(data.width) * data.height;
    if (data.width <= 0 || data.height <= 0 || data.tileMeters <= 0.0f ||
        data.background.size() != expected || data.decor.size() != expected ||
        data.scene.size() != expected || data.front.size() != expected ||
        data.terrain.size() != expected || data.collision.size() != expected)
        throw std::runtime_error("Level JSON: dimensioni o layer non coerenti: " + path);
    return data;
}
