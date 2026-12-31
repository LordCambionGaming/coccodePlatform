#pragma once
#include <cmath>
#include <array>

// Enigma 001, "L'uovo nella coppa": spostando 2 fiammiferi la coppa si
// capovolge e l'uovo resta fuori. Unita' = lunghezza di un fiammifero,
// y verso l'alto, uovo in (0.5, 0.5).
namespace match_puzzle
{
inline constexpr int START[4] = { 1, 4, 6, 10 };
inline constexpr int SOLUTION_A[4] = { 2, 6, 10, 12 };
inline constexpr int SOLUTION_B[4] = { 0, 4, 8, 10 };

struct Puzzle
{
    int phase = 0; // 0 da risolvere, 1 risolto
    std::array<int, 4> startSlots{ START[0], START[1], START[2], START[3] };
    std::array<int, 4> solutionA{ SOLUTION_A[0], SOLUTION_A[1], SOLUTION_A[2], SOLUTION_A[3] };
    std::array<int, 4> solutionB{ SOLUTION_B[0], SOLUTION_B[1], SOLUTION_B[2], SOLUTION_B[3] };
    int at[4] = { START[0], START[1], START[2], START[3] };

    void setStartSlots(const std::array<int, 4>& slots)
    {
        startSlots = slots;
        reset();
    }
    void setSolutionSlots(const std::array<int, 4>& a, const std::array<int, 4>& b)
    {
        solutionA = a;
        solutionB = b;
    }
    bool used(int slot) const
    {
        for (int a : at) if (a == slot) return true;
        return false;
    }
    void reset() { for (int i = 0; i < 4; i++) at[i] = startSlots[i]; }
    // Le soluzioni sono configurate dal JSON del livello.
    bool correct() const
    {
        auto matches = [&](const std::array<int, 4>& solution) {
            for (int slot : solution)
                if (!used(slot)) return false;
            return true;
        };
        return matches(solutionA) || matches(solutionB);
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
