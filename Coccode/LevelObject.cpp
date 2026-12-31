#include "LevelObject.h"

#include <algorithm>
#include <stdexcept>

namespace
{
LevelObjectKind kindForType(const std::string& type)
{
    if (type == "platform" || type == "bridge" || type == "bridge-support" ||
        type == "tile-strip" || type == "tile-grid" || type == "fence" ||
        type == "post" || type == "rect" || type == "line" ||
        type == "water" || type == "gate")
        return LevelObjectKind::Geometry;

    if (type == "animal" || type == "npc" || type == "cutscene-actor" ||
        type == "bird")
        return LevelObjectKind::Actor;

    if (type == "art" || type == "pix" || type == "image" ||
        type == "sprite" || type == "egg" || type == "ground-find" ||
        type == "repeat-pix")
        return LevelObjectKind::Decoration;

    if (type == "cloud" || type == "sky" || type == "starfield" ||
        type == "fog-gradient" || type == "fog-layer" || type == "gradient" ||
        type == "parallax-image" || type == "parallax-layer" ||
        type == "parallax-fx" || type == "effect" || type == "fx" ||
        type == "light" || type == "wheel")
        return LevelObjectKind::Environment;

    if (type == "interaction" || type == "hotspot" || type == "pickup" || type == "exit")
        return LevelObjectKind::Interaction;

    if (type == "collision-box")
        return LevelObjectKind::Collision;

    if (type == "ui-button" || type == "ui-icon" || type == "ui-line" ||
        type == "ui-message" || type == "ui-panel" || type == "ui-prompt" ||
        type == "ui-sprite" || type == "ui-text" || type == "dialogue" ||
        type == "match-slot" || type == "match-start" ||
        type == "match-solution")
        return LevelObjectKind::UserInterface;

    if (type == "camera" || type == "viewport" || type == "anchor" ||
        type == "path-point" || type == "waypoint")
        return LevelObjectKind::Configuration;

    throw std::runtime_error("Level JSON: tipo oggetto non supportato: " + type);
}
}

bool LevelObject::isRenderable() const
{
    return kind == LevelObjectKind::Geometry ||
           kind == LevelObjectKind::Actor ||
           kind == LevelObjectKind::Decoration ||
           kind == LevelObjectKind::Environment ||
           kind == LevelObjectKind::UserInterface;
}

void LevelObject::resetRuntime()
{
    active = visible;
    elapsed = 0.0f;
    currentFrame = 0;
}

void LevelObject::updateRuntime(float deltaSeconds)
{
    if (!active || deltaSeconds <= 0.0f)
        return;

    elapsed += deltaSeconds;
    if (frameCount > 0 && frameRate > 0.0f)
        currentFrame = static_cast<int>(elapsed * frameRate) % frameCount;
}

LevelObject LevelObjectFactory::create(const LevelObjectData& definition)
{
    if (definition.id.empty() || definition.type.empty())
        throw std::runtime_error("LevelObjectFactory: id e type sono obbligatori");

    LevelObject object;
    static_cast<LevelObjectData&>(object) = definition;
    object.kind = kindForType(definition.type);
    object.resetRuntime();
    return object;
}

std::vector<LevelObject> LevelObjectFactory::createAll(
    const std::vector<LevelObjectData>& definitions)
{
    std::vector<LevelObject> objects;
    objects.reserve(definitions.size());
    for (const auto& definition : definitions)
        objects.push_back(create(definition));
    return objects;
}
