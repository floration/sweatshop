// Common includes, vector math, random numbers and the per-frame vertex lists everything draws into.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>

static const float PI = 3.14159265f;

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
static inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3 operator*(float s, V3 a) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3& operator+=(V3& a, V3 b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
static inline V3& operator-=(V3& a, V3 b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V3{0, 0, 0}; }
static inline V3 lerp3(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float comp(V3 v, int i) { return i == 0 ? v.x : i == 1 ? v.y : v.z; }
static inline void setComp(V3& v, int i, float f) { if (i == 0) v.x = f; else if (i == 1) v.y = f; else v.z = f; }

static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rndu() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rndu() >> 8) * (1.0f / 16777216.0f); }
static inline float frand2() { return frand() * 2 - 1; }
// a seeded generator for things both sides of a network game must agree on (shotgun pellets)
struct SRng { uint32_t s; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f) * 2 - 1; } };

// angles in radians, pitch positive = up, yaw counter-clockwise from +x (z is up)
static inline V3 angForward(float yaw, float pitch) { return {cosf(pitch) * cosf(yaw), cosf(pitch) * sinf(yaw), sinf(pitch)}; }
static inline V3 angRight(float yaw) { return {sinf(yaw), -cosf(yaw), 0}; }

struct M4 { float m[16]; };
// Vulkan clip space (y down, depth 0..1) from a camera basis. fovX is the horizontal fov a 4:3 screen would get.
static M4 viewProj(V3 eye, V3 f, V3 r, V3 u, float fovX, float aspect, float zn, float zf) {
  float ty = tanf(fovX * PI / 360.0f) * 0.75f, tx = ty * aspect;
  float px = 1 / tx, py = 1 / ty, A = zf / (zf - zn), B = -zf * zn / (zf - zn);
  float rows[4][4] = {{px * r.x, px * r.y, px * r.z, -px * dot(r, eye)},
                      {-py * u.x, -py * u.y, -py * u.z, py * dot(u, eye)},
                      {A * f.x, A * f.y, A * f.z, -A * dot(f, eye) + B},
                      {f.x, f.y, f.z, -dot(f, eye)}};
  M4 M;
  for (int c = 0; c < 4; c++) for (int r_ = 0; r_ < 4; r_++) M.m[c * 4 + r_] = rows[r_][c];
  return M;
}

// ---- vertex lists -------------------------------------------------------------------------------------------------
struct Vtx { float p[3]; float n[3]; float c[4]; float uv[2]; };
static std::vector<Vtx> gW, gFx, gVm, gVmFx, gUi;  // world, glow, view model, view model glow, 2D
// world-space geometry drawn over everything (its own cleared depth, before the view model): the laser's skeleton
static std::vector<Vtx> gTop;
// drawn right after the world with no depth test: over the world, under the player models (the shaft's zig-zags)
static std::vector<Vtx> gZapBg;
// goochie: the menu's grain (font.h uiGrain) on every HUD element too: how strongly ui.frag mixes it into each
// UI pixel this frame (0.12 while playing; 0 on the menu, which gets the full-screen overlay instead)
static float gHudGrain = 0;
// goochie: the UI's one black, the main menu's side-panel black. It never shows fully black: the menu's grain
// overlay (and in a match the same grain mixed into every HUD element) lifts it to ~#0F0F0F with the same
// pattern. Every text shadow and dark panel / slot background uses it, opaque, so they all match the menu.
static const float UI_INK = 0.0f;
// right after gZapBg, the same way but with the effects shader's glow blend (the zig-zag lines, like the beam)
static std::vector<Vtx> gZapFx;
// the direction of each player's killing blow (game.h killPlayer), for the bone burst (skel.h)
static V3 gDeathDir[2];
static int gDeathAt[2] = {-1, -1};  // and what killed them (game.h AT_*)
static V3 gDeathVel[2];
// F3 CHARACTER SHAFT BONES HOLD MS: how long a shaft-killed skeleton flies as one piece before its bones separate
static int gBoneHoldMs = 250;             // and their velocity at that moment, without the killing hit's knockback
// the shaft's zig-zag rings (skel.h zapOutline), set from F3 CHARACTER: how many rings, kinks on the first ring (each
// further ring gets 8 more), violence (kink size and angle jitter, x1 = 1), line thickness (x1 = 1), the first
// ring's gap from the body and the gap between rings (Quake units)
static int gZapRings = 1, gZapKinks = 80;
static float gZapViolence = 4.8f, gZapThick = 0.1f, gZapGap = -10, gZapSpacing = 0;
// F3 CHARACTER GUN FORWARD / RIGHT / UP: the held gun's offset from the hand along the aim (game units)
static V3 gGunOff = {0, 0, 0};
// their colours: the line and the fill each pick from this palette (F3 ZIGZAG LINE / ZIGZAG FILL)
struct ZapCol { const char* name; float c[3]; };
static const ZapCol ZAP_PAL[] = {
  {"WHITE", {1, 1, 1}}, {"BLACK", {0, 0, 0}}, {"GRAY", {0.5f, 0.5f, 0.5f}}, {"RED", {1, 0.08f, 0.08f}},
  {"ORANGE", {1, 0.5f, 0.05f}}, {"YELLOW", {1, 0.92f, 0.1f}}, {"LIME", {0.66f, 1, 0}}, {"GREEN", {0.1f, 0.85f, 0.2f}},
  {"CYAN", {0.1f, 1, 1}}, {"ELECTRIC", {0.35f, 0.75f, 1}}, {"BLUE", {0.15f, 0.25f, 1}}, {"PURPLE", {0.5f, 0.15f, 1}},
  {"MAGENTA", {1, 0.1f, 0.9f}}, {"PINK", {1, 0.5f, 0.75f}}, {"PLASMA", {0.443f, 0.678f, 0.216f}},
  {"ROCKET", {0.937f, 0.227f, 0.047f}},
  {"PLAYER", {1, 1, 1}}, {"ENEMY", {0, 0, 0}},  // (filled in when drawn: your colour, the enemy's colour)
  {"NONE", {0, 0, 0}},                           // (not drawn at all)
  {"SHAFT", {1, 1, 1}},                          // (line only: the shaft's beam itself, shooter's colour glow + core)
};
static const int ZAP_NPAL = (int)(sizeof ZAP_PAL / sizeof ZAP_PAL[0]);
static const int ZAP_PAL_PLAYER = 16, ZAP_PAL_ENEMY = 17, ZAP_PAL_NONE = 18, ZAP_PAL_SHAFT = 19;
static int gZapLineCol = ZAP_PAL_SHAFT, gZapFillCol = ZAP_PAL_NONE;
// F3 ZIGZAG LINE PATH: 0 = a line on every ring, 1 = one line around the fill's outer edge (all rings merged)
static int gZapPath = 1;
// F3 ZIGZAG SPIKES: 0 = spaced evenly along the outline (spiky everywhere), 1 = the old way, evenly by angle
// around the body's middle (wider spikes where the outline is far from it, like the legs)
static int gZapAlgo = 0;
static uint32_t gFrameNo = 0;  // rendered frames so far (main loop; the shaft zap flicker counts these)
static std::vector<Vtx> gSk;                         // textured characters (uv into the model texture)
static V3 gCamPos, gCamR, gCamU, gCamF;

enum { MAT_PLAIN = 0, MAT_TILE = 1, MAT_EMIT = 2, MAT_SKIN = 3 };

static inline void pv(std::vector<Vtx>& v, V3 p, V3 n, const float* c, float u, float w) {
  Vtx x = {{p.x, p.y, p.z}, {n.x, n.y, n.z}, {c[0], c[1], c[2], c[3]}, {u, w}};
  v.push_back(x);
}
// a quad a-b-c-d with one material for every corner (world pipeline)
static void quadM(std::vector<Vtx>& v, V3 a, V3 b, V3 c, V3 d, V3 n, const float* col, float mat, float tile) {
  pv(v, a, n, col, mat, tile); pv(v, b, n, col, mat, tile); pv(v, c, n, col, mat, tile);
  pv(v, a, n, col, mat, tile); pv(v, c, n, col, mat, tile); pv(v, d, n, col, mat, tile);
}
static void boxM(std::vector<Vtx>& v, V3 mn, V3 mx, const float* col, float mat, float tile = 64) {
  V3 p[8];
  for (int i = 0; i < 8; i++) p[i] = {i & 1 ? mx.x : mn.x, i & 2 ? mx.y : mn.y, i & 4 ? mx.z : mn.z};
  quadM(v, p[0], p[2], p[6], p[4], {-1, 0, 0}, col, mat, tile);
  quadM(v, p[1], p[5], p[7], p[3], {1, 0, 0}, col, mat, tile);
  quadM(v, p[0], p[4], p[5], p[1], {0, -1, 0}, col, mat, tile);
  quadM(v, p[2], p[3], p[7], p[6], {0, 1, 0}, col, mat, tile);
  quadM(v, p[0], p[1], p[3], p[2], {0, 0, -1}, col, mat, tile);
  quadM(v, p[4], p[6], p[7], p[5], {0, 0, 1}, col, mat, tile);
}
// box along arbitrary unit axes ax, ay, az around c with half sizes
static void oboxM(std::vector<Vtx>& v, V3 c, V3 ax, V3 ay, V3 az, float hx, float hy, float hz, const float* col, float mat) {
  V3 p[8];
  for (int i = 0; i < 8; i++) p[i] = c + ax * (i & 1 ? hx : -hx) + ay * (i & 2 ? hy : -hy) + az * (i & 4 ? hz : -hz);
  quadM(v, p[0], p[2], p[6], p[4], -ax, col, mat, 0);
  quadM(v, p[1], p[5], p[7], p[3], ax, col, mat, 0);
  quadM(v, p[0], p[4], p[5], p[1], -ay, col, mat, 0);
  quadM(v, p[2], p[3], p[7], p[6], ay, col, mat, 0);
  quadM(v, p[0], p[1], p[3], p[2], -az, col, mat, 0);
  quadM(v, p[4], p[6], p[7], p[5], az, col, mat, 0);
}
// glow sprite facing the camera
static void sprite(std::vector<Vtx>& v, V3 p, float s, float r, float g, float b, float a) {
  float c[4] = {r, g, b, a};
  V3 R = gCamR * s, U = gCamU * s, n = -gCamF;
  pv(v, p - R - U, n, c, 0, 0); pv(v, p + R - U, n, c, 1, 0); pv(v, p + R + U, n, c, 1, 1);
  pv(v, p - R - U, n, c, 0, 0); pv(v, p + R + U, n, c, 1, 1); pv(v, p - R + U, n, c, 0, 1);
}
// one continuous camera-facing ribbon through n points: every joint is shared by the segments either side of it
// (its side vector is set from both neighbours), so there are no gaps or doubled-up overlaps along the line.
// Half width and colour run from w0/c0 at p[0] to w1/c1 at p[n-1].
// how visible an effect is at p: fades to nothing right in front of the camera, so a projectile you just fired
// doesn't cover your view (full strength from ~110 units)
static float camFade(V3 p) {
  float k = (len(p - gCamPos) - 12) / 100;
  k = k < 0 ? 0 : k > 1 ? 1 : k;
  return k * k * (3 - 2 * k);
}
static void ribbon(std::vector<Vtx>& v, const V3* p, int n, float w0, float w1, const float* c0, const float* c1,
                   bool nearFade = false) {
  if (n < 2) return;
  V3 nrm = -gCamF;
  V3 prevL = {0, 0, 0}, prevR = {0, 0, 0}; float prevC[4] = {0, 0, 0, 0};
  V3 lastSide = gCamU;
  for (int i = 0; i < n; i++) {
    V3 tng = p[i < n - 1 ? i + 1 : i] - p[i > 0 ? i - 1 : i];
    V3 side = cross(tng, gCamPos - p[i]);
    if (len(side) < 1e-4f) side = lastSide; else side = norm(side);
    if (dot(side, lastSide) < 0 && i > 0) side = side * -1.0f;  // keep the strip from twisting
    lastSide = side;
    float t = (float)i / (n - 1);
    float w = w0 + (w1 - w0) * t;
    float c[4];
    for (int k = 0; k < 4; k++) c[k] = c0[k] + (c1[k] - c0[k]) * t;
    if (nearFade) c[3] *= camFade(p[i]);
    V3 L = p[i] - side * w, R = p[i] + side * w;
    if (i > 0) {
      pv(v, prevL, nrm, prevC, 0.5f, 0); pv(v, L, nrm, c, 0.5f, 0); pv(v, R, nrm, c, 0.5f, 1);
      pv(v, prevL, nrm, prevC, 0.5f, 0); pv(v, R, nrm, c, 0.5f, 1); pv(v, prevR, nrm, prevC, 0.5f, 1);
    }
    prevL = L; prevR = R; memcpy(prevC, c, sizeof c);
  }
}
// the same ribbon drawn solid (opaque, unlit emissive world geometry): w is a constant half width; lift pulls it
// toward the camera so a core strip drawn over a wider one never z-fights with it
static void ribbonSolid(const V3* p, int n, float w, const float* c, float lift = 0, std::vector<Vtx>* dst = nullptr) {
  if (n < 2) return;
  static std::vector<V3> q;
  q.resize(n);
  for (int i = 0; i < n; i++) q[i] = lift > 0 ? p[i] + norm(gCamPos - p[i]) * lift : p[i];
  float cc[4] = {c[0], c[1], c[2], 1};
  std::vector<Vtx>& v = dst ? *dst : gW;  // (dst: e.g. gTop, drawn over everything)
  size_t s = v.size();
  ribbon(v, q.data(), n, w, w, cc, cc);
  for (size_t i = s; i < v.size(); i++) { v[i].uv[0] = (float)MAT_EMIT; v[i].uv[1] = 0; }
}
// glowing line from a to b, w = half width
static void beam(std::vector<Vtx>& v, V3 a, V3 b, float w, float r, float g, float bl, float al) {
  float c[4] = {r, g, bl, al};
  V3 d = b - a;
  V3 side = norm(cross(d, gCamPos - (a + b) * 0.5f));
  if (len(side) < 0.5f) side = gCamU;
  side = side * w;
  V3 n = -gCamF;
  pv(v, a - side, n, c, 0.5f, 0); pv(v, b - side, n, c, 0.5f, 0); pv(v, b + side, n, c, 0.5f, 1);
  pv(v, a - side, n, c, 0.5f, 0); pv(v, b + side, n, c, 0.5f, 1); pv(v, a + side, n, c, 0.5f, 1);
}
