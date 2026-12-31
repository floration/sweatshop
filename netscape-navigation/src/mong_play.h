// mong_play.h - Mong, the rules: an argument goes back and forth between a small head and one that fills the whole wall.
// No window and no sound in here, so the self test can let people of different skill play it. The window is in mong.h.
#pragma once
#include "mong_art.h"

struct MongGame {
    static const int W = 640, H = 374, CELL = 11, DOT = 3;   // the field; how large a dot of his head is, and of yours
    static const int FACE = W - MG_FW * CELL, PX = 24, PW = MG_YW * DOT, PH = MG_YH * DOT, BALL = 10;   // where his head begins; you
    // ---- how hard it is. V0: dots per second from side to side at the start. GROW: how much faster it is after every bounce, his and yours.
    // The test word mong lets four kinds of players try it and writes down how far they get
    static const int COOL = 100;                             // so many answers until you have lost all of it
    static constexpr float V0 = 235, GROW = 1.0075f, STEEP = 1.0f;   // STEEP: the steepest angle, up or down per dot to the side
    static constexpr float WAIT = 1.1f;                      // before the first ball
    enum St { SERVE, PLAY, LOST, WON }; enum { HE = 1, ME = 2, WALL = 4 };   // what has happened, see step()

    St st = SERVE; int cool = COOL; float x = 0, y = 0, vx = 0, vy = 0, speed = V0, grow = GROW, py = H / 2.f, t = 0; Rng g; float front[H];   // front: how far left his face comes, row by row
    explicit MongGame(u64 seed) : g(seed) {
        for (int i = 0; i < H; i++) front[i] = FACE + CELL * (float)(strchr(MG_HEAD[i / CELL], '#') - MG_HEAD[i / CELL]);
        // no hollow is so deep that a ball could not get out of it
        for (int i = 1; i < H; i++) front[i] = std::min(front[i], front[i - 1] + .9f); for (int i = H - 2; i >= 0; i--) front[i] = std::min(front[i], front[i + 1] + .9f);
        y = 22.5f * CELL; x = frontAt() - BALL / 2;
    }
    float frontAt() const { float f = W; for (int i = -BALL / 2; i < BALL / 2; i++) f = std::min(f, front[clampv((int)y + i, 0, H - 1)]); return f; }
    int answers() const { return COOL - cool; }
    void you(float to) { py = clampv(to, PH / 2.f, H - PH / 2.f); }   // never out of the picture
    void faster() { speed *= grow; }
    void hisTurn() { vx = -speed; vy = speed * g.r(-STEEP, STEEP); }  // where it goes has nothing to do with what you said
    // where the ball will be when it is at your head
    float landing() const {
        if (vx >= 0) return H / 2.f; const float lo = BALL / 2.f, span = H - BALL, far_ = std::max(0.f, x - lo - (PX + PW)) / -vx; float q = fmodf(y - lo + vy * far_, 2 * span); if (q < 0) q += 2 * span; return lo + (q > span ? 2 * span - q : q);
    }
    int step(float dt) {
        t += dt; int ev = 0; if (st == SERVE) { if (t < WAIT) return 0; st = PLAY; hisTurn(); return HE; }
        const float half = BALL / 2.f; const int n = std::max(1, (int)ceilf(dt * 480)); const float h = dt / n;
        for (int i = 0; i < n && st == PLAY; i++) {
            x += vx * h; y += vy * h;
            if (y < half) { y = 2 * half - y; vy = fabsf(vy); ev |= WALL; } if (y > H - half) { y = 2 * (H - half) - y; vy = -fabsf(vy); ev |= WALL; }
            if (vx > 0) { const float f = frontAt() - half; if (x >= f) { x = f; if (cool <= 0) { st = WON; t = 0; } else { faster(); hisTurn(); ev |= HE; } } }
            else if (x - half <= PX + PW && x > PX + PW * .4f && fabsf(y - py) < (PH + BALL) / 2.f) {
                x = PX + PW + half; cool--; faster(); vx = speed; vy = speed * clampv((y - py) / (PH / 2.f) * .85f + g.r(-.1f, .1f), -STEEP, STEEP); ev |= ME;
            } else if (x < -half) { st = LOST; t = 0; }
        }
        return ev;
    }
};

// Somebody who plays it, for the test. Sees where the ball goes, needs a moment, moves, and is off by more the faster the hand has to be
struct MongHand {
    const char* name; float react, jerk, shaky;              // seconds; how much speed costs; how far off a slow hand is
    static float bell(Rng& g) { return sqrtf(-2 * logf(g.r(1e-5f, 1))) * cosf(g.r(0, TAU)); }
    void aim(MongGame& m, Rng& g) const {
        const float to = m.landing(), way = fabsf(to - m.py), time = (m.x - MongGame::PX - MongGame::PW) / std::max(1.f, -m.vx) - react * (1 + .12f * bell(g)); if (time < .03f) return; m.you(to + bell(g) * (shaky + jerk * way / time));
    }
    int play(u64 seed, float grow) const {                   // how much cool is left
        MongGame m(seed); m.grow = grow; Rng g(seed * 31 + 7); for (int i = 0; i < 400 * 120 && m.st < MongGame::LOST; i++) { const int e = m.step(1 / 120.f); if (e & MongGame::HE) aim(m, g); if (e & MongGame::ME) m.you(mixf(m.py, MongGame::H / 2.f, .8f)); } return m.st == MongGame::WON ? 0 : m.cool;
    }
};
