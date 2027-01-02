#pragma once
#include <array>
#include <cmath>

// Un solo grande enigma per livello, stile Professor Layton.
// Livello clean: "Il mulino fermo". Le tre fasi sono parti dello
// stesso meccanismo: ingranaggi, contrappeso e tubi. Il cancello
// si apre solo quando tutto il mulino torna a girare.
namespace mill_puzzle
{
struct Puzzle
{
    // Fase 1: tre ingranaggi trovati nel livello, tre perni.
    // I perni non hanno etichette: si capisce dall'ingranamento.
    // Distanze perni: A-B = 82, B-C = 110. Raggi: 34, 48, 62.
    // Solo piccolo-medio-grande ingrana su entrambe le coppie.
    static constexpr std::array<float, 3> GEAR_RADIUS = { 34.0f, 48.0f, 62.0f };
    static constexpr std::array<float, 2> PIN_DISTANCE = { 82.0f, 110.0f };
    std::array<int, 3> gearAtPin = { -1, -1, -1 }; // indice ingranaggio

    // Fase 2: cassa da 6 kg, il contrappeso regge solo due sacchi.
    // Sacchi trovati nel livello: 1, 2, 3, 5 kg. Solo 1+5 equilibra.
    static constexpr std::array<int, 4> SACK_WEIGHT = { 1, 2, 3, 5 };
    static constexpr int CRATE_WEIGHT = 6;
    static constexpr int MAX_SACKS_ON_PAN = 2;
    std::array<bool, 4> sackOnPan = { false, false, false, false };

    // Fase 3: tubi da ruotare. Griglia 4x3, acqua da sinistra
    // (riga centrale) alla serra a destra (riga centrale).
    // Connessioni: N=1, E=2, S=4, W=8. Tipo base e rotazione
    // iniziale sono fissi, cosi' l'enigma e' sempre lo stesso.
    static constexpr int PIPE_COLS = 4;
    static constexpr int PIPE_ROWS = 3;
    // Tipi: 0 gomito (N+E), 1 dritto (W+E).
    static constexpr std::array<int, 12> PIPE_TYPE = {
        0, 1, 0, 0,
        0, 1, 0, 1,
        0, 0, 1, 0
    };
    // Rotazioni iniziali (quarti di giro in senso orario).
    static constexpr std::array<int, 12> PIPE_START_ROT = {
        1, 1, 0, 2,
        2, 0, 3, 1,
        0, 1, 1, 3
    };
    std::array<int, 12> pipeRot = PIPE_START_ROT;

    int phase = 0;        // 0 ingranaggi, 1 contrappeso, 2 tubi, 3 risolto
    int hintsUsed = 0;    // suggerimenti chiesti, stile Layton

    void resetPhase()
    {
        if (phase == 0)
            gearAtPin = { -1, -1, -1 };
        else if (phase == 1)
            sackOnPan = { false, false, false, false };
        else if (phase == 2)
            pipeRot = PIPE_START_ROT;
    }

    void resetAll()
    {
        gearAtPin = { -1, -1, -1 };
        sackOnPan = { false, false, false, false };
        pipeRot = PIPE_START_ROT;
        phase = 0;
    }

    // --- Fase 1: ingranaggi ---
    bool gearsPlaced() const
    {
        return gearAtPin[0] >= 0 && gearAtPin[1] >= 0 && gearAtPin[2] >= 0;
    }

    // Una coppia ingrana se la somma dei raggi e' la distanza perni.
    bool pairMeshes(int pin) const
    {
        const int a = gearAtPin[pin];
        const int b = gearAtPin[pin + 1];
        if (a < 0 || b < 0)
            return false;
        return std::fabs(GEAR_RADIUS[a] + GEAR_RADIUS[b] -
                         PIN_DISTANCE[pin]) < 0.5f;
    }

    bool gearsSolved() const
    {
        return gearsPlaced() && pairMeshes(0) && pairMeshes(1);
    }

    // --- Fase 2: contrappeso ---
    int sacksOnPan() const
    {
        int n = 0;
        for (bool on : sackOnPan)
            n += on ? 1 : 0;
        return n;
    }

    int panWeight() const
    {
        int sum = 0;
        for (int i = 0; i < 4; i++)
            if (sackOnPan[i])
                sum += SACK_WEIGHT[i];
        return sum;
    }

    bool balanceSolved() const
    {
        return sacksOnPan() == MAX_SACKS_ON_PAN &&
               panWeight() == CRATE_WEIGHT;
    }

    // --- Fase 3: tubi ---
    static int rotateMask(int mask, int quarterTurns)
    {
        int out = mask;
        for (int i = 0; i < (quarterTurns & 3); i++)
        {
            int next = 0;
            if (out & 1) next |= 2; // N -> E
            if (out & 2) next |= 4; // E -> S
            if (out & 4) next |= 8; // S -> W
            if (out & 8) next |= 1; // W -> N
            out = next;
        }
        return out;
    }

    int pipeMask(int index) const
    {
        const int base = PIPE_TYPE[index] == 0 ? (1 | 2) : (8 | 2);
        return rotateMask(base, pipeRot[index]);
    }

    void rotatePipe(int index)
    {
        pipeRot[index] = (pipeRot[index] + 1) & 3;
    }

    // Celle raggiunte dall'acqua partendo da sinistra, riga centrale.
    std::array<bool, 12> flow() const
    {
        std::array<bool, 12> wet{};
        wet.fill(false);
        // Ingresso: cella (0,1) deve aprirsi verso W.
        if (!(pipeMask(4) & 8))
            return wet;
        int stack[12];
        int top = 0;
        stack[top++] = 4;
        wet[4] = true;
        const int dx[4] = { 0, 1, 0, -1 };
        const int dy[4] = { -1, 0, 1, 0 };
        const int bit[4] = { 1, 2, 4, 8 };
        const int opposite[4] = { 4, 8, 1, 2 };
        while (top > 0)
        {
            const int cell = stack[--top];
            const int cx = cell % PIPE_COLS;
            const int cy = cell / PIPE_COLS;
            const int mask = pipeMask(cell);
            for (int dir = 0; dir < 4; dir++)
            {
                if (!(mask & bit[dir]))
                    continue;
                const int nx = cx + dx[dir];
                const int ny = cy + dy[dir];
                if (nx < 0 || ny < 0 || nx >= PIPE_COLS || ny >= PIPE_ROWS)
                    continue;
                const int next = ny * PIPE_COLS + nx;
                if (wet[next])
                    continue;
                if (!(pipeMask(next) & opposite[dir]))
                    continue;
                wet[next] = true;
                stack[top++] = next;
            }
        }
        return wet;
    }

    bool pipesSolved() const
    {
        // Uscita: cella (3,1) bagnata e aperta verso E (la serra).
        return flow()[7] && (pipeMask(7) & 2);
    }

    bool phaseSolved() const
    {
        if (phase == 0) return gearsSolved();
        if (phase == 1) return balanceSolved();
        if (phase == 2) return pipesSolved();
        return true;
    }

    bool solved() const { return phase >= 3; }

    // Avanza solo se la fase corrente e' davvero risolta.
    bool advance()
    {
        if (phase < 3 && phaseSolved())
        {
            phase++;
            return true;
        }
        return false;
    }
};
}
