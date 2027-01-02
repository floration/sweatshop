#pragma once
// What all parts of a match share: things that fly and glow, the camera, and getting a body around. 60 ticks a second.
//   forge.h     everything made of metal
//   isleplay.h  what one centipede can do        bots.h   who plays when nobody else does
//   match.h     the match and the network        isledraw.h  what it all looks like
static const float G_SHOT = 0.12f;
struct Mole { float x, y, vx, vy; int hp, face; bool ground, dead; float dig, ang, walk; int flash; };
struct Proj { int kind; float x, y, vx, vy, rot; int age, fuse; bool drilling; int owner, id; };   // a rocket or a grenade
struct Bit { float x, y, vx, vy; int life; u32 c; int size; float tx = 0, ty = 0; };   // tx, ty: a streak from x, y to there, one pixel wide, instead of a dot
struct Puff { float x, y, vx, vy, r; int t, life, slot; };   // a bubble of smoke behind a rocket or a grenade
struct Boom { float x, y, r; int t, slot; };      // slot: whose it is, for its colors
struct Beam { float x, y, dx, dy; int t, slot; float ph; };   // what a railgun leaves in the air; ph: where its wave starts (railOff)
struct Ray { float x, y, dx, dy; int t, slot; bool soil; };   // one shot of the laser, for a few ticks; soil: it ended in the ground
struct Flash { float x, y; int t, kind; };   // stars and a bang where something was picked up (drawFlash in forge.h)
enum { FL_HEAL, FL_SPEED, FL_HEART, FL_DENIED }; static const int FLASH_LIFE = 50;
struct Nail { float x, y, c, s, len; int t, slot; };   // what a shotgun fires, on its way from x, y: c, s is its direction
struct Input { int mx = 0, sel = -1; bool up = false, fire = false, press = false, dig = false; float tx = 0, ty = 0; };   // sel: the weapon to take, or -1

static std::vector<Proj> g_proj; static std::vector<Bit> g_bits; static std::vector<Boom> g_booms; static std::vector<Beam> g_beams; static std::vector<Nail> g_nails; static std::vector<Ray> g_rays; static std::vector<Puff> g_puffs; static std::vector<Flash> g_flashes;
static int g_tick, g_deadT, g_msgT; static char g_msg[64];
static float g_camX, g_camY, g_shake, g_mx, g_my;   // g_mx, g_my: where the mouse points, in the world

static inline int fl(float v) { return (int)floorf(v); }
static float dist(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
static void say(const char* s) { snprintf(g_msg, sizeof g_msg, "%s", s); g_msgT = 150; }
static void debris(float x, float y, float r, int n, float sp) {
    for (int i = 0; i < n && g_bits.size() < 900; i++) {
        float a = rnd(0, TAU), d = sqrtf(rnd()) * r; int px = fl(x + cosf(a) * d), py = fl(y + sinf(a) * d); if (!g_solid.get(px, py)) continue;
        float v = rnd(0.3f, 1) * sp; g_bits.push_back({ (float)px, (float)py, cosf(a) * v, sinf(a) * v - sp * 0.5f, 40 + (int)rnd(0, 50), TK(groundShade(px, py)), rnd() < 0.3f ? 2 : 1 });
    }
}
static void sparks(float x, float y, int n, const u32* S) { for (int i = 0; i < n; i++) g_bits.push_back({ x, y, rnd(-1.6f, 1.6f), rnd(-2.2f, 0.4f), 12 + (int)rnd(0, 14), S[9 + i % 3], 1 }); }

// Moves a body with its 13x13 bitmap, one pixel at a time. Bits of the result: 1 hit sideways, 2 hit up or down.
static int moveMole(Mole& m, float dx, float dy) {
    int n = tmax(1, (int)ceilf(tmax(fabsf(dx), fabsf(dy)))), hit = 0; dx /= n; dy /= n;
    for (int i = 0; i < n; i++) {
        if (!(hit & 1) && dx) { if (bodyHit(fl(m.x + dx), fl(m.y))) hit |= 1; else m.x += dx; }
        if (!(hit & 2) && dy) { if (bodyHit(fl(m.x), fl(m.y + dy))) hit |= 2; else m.y += dy; }
    }
    return hit;
}
static void walkMole(Mole& m, int dir) {
    m.face = dir; m.walk += 1.25f;
    while (m.walk >= 1) {
        m.walk -= 1; int ix = fl(m.x) + dir, iy = fl(m.y), up = 0; while (up <= 5 && bodyHit(ix, iy - up)) up++; if (up > 5) return;
        m.x += dir; m.y -= up; if (!up) for (int d = 0; d < 5 && !bodyHit(ix, fl(m.y) + 1); d++) m.y += 1;
        if (!bodyHit(ix, fl(m.y) + 1)) { m.ground = false; m.vx = dir * 1.1f; return; }
    }
}

// ---- drawing ----
static int g_scrX, g_scrY;   // the corner of the picture in the world
static void barBox(int x, int y, int w, int h) { rectFill(x, y, w, h, TK(0)); rectLine(x, y, w, h, TK(1)); }
#include "forge.h"
#include "styles.h"
#include "isleplay.h"
#include "bots.h"
#include "match.h"
#include "isledraw.h"
static void drawWorld(float time) {
    int sx = fl(g_camX + sinf(time * 71) * g_shake), sy = tmin(fl(g_camY + cosf(time * 83) * g_shake), WH - H); g_scrX = sx; g_scrY = sy;
    isleSky(sx, sy, time); readSky(); lookAt(sx, sy); par(H / 30, [&](int part) { drawGround(sx, sy, part * 30, part * 30 + 30); moonlight(sx, sy, part * 30, part * 30 + 30); }); drawHeart(sx, sy, time); drawItems(sx, sy, time); drawSmoke(sx, sy); drawPlayers(sx, sy);
    for (auto& b : g_bits) { if (b.tx || b.ty) { float k = tmin(1.f, b.life / 5.f), x = b.x - sx, y = b.y - sy; lineThick(x, y, x + b.tx * k, y + b.ty * k, 1, b.c); } else rectFill(fl(b.x) - sx, fl(b.y) - sy, b.size, b.size, b.c); }
    for (auto& n : g_nails) drawNail(n, sx, sy); for (auto& b : g_booms) drawBoom(b, sx, sy); for (auto& b : g_beams) drawBeam(b, sx, sy); for (auto& b : g_rays) drawRay(b, sx, sy);
    for (auto& f : g_flashes) drawFlash(f.x - sx, f.y - sy, f.t, f.kind);
    drawLake(sx, sy, time); paintWorld();
}
// The crosshair in the pixels of this picture, for the pictures of the self-test. The game draws the same shape in real pixels of the
// screen, where the mouse really is: shaders\cross.frag
static void drawCursor(int x, int y) {
    for (int p = 0; p < 2; p++) { u32 c = TK(p ? 7 : 0); int o = p ? 0 : 1; rectFill(x - 7 - o, y - o, 5 + 2 * o, 1 + 2 * o, c); rectFill(x + 3 - o, y - o, 5 + 2 * o, 1 + 2 * o, c); rectFill(x - o, y - 7 - o, 1 + 2 * o, 5 + 2 * o, c); rectFill(x - o, y + 3 - o, 1 + 2 * o, 5 + 2 * o, c); }
}
