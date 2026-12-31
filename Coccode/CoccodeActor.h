#pragma once
#include "Draw.h"
#include "SpriteFactory.h"
#include "AnimatedSprite.h"
#include <cmath>
#include <map>
#include <memory>
#include <string>

// Coccode in pixel art semplice, variante A scelta da lordcambion:
// 16x16, pochi colori, forme grandi. I frame stanno nel foglio
// assets/coccode.png e li carica la SpriteFactory, che taglia il
// foglio in frame da 16x16, cancella lo sfondo magenta e ci da'
// le AnimatedSprite per ogni stato: idle, corsa, salto, caduta,
// planata e atterraggio. La forma animale e' il pollo del pack
// Cozy Critters ricolorato, caricato allo stesso modo.
namespace coccode_actor
{
    // Scala del livello platform: un tile vale 20 pixel e la
    // porta della casa 40. Coccode sta sotto la porta.
    constexpr float COCCODE_H = 32.0f; // frame 16x16 ingrandito x2
    constexpr float POLLO_H = 24.0f;   // frame pollo piu' piccolo

    // La scena iniziale/hub e' un'altra scena, top-down: li'
    // Coccode e gli animali restano grandi come prima della
    // riduzione del livello. Non usare la scala platform qui.
    constexpr float HUB_COCCODE_H = 64.0f;
    constexpr float HUB_POLLO_H = 64.0f;

    struct State
    {
        float time = 0;       // tempo totale della scena
        float walk = 0;       // fase della camminata/corsa
        int dir = 1;          // 1 guarda a destra, -1 a sinistra
        float vx = 0, vy = 0; // velocita' vera del corpo fisico
        float run = 0;        // 0 fermo, 1 corre forte
        float air = 0;        // 0 a terra, 1 in aria
        float glide = 0;      // 0 normale, 1 plana con le ali aperte
        float squash = 0;     // positivo schiacciato all'atterraggio
        bool grounded = true;
        bool animal = false;  // true = forma pollo normale
    };

    // Fruscio di un cespuglio attraversato (ladro e Coccode):
    // spostamento orizzontale in pixel.
    inline float rustle(float time) { return std::sin(time * 30.0f) * 3.0f; }

    // Le sprite chieste alla SpriteFactory restano qui, una per
    // nome, cosi' l'animazione continua da dove era arrivata.
    inline lordcambion::Sprite* sprite(const std::string& id)
    {
        static std::map<std::string, std::unique_ptr<lordcambion::Sprite>> cache;
        auto it = cache.find(id);
        if (it != cache.end())
            return it->second.get();
        lordcambion::Sprite* s = lordcambion::SpriteFactory::instance()->get(id);
        cache[id].reset(s);
        return s;
    }

    // Disegna una sprite della factory coi piedi a feetY.
    // pivotY dice dove sono i piedi dentro il frame (0..1 dall'alto).
    inline void drawSprite(SDL_Renderer* r, const std::string& id,
                           float cx, float feetY, float height, int dir,
                           float time, float pivotY = 1.0f)
    {
        lordcambion::Sprite* s = sprite(id);
        if (!s)
            return;

        // Faccio avanzare l'animazione col tempo della scena.
        static std::map<std::string, float> lastTime;
        float dt = time - lastTime[id];
        lastTime[id] = time;
        if (dt < 0 || dt > 0.1f)
            dt = 1.0f / 60.0f;
        s->update(dt);

        lordcambion::RectF dst(cx - height / 2.0f, feetY - height * pivotY, height, height);
        s->render(r, dst,
                  [](const lordcambion::Vec2Df& p) { return p; },
                  lordcambion::Point(1, 1), 0,
                  dir >= 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
    }

    // Animali del villaggio: idle del pack, chiesta alla factory.
    inline void drawAnimal(SDL_Renderer* r, const std::string& id,
                           float cx, float feetY, float height, int dir,
                           float time, float pivotY = 0.875f)
    {
        drawSprite(r, id, cx, feetY, height, dir, time, pivotY);
    }

    // Sceglie l'animazione giusta in base a cosa sta facendo Coccode.
    inline const char* pickAnim(const State& st)
    {
        if (st.animal)
            return st.run > 0.12f ? "pollo_walk" : "pollo_idle";
        if (st.glide > 0.45f)
            return "coccode_glide";
        if (st.air > 0.45f)
            return st.vy > 1.0f ? "coccode_jump" : "coccode_fall";
        if (st.squash > 0.35f)
            return "coccode_land";
        if (st.run > 0.12f)
            return "coccode_run";
        return "coccode_idle";
    }

    // Disegna Coccode coi piedi a feetY. Nel livello height e'
    // 32 e il pollo usa 24. Nell'hub si passa anche
    // animalHeight=64, cosi' la scena iniziale resta com'era.
    inline void drawCoccode(SDL_Renderer* r, float cx, float feetY, float height,
                            const State& st, float animalHeight = -1.0f)
    {
        if (st.animal)
        {
            drawSprite(r, pickAnim(st), cx, feetY,
                       animalHeight > 0.0f ? animalHeight
                                           : height * POLLO_H / COCCODE_H,
                       st.dir, st.time, 0.875f);
            return;
        }
        float px = std::max(1.0f, std::round(height / 16.0f));
        drawSprite(r, pickAnim(st), cx, feetY, px * 16.0f, st.dir, st.time);
    }
}
