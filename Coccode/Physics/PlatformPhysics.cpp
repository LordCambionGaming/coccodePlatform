#include "PlatformPhysics.h"

#include <box2d/box2d.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace lordcambion
{
    namespace
    {
        constexpr float FIXED_STEP = 1.0f / 240.0f;
        constexpr int SUB_STEPS = 4;
    }

    struct PlatformPhysics::Impl
    {
        b2WorldId world{};
        b2BodyId player{};
        struct OneWayPlatform
        {
            ColliderId id;
            float minX;
            float maxX;
            float surfaceY;
        };

        std::vector<std::pair<ColliderId, b2BodyId>> colliders;
        std::vector<OneWayPlatform> oneWayPlatforms;
        ColliderId nextColliderId = 1;
        float accumulator = 0.0f;
        float playerHalfHeight = 0.36f;
        float playerRadius = 0.17f;
    };

    PlatformPhysics::PlatformPhysics(float gravity)
        : _impl(std::make_unique<Impl>())
    {
        b2WorldDef worldDef = b2DefaultWorldDef();
        worldDef.gravity = { 0.0f, -gravity };
        _impl->world = b2CreateWorld(&worldDef);
    }

    PlatformPhysics::~PlatformPhysics()
    {
        if (_impl && B2_IS_NON_NULL(_impl->world))
            b2DestroyWorld(_impl->world);
    }

    PlatformPhysics::ColliderId PlatformPhysics::addStaticPolygon(
        const std::vector<Vec2>& vertices, float friction)
    {
        if (vertices.size() < 3)
            return 0;

        std::vector<b2Vec2> points;
        points.reserve(vertices.size());
        for (const Vec2& point : vertices)
            points.push_back({ point.x, point.y });

        b2BodyDef bodyDef = b2DefaultBodyDef();
        const b2BodyId body = b2CreateBody(_impl->world, &bodyDef);
        const b2Hull hull = b2ComputeHull(
            points.data(), static_cast<int>(points.size()));
        const b2Polygon polygon = b2MakePolygon(&hull, 0.0f);

        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.material.friction = friction;
        shapeDef.material.restitution = 0.0f;
        b2CreatePolygonShape(body, &shapeDef, &polygon);

        const ColliderId id = _impl->nextColliderId++;
        _impl->colliders.emplace_back(id, body);
        return id;
    }

    PlatformPhysics::ColliderId PlatformPhysics::addOneWayPlatform(
        float minX, float maxX, float surfaceY)
    {
        if (!_impl || maxX <= minX)
            return 0;

        const ColliderId id = _impl->nextColliderId++;
        _impl->oneWayPlatforms.push_back({ id, minX, maxX, surfaceY });
        return id;
    }

    void PlatformPhysics::removeCollider(ColliderId id)
    {
        if (id == 0 || !_impl)
            return;

        for (auto it = _impl->colliders.begin(); it != _impl->colliders.end(); ++it)
        {
            if (it->first != id)
                continue;

            b2DestroyBody(it->second);
            _impl->colliders.erase(it);
            return;
        }

        for (auto it = _impl->oneWayPlatforms.begin();
             it != _impl->oneWayPlatforms.end(); ++it)
        {
            if (it->id == id)
            {
                _impl->oneWayPlatforms.erase(it);
                return;
            }
        }
    }

    void PlatformPhysics::createPlayer(Vec2 feetPosition, Capsule capsule,
                                       Vec2 velocity)
    {
        destroyPlayer();

        b2BodyDef bodyDef = b2DefaultBodyDef();
        bodyDef.type = b2_dynamicBody;
        bodyDef.position = {
            feetPosition.x,
            feetPosition.y + capsule.halfHeight
        };
        _impl->player = b2CreateBody(_impl->world, &bodyDef);
        _impl->playerHalfHeight = capsule.halfHeight;
        _impl->playerRadius = capsule.radius;

        b2Capsule shape;
        shape.center1 = { 0.0f, capsule.centerOffset };
        shape.center2 = { 0.0f, -capsule.centerOffset };
        shape.radius = capsule.radius;

        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density = 1.0f;
        shapeDef.material.friction = 0.0f;
        shapeDef.material.restitution = 0.0f;
        b2CreateCapsuleShape(_impl->player, &shapeDef, &shape);

        setPlayerVelocity(velocity);
        _impl->accumulator = 0.0f;
    }

    void PlatformPhysics::destroyPlayer()
    {
        if (!hasPlayer())
            return;

        b2DestroyBody(_impl->player);
        _impl->player = {};
    }

    bool PlatformPhysics::hasPlayer() const
    {
        return _impl && B2_IS_NON_NULL(_impl->player);
    }

    PlatformPhysics::Vec2 PlatformPhysics::playerPosition() const
    {
        if (!hasPlayer())
            return {};

        const b2Vec2 position = b2Body_GetPosition(_impl->player);
        return { position.x, position.y };
    }

    PlatformPhysics::Vec2 PlatformPhysics::playerVelocity() const
    {
        if (!hasPlayer())
            return {};

        const b2Vec2 velocity = b2Body_GetLinearVelocity(_impl->player);
        return { velocity.x, velocity.y };
    }

    void PlatformPhysics::setPlayerVelocity(Vec2 velocity)
    {
        if (!hasPlayer())
            return;

        b2Body_SetLinearVelocity(
            _impl->player, { velocity.x, velocity.y });
        b2Body_SetAngularVelocity(_impl->player, 0.0f);
    }

    void PlatformPhysics::setPlayerPosition(Vec2 position)
    {
        if (!hasPlayer())
            return;

        b2Body_SetTransform(
            _impl->player,
            { position.x, position.y },
            b2Body_GetRotation(_impl->player));
        b2Body_SetAngularVelocity(_impl->player, 0.0f);
    }

    float PlatformPhysics::advance(float dt, float maxFallSpeed,
                                   const AfterStep& afterStep)
    {
        if (!hasPlayer())
            return 0.0f;

        _impl->accumulator += std::min(dt, 0.05f);
        float fastestFallY = playerVelocity().y;

        while (_impl->accumulator >= FIXED_STEP)
        {
            const Vec2 previousPosition = playerPosition();
            Vec2 velocity = playerVelocity();
            velocity.y = std::max(velocity.y, -maxFallSpeed);
            setPlayerVelocity(velocity);

            b2World_Step(_impl->world, FIXED_STEP, SUB_STEPS);
            fastestFallY = std::min(fastestFallY, playerVelocity().y);

            // Risolve le piattaforme one-way dopo il passo Box2D:
            // si atterra soltanto attraversando la superficie dall'alto verso il basso.
            const Vec2 currentPosition = playerPosition();
            Vec2 currentVelocity = playerVelocity();
            const float previousFeet = previousPosition.y - _impl->playerHalfHeight;
            const float currentFeet = currentPosition.y - _impl->playerHalfHeight;
            float landingY = -std::numeric_limits<float>::infinity();
            if (currentVelocity.y <= 0.0f &&
                currentFeet <= previousFeet)
            {
                for (const auto& platform : _impl->oneWayPlatforms)
                {
                    const bool crossedFromAbove =
                        previousFeet >= platform.surfaceY - 0.002f &&
                        currentFeet <= platform.surfaceY + 0.002f;
                    const bool overlaps =
                        currentPosition.x + _impl->playerRadius > platform.minX &&
                        currentPosition.x - _impl->playerRadius < platform.maxX;
                    if (crossedFromAbove && overlaps)
                        landingY = std::max(landingY, platform.surfaceY);
                }
            }
            if (std::isfinite(landingY))
            {
                setPlayerPosition({ currentPosition.x,
                                    landingY + _impl->playerHalfHeight });
                currentVelocity.y = 0.0f;
                setPlayerVelocity(currentVelocity);
            }

            if (afterStep)
                afterStep(previousPosition, velocity);

            // Il limite e' applicato anche dopo l'ultimo substep del frame.
            velocity = playerVelocity();
            velocity.y = std::max(velocity.y, -maxFallSpeed);
            setPlayerVelocity(velocity);

            _impl->accumulator -= FIXED_STEP;
        }

        return fastestFallY;
    }
}
