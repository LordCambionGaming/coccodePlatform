#pragma once
#include <cmath>

// Enigma 001, "L'uovo nella coppa": spostando 2 fiammiferi la coppa si
// capovolge e l'uovo resta fuori. Unita' = lunghezza di un fiammifero,
// y verso l'alto, uovo in (0.5, 0.5).
namespace match_puzzle
{
struct Slot { float x1, y1, x2, y2; };
inline constexpr int SLOTS = 13;
// 0-2 orizzontali, 3-7 verticali sopra la linea, 8-12 sotto.
inline constexpr Slot SLOT[SLOTS] = {
    {-.5f,0,.5f,0}, {0,0,1,0}, {.5f,0,1.5f,0},
    {-.5f,0,-.5f,1}, {0,0,0,1}, {.5f,0,.5f,1}, {1,0,1,1}, {1.5f,0,1.5f,1},
    {-.5f,-1,-.5f,0}, {0,-1,0,0}, {.5f,-1,.5f,0}, {1,-1,1,0}, {1.5f,-1,1.5f,0},
};
inline constexpr int START[4] = { 1, 4, 6, 10 };

struct Puzzle
{
    int phase = 0; // 0 da risolvere, 1 risolto
    int at[4] = { START[0], START[1], START[2], START[3] };

    bool used(int slot) const
    {
        for (int a : at) if (a == slot) return true;
        return false;
    }
    void reset() { for (int i = 0; i < 4; i++) at[i] = START[i]; }
    // Due soluzioni speculari (scorrimento a destra o a sinistra).
    bool correct() const
    {
        return (used(2) && used(6) && used(10) && used(12)) ||
               (used(0) && used(4) && used(8) && used(10));
    }
    bool solved() const { return phase >= 1; }
    bool advanceFree()
    {
        if (phase >= 1) return false;
        phase = 1;
        return true;
    }
};
}

#include <vector>

// Geometria del mouse, separata dalla scena cosi' si puo'
// provare con coordinate finte: hitbox larghe, scelta del
// fiammifero piu' vicino e aggancio generoso alle posizioni.
namespace match_input
{
struct Seg { float x1, y1, x2, y2; };

inline constexpr float MATCH_PICK_RADIUS = 72.0f;
inline constexpr float SLOT_PICK_RADIUS = 68.0f;
inline constexpr float SLOT_CENTER_RADIUS = 128.0f;

inline float distanceToSeg(float px, float py, const Seg& m)
{
    const float dx = m.x2 - m.x1, dy = m.y2 - m.y1;
    const float len2 = dx * dx + dy * dy;
    float t = len2 > 0.0f
        ? ((px - m.x1) * dx + (py - m.y1) * dy) / len2 : 0.0f;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return std::hypot(px - (m.x1 + dx * t), py - (m.y1 + dy * t));
}

inline int nearestMatch(const std::vector<Seg>& matches,
                        const std::vector<bool>& allowed,
                        float mx, float my)
{
    int best = -1;
    float bestDist = MATCH_PICK_RADIUS;
    for (int i = 0; i < int(matches.size()); i++)
    {
        if (i < int(allowed.size()) && !allowed[i])
            continue;
        const float d = distanceToSeg(mx, my, matches[i]);
        if (d < bestDist)
        {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

inline int nearestMatch(const std::vector<Seg>& matches,
                        float mx, float my)
{
    return nearestMatch(matches,
                        std::vector<bool>(matches.size(), true),
                        mx, my);
}

inline int nearestSlot(const std::vector<Seg>& slots,
                       float centerX, float centerY)
{
    int best = -1;
    float bestScore = 1.0e9f;
    for (int i = 0; i < int(slots.size()); i++)
    {
        const float cx = (slots[i].x1 + slots[i].x2) / 2.0f;
        const float cy = (slots[i].y1 + slots[i].y2) / 2.0f;
        const float centerDist = std::hypot(centerX - cx, centerY - cy);
        const float segDist = distanceToSeg(centerX, centerY, slots[i]);
        if (segDist > SLOT_PICK_RADIUS &&
            centerDist > SLOT_CENTER_RADIUS)
            continue;
        const float score = segDist + centerDist * 0.35f;
        if (score < bestScore)
        {
            bestScore = score;
            best = i;
        }
    }
    return best;
}
}
