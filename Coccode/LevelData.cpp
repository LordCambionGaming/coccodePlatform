#include "LevelData.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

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

    std::string valueAfter(const std::string& json, const std::string& key)
    {
        const auto colon = keyColon(json, key);
        if (colon == std::string::npos)
            throw std::runtime_error("Level JSON: campo mancante: " + key);
        const auto begin = json.find_first_not_of(" \t\r\n", colon + 1);
        if (begin == std::string::npos)
            throw std::runtime_error("Level JSON: valore mancante: " + key);
        return json.substr(begin);
    }

    std::string stringValue(const std::string& json, const std::string& key)
    {
        const std::string tail = valueAfter(json, key);
        const auto begin = tail.find('"');
        if (begin == std::string::npos)
            throw std::runtime_error("Level JSON: stringa non valida: " + key);
        std::string value;
        bool escaped = false;
        for (std::size_t i = begin + 1; i < tail.size(); ++i)
        {
            const char c = tail[i];
            if (escaped)
            {
                if (c == 'n') value.push_back('\n');
                else if (c == 'r') value.push_back('\r');
                else if (c == 't') value.push_back('\t');
                else value.push_back(c);
                escaped = false;
            }
            else if (c == '\\') escaped = true;
            else if (c == '"') return value;
            else value.push_back(c);
        }
        throw std::runtime_error("Level JSON: stringa non terminata: " + key);
    }

    float number(const std::string& json, const std::string& key, float fallback, bool required)
    {
        if (!hasKey(json, key))
        {
            if (required) throw std::runtime_error("Level JSON: campo mancante: " + key);
            return fallback;
        }
        const std::string tail = valueAfter(json, key);
        char* end = nullptr;
        const float result = std::strtof(tail.c_str(), &end);
        if (end == tail.c_str())
            throw std::runtime_error("Level JSON: numero non valido: " + key);
        return result;
    }

    std::vector<int> array(const std::string& json, const std::string& key)
    {
        if (!hasKey(json, key)) return {};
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
            const int value = std::stoi(tail.substr(i, close - i), &used);
            values.push_back(value);
            i += used;
        }
        return values;
    }

    template<std::size_t N>
    std::vector<std::array<float, N>> tuples(const std::string& json, const std::string& key)
    {
        if (!hasKey(json, key)) return {};
        const std::string tail = valueAfter(json, key);
        const auto start = tail.find('[');
        if (start == std::string::npos)
            throw std::runtime_error("Level JSON: array mancante: " + key);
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
                const float value = std::strtof(p, &end);
                if (end == p)
                    throw std::runtime_error("Level JSON: valore non valido: " + key);
                values.push_back(value);
                p = end - 1;
            }
        }
        if (depth != 0 || values.empty() || values.size() % N != 0)
            throw std::runtime_error("Level JSON: dimensioni array non valide: " + key);
        std::vector<std::array<float, N>> result;
        for (std::size_t i = 0; i < values.size(); i += N)
        {
            std::array<float, N> item{};
            for (std::size_t j = 0; j < N; ++j) item[j] = values[i + j];
            result.push_back(item);
        }
        return result;
    }
}

LevelData LevelData::loadById(const std::string& levelId)
{
    if (levelId.empty())
        throw std::runtime_error("LevelData::loadById: id vuoto");
    for (unsigned char c : levelId)
        if (!std::isalnum(c) && c != '_' && c != '-')
            throw std::runtime_error("LevelData::loadById: id non valido: " + levelId);
    LevelData data = load("assets/levels/" + levelId + ".json");
    if (data.id != levelId)
        throw std::runtime_error("Level JSON: id interno non corrisponde al file: " + levelId);
    return data;
}

void LevelData::updateObjects(float deltaSeconds)
{
    for (auto& object : objects)
        object.updateRuntime(deltaSeconds);
}

LevelData LevelData::load(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Impossibile aprire il livello JSON: " + path);
    const std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    LevelData data;
    data.id = stringValue(json, "id");
    const bool hasTileGrid = hasKey(json, "layers");
    if (hasTileGrid)
    {
        data.width = static_cast<int>(number(json, "width", 0.0f, true));
        data.height = static_cast<int>(number(json, "height", 0.0f, true));
        data.tileMeters = number(json, "tileMeters", 1.0f, true);
        data.background = array(json, "background");
        data.decor = array(json, "decor");
        data.scene = array(json, "scene");
        data.front = array(json, "front");
        data.terrain = array(json, "terrain");
        data.collision = array(json, "collision");
    }
    else
    {
        data.width = static_cast<int>(number(json, "width", 0.0f, false));
        data.height = static_cast<int>(number(json, "height", 0.0f, false));
    }
    data.length = number(json, "length", 0.0f, false);
    data.ground = tuples<2>(json, "ground");

    data.objects = LevelObjectFactory::createAll(loadLevelObjects(path));
    data.terrainStyle = loadLevelTerrainStyle(path);

    bool hasSpawn = false;
    bool hasCheckpoint = false;
    std::vector<std::pair<int, std::array<float, 2>>> indexedPenPosts;
    std::vector<std::pair<int, std::array<float, 2>>> indexedPenAnimals;
    for (const auto& object : data.objects)
    {
        if (object.scope == "world" && object.type == "anchor" && object.id == "player_spawn")
        {
            data.spawnX = object.x;
            data.spawnFeetY = object.y;
            hasSpawn = true;
        }
        else if (object.scope == "world" && object.type == "anchor" && object.id == "checkpoint")
        {
            data.checkpointX = object.x;
            data.checkpointFeetY = object.y;
            hasCheckpoint = true;
        }

        if (object.scope == "world" && object.type == "platform")
            data.platforms.push_back({ object.x, object.width, object.y });
        else if (object.scope == "pen" && object.type == "post")
        {
            if (object.stateIndex < 0)
                throw std::runtime_error("Level JSON: stateIndex mancante per il paletto " + object.id);
            indexedPenPosts.push_back({ object.stateIndex, { object.x, object.y } });
        }
        else if (object.scope == "pen" && object.type == "animal")
        {
            if (object.stateIndex < 0)
                throw std::runtime_error("Level JSON: stateIndex mancante per l'animale " + object.id);
            indexedPenAnimals.push_back({ object.stateIndex, { object.x, object.y } });
        }
        else if (object.scope == "pen" && object.type == "viewport")
        {
            data.penViewport = { object.x, object.y, object.width, object.height };
            data.hasPenViewport = true;
        }
        else if (object.scope == "world" && object.type == "fence")
        {
            data.penFenceAsset = object.asset;
            if (object.spacing > 0.0f) data.penFenceSpacing = object.spacing;
            if (object.thickness > 0.0f) data.penFenceThickness = object.thickness;
            data.penFenceOffsetY = object.offsetY;
        }
    }

    auto byStateIndex = [](const auto& a, const auto& b) { return a.first < b.first; };
    std::stable_sort(indexedPenPosts.begin(), indexedPenPosts.end(), byStateIndex);
    std::stable_sort(indexedPenAnimals.begin(), indexedPenAnimals.end(), byStateIndex);
    for (std::size_t i = 1; i < indexedPenPosts.size(); ++i)
        if (indexedPenPosts[i - 1].first == indexedPenPosts[i].first)
            throw std::runtime_error("Level JSON: stateIndex duplicato tra i paletti del recinto");
    for (std::size_t i = 1; i < indexedPenAnimals.size(); ++i)
        if (indexedPenAnimals[i - 1].first == indexedPenAnimals[i].first)
            throw std::runtime_error("Level JSON: stateIndex duplicato tra gli animali del recinto");
    for (const auto& item : indexedPenPosts) data.penPosts.push_back(item.second);
    for (const auto& item : indexedPenAnimals) data.penAnimals.push_back(item.second);

    if (!hasSpawn)
        throw std::runtime_error("Level JSON: player_spawn mancante nel catalogo objects");
    if (!hasCheckpoint)
    {
        data.checkpointX = data.spawnX;
        data.checkpointFeetY = data.spawnFeetY;
    }

    if (hasTileGrid)
    {
        const std::size_t expected = static_cast<std::size_t>(data.width) * data.height;
        if (data.tileMeters <= 0.0f ||
            data.background.size() != expected || data.decor.size() != expected ||
            data.scene.size() != expected || data.front.size() != expected ||
            data.terrain.size() != expected || data.collision.size() != expected)
            throw std::runtime_error("Level JSON: dimensioni o layer non coerenti: " + path);
    }
    else if (data.length > 0.0f || !data.ground.empty())
    {
        if (data.length <= 0.0f || data.ground.size() < 2)
            throw std::runtime_error("Level JSON: profilo terreno incompleto: " + path);
    }
    else if (data.width <= 0 || data.height <= 0)
        throw std::runtime_error("Level JSON: una scena a oggetti richiede width e height: " + path);

    for (std::size_t i = 1; i < data.ground.size(); ++i)
        if (data.ground[i][0] <= data.ground[i - 1][0])
            throw std::runtime_error("Level JSON: coordinate ground non crescenti");

    if (data.length > 0.0f &&
        (!data.hasPenViewport || (!data.penPosts.empty() && data.penFenceAsset.empty()) ||
         data.penViewport[2] <= 0.0f || data.penViewport[3] <= 0.0f))
        throw std::runtime_error("Level JSON: geometria del porcile/recinto incompleta");

    return data;
}
