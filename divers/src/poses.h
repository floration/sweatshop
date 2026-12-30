// poses.h - the positions he can take and the ways between them. He is always in one, or part of the way from one to the next, and
// can turn around anywhere on the way. Both the physics (how big he is, how his weight is spread) and the picture follow from
// where he is, so what you see is what the air pushes on.
#pragma once
#include "physics.h"

enum Key { K_BOX, K_TRACK, K_TUCK, K_BACK, K_START, K_CATCH, K_DODGEL, K_DODGER, K_PULL, K_PUSH, K_LAY, K_TWIST, K_N };      // LAY: laid out long with the arms wide, the gainer. TWIST: upright and narrow, the arms wrapped, the standing twist
static const char* KEY_NAMES[K_N] = { "box", "track", "tuck", "back", "start", "catch", "dodge", "dodger", "pull", "push", "lay", "twist" };

// how his weight is spread in each: the times his turning weight is that of the box (head over heels, flat spin, along his length), and his parts:
// torso, head, arms, thighs, shins, each with its share of the air and where it sits (right, up his back, toward his head). Sides are mirrored
struct Shape { float I[3]; float part[5][4]; };
static const Shape SHAPES[K_N] = {
    { { 1, 1, 1 },              { { 0.30f, 0, -0.05f, 0.10f }, { 0.06f, 0, 0.07f, 0.60f }, { 0.26f, 0.50f, 0.07f, 0.42f }, { 0.20f, 0.15f, 0.04f, -0.40f }, { 0.18f, 0.20f, 0.24f, -0.75f } } },
    { { 1, 1, 1 },              { { 0.34f, 0, -0.01f, 0.15f }, { 0.08f, 0, 0.02f, 0.65f }, { 0.14f, 0.32f, 0.03f, 0.05f }, { 0.26f, 0.10f, 0.01f, -0.40f }, { 0.18f, 0.10f, 0.03f, -0.85f } } },
    { { 0.36f, 0.38f, 0.80f },  { { 0.34f, 0, 0.03f, 0.02f },  { 0.10f, 0, -0.08f, 0.22f }, { 0.16f, 0.20f, -0.05f, 0.08f }, { 0.22f, 0.13f, -0.10f, 0.02f }, { 0.18f, 0.13f, -0.10f, -0.14f } } },
    { { 0.95f, 0.95f, 1.05f },  { { 0.30f, 0, 0.05f, 0.10f },  { 0.06f, 0, -0.04f, 0.60f }, { 0.24f, 0.55f, -0.12f, 0.38f }, { 0.22f, 0.17f, -0.10f, -0.38f }, { 0.18f, 0.20f, -0.19f, -0.74f } } },
    { { 0.82f, 0.82f, 1 },      { { 0.32f, 0, 0, 0.08f },      { 0.07f, 0, -0.03f, 0.55f }, { 0.22f, 0.28f, -0.16f, 0.46f }, { 0.22f, 0.13f, -0.10f, -0.30f }, { 0.17f, 0.14f, -0.02f, -0.52f } } },
    { { 1.05f, 1.10f, 1.25f },  { { 0.28f, 0, -0.05f, 0.10f }, { 0.06f, 0, 0.05f, 0.60f }, { 0.28f, 0.55f, 0.03f, 0.38f }, { 0.20f, 0.22f, 0.02f, -0.40f }, { 0.18f, 0.36f, 0.18f, -0.78f } } },
    { { 1, 1, 1.05f },          { { 0.32f, 0, -0.04f, 0.12f }, { 0.06f, 0, 0.06f, 0.62f }, { 0.20f, 0.44f, 0.04f, 0.22f }, { 0.22f, 0.18f, 0.01f, -0.38f }, { 0.20f, 0.22f, 0.14f, -0.72f } } },
    { { 1, 1, 1.05f },          { { 0.32f, 0, -0.04f, 0.12f }, { 0.06f, 0, 0.06f, 0.62f }, { 0.20f, 0.44f, 0.04f, 0.22f }, { 0.22f, 0.18f, 0.01f, -0.38f }, { 0.20f, 0.22f, 0.14f, -0.72f } } },
    { { 1, 1, 1 },              { { 0.30f, 0, -0.05f, 0.10f }, { 0.06f, 0, 0.07f, 0.60f }, { 0.26f, 0.42f, 0.07f, 0.36f }, { 0.20f, 0.15f, 0.04f, -0.40f }, { 0.18f, 0.20f, 0.24f, -0.75f } } },
    { { 1, 1, 1 },              { { 0.30f, 0, -0.05f, 0.10f }, { 0.06f, 0, 0.07f, 0.60f }, { 0.26f, 0.36f, 0.03f, 0.50f }, { 0.20f, 0.12f, 0.00f, -0.40f }, { 0.18f, 0.12f, 0.02f, -0.78f } } },
    { { 1.08f, 1.14f, 1.18f },  { { 0.30f, 0, -0.03f, 0.10f }, { 0.06f, 0, 0.12f, 0.58f }, { 0.26f, 0.58f, 0.05f, 0.34f }, { 0.20f, 0.09f, 0.03f, -0.42f }, { 0.18f, 0.09f, 0.14f, -0.80f } } },
    { { 0.96f, 0.94f, 0.58f },  { { 0.34f, 0, 0, 0.08f },      { 0.07f, 0, 0.01f, 0.60f }, { 0.18f, 0.15f, -0.16f, 0.24f }, { 0.22f, 0.08f, 0, -0.42f },     { 0.19f, 0.08f, 0.01f, -0.84f } } },
};

// the ways there are pictures for. Everything else goes through one of these
static bool keyLink(int a, int b) {
    if (a == b) return false; if (a > b) { int t = a; a = b; b = t; }
    if (b == K_TWIST && a == K_TRACK) return false; if (b >= K_LAY) return a != K_START && a != K_LAY;      // out of the standing twist he catches himself in the box first
    if (b == K_PUSH) return a == K_START; if (a == K_DODGEL && b == K_DODGER) return false; if (a == K_START && b == K_CATCH) return false;
    if (a == K_START || a == K_CATCH) return b == K_PULL; if (b == K_START) return true; if (b == K_CATCH) return true; return true;
}
static float keyTime(int a, int b) {   // seconds from one to the other. Box to track has its own, by how much air there is
    if (a > b) { int t = a; a = b; b = t; }
    if (b >= K_LAY) return a == K_PUSH ? 0.18f : a == K_CATCH || a == K_DODGEL || a == K_DODGER ? 0.20f : a == K_TUCK || a == K_PULL ? 0.24f : a == K_BOX ? 0.30f : 0.36f;
    if (b == K_PUSH) return 0.16f; if (b == K_PULL) return a == K_TUCK ? 0.32f : 0.22f; if (b == K_DODGEL || b == K_DODGER) return a == K_TUCK ? 0.22f : 0.13f;
    if (b == K_CATCH) return a == K_TUCK ? 0.14f : 0.18f; if (b == K_START) return a == K_TUCK ? 0.15f : 0.12f; if (b == K_BACK) return a == K_TUCK ? 0.26f : a == K_TRACK ? 0.42f : 0.36f;
    return a == K_TRACK ? 0.32f : 0.26f;
}
static int keyHop(int a, int g) { if (keyLink(a, g)) return g; if ((a == K_TWIST && g == K_TRACK) || (a == K_TRACK && g == K_TWIST)) return K_BOX; if (a == K_PUSH || g == K_PUSH) return K_START; if (a >= K_DODGEL && g >= K_DODGEL) return K_BOX; return K_TUCK; }
static float keyDist(int a, int g) { float s = 0; for (int n = 0; a != g && n < 4; n++) { int h = keyHop(a, g); s += keyTime(a, h); a = h; } return s; }

struct Walk {
    int a, b; float t;                              // from a to b, t of the way. a == b: he is there
    void set(int k) { a = b = k; t = 0; }
    bool at(int k) const { return a == k && b == k; }
    bool between(int p, int q) const { return (a == p && b == q) || (a == q && b == p); }
    float w(int k) const { if (a == b) return k == a ? 1.0f : 0.0f; float s = t * t * (3 - 2 * t); return k == a ? 1 - s : k == b ? s : 0; }
    void go(int g, float dt, float boxTrack) {     // a step toward g: on, or back the way he came when that is shorter
        if (a == b) { if (g == a) return; b = keyHop(a, g); t = 0; }
        float d = between(K_BOX, K_TRACK) ? boxTrack : keyTime(a, b), on = (1 - t) * d + keyDist(b, g), back = t * d + keyDist(a, g);
        if (g == b || (g != a && on <= back)) { t += dt / d; if (t >= 1) { a = b; t = 0; } } else { t -= dt / d; if (t <= 0) { b = a; t = 0; } }
    }
};
