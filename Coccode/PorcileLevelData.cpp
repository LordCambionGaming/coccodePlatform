#include "PorcileLevelData.h"
#include "LevelObjectData.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
    std::string fieldTail(const std::string& json, const std::string& key)
    {
        const std::string token = "\"" + key + "\"";
        const auto pos = json.find(token);
        if (pos == std::string::npos)
            throw std::runtime_error("Porcile JSON: campo mancante: " + key);
        const auto colon = json.find(':', pos + token.size());
        if (colon == std::string::npos)
            throw std::runtime_error("Porcile JSON: campo non valido: " + key);
        return json.substr(colon + 1);
    }

    float number(const std::string& json, const std::string& key)
    {
        const std::string tail = fieldTail(json, key);
        const char* p = tail.c_str();
        while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
        char* end = nullptr;
        const float result = std::strtof(p, &end);
        if (end == p)
            throw std::runtime_error("Porcile JSON: numero non valido: " + key);
        return result;
    }

    template<std::size_t N>
    std::vector<std::array<float, N>> tuples(const std::string& json, const std::string& key)
    {
        const std::string tail = fieldTail(json, key);
        const auto start = tail.find('[');
        if (start == std::string::npos)
            throw std::runtime_error("Porcile JSON: array mancante: " + key);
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
                    throw std::runtime_error("Porcile JSON: valore non valido: " + key);
                values.push_back(value);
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
}

PorcileLevelData PorcileLevelData::load(const std::string& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Impossibile aprire il livello porcile: " + path);
    const std::string json((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());

    PorcileLevelData data;
    data.length = number(json, "length");
    data.ground = tuples<2>(json, "ground");
    data.objects = loadLevelObjects(path);
    data.terrainStyle = loadLevelTerrainStyle(path);
    bool hasSpawn = false;
    for (const auto& object : data.objects)
        if (object.scope == "world" && object.id == "player_spawn" && object.type == "anchor")
        {
            data.spawnX = object.x;
            data.spawnFeetY = object.y;
            hasSpawn = true;
        }
    if (!hasSpawn)
        throw std::runtime_error("Porcile JSON: player_spawn mancante nel catalogo objects");

    for (const auto& object : data.objects)
    {
        if (object.scope == "world" && object.type == "platform")
            data.ledges.push_back({ object.x, object.width, object.y });
        else if (object.scope == "pen" && object.type == "post")
            data.penPosts.push_back({ object.x, object.y });
        else if (object.scope == "pen" && object.type == "animal")
            data.penAnimals.push_back({ object.x, object.y });
    }

    if (data.length <= 0.0f || data.ground.size() < 2 || !hasSpawn ||
        data.ledges.empty() || data.terrainStyle.tileSize <= 0.0f ||
        data.penPosts.size() != 20 || data.penAnimals.size() != 10)
        throw std::runtime_error("Dati geometrici del porcile incompleti o non validi");

    for (std::size_t i = 1; i < data.ground.size(); ++i)
        if (data.ground[i][0] <= data.ground[i - 1][0])
            throw std::runtime_error("Coordinate terreno porcile non crescenti");

    return data;
}
