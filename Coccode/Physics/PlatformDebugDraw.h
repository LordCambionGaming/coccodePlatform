#pragma once

#include "Draw.h"
#include "PlatformPhysics.h"

#include <cmath>
#include <functional>
#include <vector>

namespace lordcambion::platform_debug_draw
{
    using Project = std::function<SDL_FPoint(PlatformPhysics::Vec2)>;

    inline void segment(SDL_Renderer* renderer, PlatformPhysics::Vec2 a,
                        PlatformPhysics::Vec2 b, const Project& project,
                        draw::Col color = draw::YELLOW, float thickness = 3.0f)
    {
        const SDL_FPoint pa = project(a);
        const SDL_FPoint pb = project(b);
        draw::line(renderer, pa.x, pa.y, pb.x, pb.y, color, thickness);
    }

    inline void polygon(SDL_Renderer* renderer,
                        const std::vector<PlatformPhysics::Vec2>& vertices,
                        const Project& project)
    {
        if (vertices.size() < 2)
            return;
        for (std::size_t i = 0; i < vertices.size(); ++i)
            segment(renderer, vertices[i], vertices[(i + 1) % vertices.size()],
                    project, draw::YELLOW, 3.0f);
    }

    inline void cross(SDL_Renderer* renderer, PlatformPhysics::Vec2 point,
                      const Project& project, float size, draw::Col color)
    {
        const SDL_FPoint p = project(point);
        draw::line(renderer, p.x - size, p.y, p.x + size, p.y, color, 3.0f);
        draw::line(renderer, p.x, p.y - size, p.x, p.y + size, color, 3.0f);
    }

    inline void circle(SDL_Renderer* renderer, PlatformPhysics::Vec2 center,
                       float radius, const Project& project, draw::Col color)
    {
        constexpr int SEGMENTS = 32;
        for (int i = 0; i < SEGMENTS; ++i)
        {
            const float a1 = float(i) * 6.28318530718f / SEGMENTS;
            const float a2 = float(i + 1) * 6.28318530718f / SEGMENTS;
            segment(renderer,
                { center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius },
                { center.x + std::cos(a2) * radius, center.y + std::sin(a2) * radius },
                project, color, 3.0f);
        }
    }

    // Unica rappresentazione della capsula fisica usata da tutti i livelli.
    inline void capsule(SDL_Renderer* renderer, PlatformPhysics::Vec2 center,
                        float halfHeight, float radius, float centerOffset,
                        const Project& project, int direction,
                        PlatformPhysics::Vec2 velocity)
    {
        const PlatformPhysics::Vec2 upper{ center.x, center.y + centerOffset };
        const PlatformPhysics::Vec2 lower{ center.x, center.y - centerOffset };
        circle(renderer, upper, radius, project, draw::YELLOW);
        circle(renderer, lower, radius, project, draw::YELLOW);
        segment(renderer, { center.x - radius, lower.y },
                { center.x - radius, upper.y }, project, draw::YELLOW, 4.0f);
        segment(renderer, { center.x + radius, lower.y },
                { center.x + radius, upper.y }, project, draw::YELLOW, 4.0f);

        cross(renderer, center, project, 9.0f, draw::RED);
        cross(renderer, { center.x, center.y - halfHeight },
              project, 8.0f, draw::GREEN);
        segment(renderer, center,
                { center.x + float(direction) * 0.7f, center.y },
                project, draw::ORANGE, 4.0f);
        segment(renderer, center,
                { center.x + velocity.x * 0.25f, center.y + velocity.y * 0.25f },
                project, draw::SKY, 4.0f);
    }
}
