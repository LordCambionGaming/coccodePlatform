#pragma once

#include "LevelObjectData.h"

#include <vector>

// Runtime category for every object declared by a level JSON document.
enum class LevelObjectKind
{
    Geometry,
    Actor,
    Decoration,
    Environment,
    Interaction,
    Collision,
    UserInterface,
    Configuration
};

// A live scene instance. The inherited LevelObjectData remains the editable
// source configuration; these fields belong only to the current runtime.
struct LevelObject : LevelObjectData
{
    LevelObjectKind kind = LevelObjectKind::Configuration;
    bool active = true;
    float elapsed = 0.0f;
    int currentFrame = 0;

    bool isVisible() const { return active && visible; }
    bool isInteractive() const { return kind == LevelObjectKind::Interaction; }
    bool isCollision() const { return kind == LevelObjectKind::Collision; }
    bool isRenderable() const;

    void setActive(bool value) { active = value; visible = value; }
    void resetRuntime();
    void updateRuntime(float deltaSeconds);
};

class LevelObjectFactory
{
public:
    static LevelObject create(const LevelObjectData& definition);
    static std::vector<LevelObject> createAll(
        const std::vector<LevelObjectData>& definitions);
};
