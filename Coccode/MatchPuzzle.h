#pragma once
#include <cmath>
#include <vector>

// Un solo grande enigma per livello, matematico e logico.
// Livello 1: la serratura del mulino mostra 6 + 2 = 2.
// Gli indizi dicono: sei uova contate la sera, due al sicuro
// in casa, nessuna rimasta nel pollaio. Spostando un solo
// fiammifero il conto diventa vero: 0 + 2 = 2. La serratura
// lascia cadere la chiave del cancello.
namespace match_puzzle
{
struct Puzzle
{
    static constexpr int SOLUTION_MATCH[1] = { 6 };
    static constexpr int SOLUTION_SLOT[1] = { 1 };

    // Tutti i fiammiferi sono spostabili liberamente: si
    // possono anche disordinare e ruotare. Rispondi controlla
    // la disposizione finale, non una singola mossa.
    static bool movableMatch(int, int) { return true; }

    int phase = 0;       // 0 da risolvere, 1 risolto
    int movedMatch = -1; // fiammifero spostato, -1 nessuno
    int movedSlot = -1;  // posizione fantasma scelta

    void resetPhase()
    {
        movedMatch = -1;
        movedSlot = -1;
    }

    bool phaseSolved() const
    {
        return phase < 1 && movedMatch == SOLUTION_MATCH[phase] &&
               movedSlot == SOLUTION_SLOT[phase];
    }

    bool solved() const { return phase >= 1; }
    bool advanceFree()
    {
        if (phase >= 1) return false;
        phase++; resetPhase(); return true;
    }

    // Avanza solo con la risposta giusta, da Rispondi.
    bool advance()
    {
        if (phase < 1 && phaseSolved())
        {
            phase++;
            resetPhase();
            return true;
        }
        return false;
    }
};
}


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
