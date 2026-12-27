// world.h - the endless mountain. One analytic height function: a slope that falls towards +z forever, a groomed run that
// meanders down a valley, walls that climb into wild forest on both sides, mogul fields, and kickers built on the run.
// Everything on it (trees, rocks, snowmen, slalom flags, a chairlift, cabins) is placed by hashing grid cells, so the
// mountain is the same every time you look at the same place and costs nothing to store.
#pragma once
#include "base.h"
#include "tune.h"
#include <unordered_map>

static u32 g_seed = 1;
static inline float h01(int x, int z, u32 s) { return (hash2(x, z, s * 2654435761u ^ g_seed) & 0xffffff) / 16777216.0f; }
static float vn2(float x, float z, u32 s) {
    float fx = floorf(x), fz = floorf(z); int xi = (int)fx, zi = (int)fz; float tx = x - fx, tz = z - fz; tx = tx * tx * (3 - 2 * tx); tz = tz * tz * (3 - 2 * tz);
    return lerpf(lerpf(h01(xi, zi, s), h01(xi + 1, zi, s), tx), lerpf(h01(xi, zi + 1, s), h01(xi + 1, zi + 1, s), tx), tz);
}
static float vn1(float x, u32 s) { float fx = floorf(x); int xi = (int)fx; float t = x - fx; t = t * t * (3 - 2 * t); return lerpf(h01(xi, 0, s), h01(xi + 1, 0, s), t); }
static float fbm2(float x, float z, u32 s, int oct) { float a = 0.5f, t = 0, n = 0; for (int i = 0; i < oct; i++) { n += vn2(x, z, s + i * 101) * a; t += a; x *= 2.03f; z *= 2.03f; a *= 0.5f; } return n / t; }

#include "mountains.h"
// what the sliders come to on this mountain (a macro never expands itself, so inside each one the slider's own value is meant)
#define T_PATHA1 (T_PATHA1 * MT.bend)
#define T_PATHA2 (T_PATHA2 * MT.bend)
#define T_PATHA3 (T_PATHA3 * MT.bend)
#define T_SLOPE (T_SLOPE * MT.slope)
#define T_ROLL (T_ROLL * MT.roll)
#define T_VALLEY (T_VALLEY * MT.valley)
#define T_TREES (T_TREES * MT.trees)
#define T_RUNW (T_RUNW * MT.runw)
#define T_KICKERS (T_KICKERS * MT.kick)
#define T_KICKH (T_KICKH * MT.kickH)
#define T_ROLLERS (T_ROLLERS * MT.rollers)
#define T_GATES (T_GATES * MT.gates)
#define T_RAILS (T_RAILS * MT.rails)
#define T_ZONEUNLOCK (T_ZONEUNLOCK * MT.unlock)

// the run: big sweeping bends with tighter S-bends laid over them (the tightest term fades in over the first 150 m)
static float pathLo(float z) { float o = (g_seed % 97) * 0.37f; return T_PATHA1 * sinf(z / T_PATHW1 + o) - T_PATHA1 * sinf(o); }
static float pathX(float z) {
    float o = (g_seed % 97) * 0.37f, w = smooth(0, 150, z);
    return pathLo(z) + T_PATHA2 * sinf(z / T_PATHW2 + 1.3f + o) - T_PATHA2 * sinf(1.3f + o) + w * T_PATHA3 * sinf(z / T_PATHW3 + 0.4f + o * 2);
}
// how hard the run is bending at z (its second derivative: + is bending towards +x)
static float pathC(float z) {
    float o = (g_seed % 97) * 0.37f, w = smooth(0, 150, z);
    return -T_PATHA1 / (T_PATHW1 * T_PATHW1) * sinf(z / T_PATHW1 + o) - T_PATHA2 / (T_PATHW2 * T_PATHW2) * sinf(z / T_PATHW2 + 1.3f + o) - w * T_PATHA3 / (T_PATHW3 * T_PATHW3) * sinf(z / T_PATHW3 + 0.4f + o * 2);
}

// ---------------------------------------------------------------- zones: the mountain changes character every few hundred metres
// open slopes, deep woods (trees on the run, logs to hop), a rockfield (boulders everywhere, rough ground), the rollers
// (big waves and extra kickers) and a village (cabins both sides, lamp posts). Neighbouring stretches blend into each other.
enum { Z_OPEN, Z_WOODS, Z_ROCKY, Z_HILLY, Z_VILLAGE, Z_COUNT };
static const char* ZONE_NAMES[Z_COUNT] = { "OPEN SLOPES", "THE DEEP WOODS", "ROCKFIELD", "THE ROLLERS", "VILLAGE" };
// the kinds of mountain open up as you get further down: woods first, then the rockfield, the rollers, the village
// (which kinds, and in what order, is up to the mountain: MT.z. In here a kind is its place in that list, 0 for open)
static int zoneKinds(int s) { return 1 + tmin(MT.nz - 1, (int)floorf(s * T_ZONELEN / 1000.0f / tmax(0.1f, T_ZONEUNLOCK))); }
static int zoneRaw(int s) { if (s <= 0) return 0; u32 h = hash2(s, 17, 4242u ^ g_seed); int n = zoneKinds(s);
    if (n > 1 && zoneKinds(s - 1) < n) return n;   // each new kind shows up the moment it unlocks
    return h01(s, 18, 4243) < 0.16f ? 0 : 1 + (int)(h % n); }
static int zoneOfSeg(int s) { int a = zoneRaw(s); int n = zoneKinds(s); if (a && a == zoneRaw(s - 1)) a = n > 1 ? 1 + (a % n) : 0; return a ? MT.z[a - 1] : Z_OPEN; }
static float zoneK(float z, int k) {
    float f = z / tmax(T_ZONELEN, 50.0f), fs = floorf(f), t = f - fs; int s = (int)fs;
    float b = smooth(0.84f, 1.0f, t), w = (zoneOfSeg(s) == k ? 1 - b : 0) + (zoneOfSeg(s + 1) == k ? b : 0);
    return k == Z_OPEN ? w * T_ZONEMIX + (1 - T_ZONEMIX) : w * T_ZONEMIX;
}
static int zoneAt(float z) { int best = 0; float bw = -1; for (int k = 0; k < Z_COUNT; k++) { float w = zoneK(z, k); if (w > bw) { bw = w; best = k; } } return best; }

// ---------------------------------------------------------------- kickers: a quadratic ramp that ends in a lip, then falls away
static const float KSEG = 150;
struct Kicker { float x, z, w, L, H; };
// the run is also cut into 300 m slots, and some of those are slalom courses: no kickers in there (never in the rollers).
// The first slot always is one, so you meet the gates straight away
static const float FSEG = KSEG * 2;
static bool siteTaken(int k) { const Site& s = siteOf(k); return s.kind && !(HOLLOW && k > 1 && s.ch != CH_RIVER); }   // no room for kickers and rails (in the hollow glacier they're down there with you)
static bool slalomSlot(int s) { if (s < 0 || T_GATES <= 0) return false; if (s == 0) return true; if (HOLLOW) return s > 1 && siteOf(s).ch == CH_PIPE; if (siteOf(s).kind) return false; return h01(s, 31, 801) < T_GATES && zoneK((s + 0.5f) * FSEG, Z_HILLY) < 0.3f; }
// A railway has one of its own just before the track, down the middle of the run: the hill there falls faster than anybody can jump,
// so without it there was no getting over a train. Beside it the snow stays low, for whoever would rather brake or go round
static const float RAMPZ = 9, RAMPL = 21, RAMPH = 3.0f, RAMPW = 6.5f;
static bool kickerOf(int k, Kicker& o) {
    if (k >= 1) { const Site& s = siteOf(k >> 1); if (s.kind == H_RAIL) { if (k & 1) return false; o.z = s.z - RAMPZ; o.x = pathX(o.z); o.w = RAMPW; o.L = RAMPL; o.H = RAMPH; return true; } }
    if (k < 1 || siteTaken(k >> 1) || slalomSlot(k >> 1)) return false; float a = h01(k, 7, 501), b = h01(k, 9, 502), c = h01(k, 11, 503);
    if (a < 1 - T_KICKERS && !(zoneK(k * KSEG + 70, Z_HILLY) > 0.5f && a > 0.15f)) return false;   // the rollers get nearly all of theirs
    o.z = k * KSEG + 30 + b * 80; o.x = pathX(o.z) + (c - 0.5f) * 14; o.w = 5 + a * 3; o.L = (15 + b * 5) * sqrtf(T_KICKH); o.H = (2.4f + a * 2.0f) * T_KICKH; return true;
}
static float kickerAdd(float x, float z) {
    int k = (int)floorf((z - 30) / KSEG); float best = 0;
    for (int kk = k - 1; kk <= k + 1; kk++) {
        Kicker K; if (!kickerOf(kk, K)) continue;
        float s = z - K.z; if (s < -K.L || s > 7) continue;
        float e = fabsf(x - K.x); float wm = 1 - smooth(K.w, K.w + 2.5f, e); if (wm <= 0) continue;
        float v = s <= 0 ? K.H * ((s + K.L) / K.L) * ((s + K.L) / K.L) : K.H * (1 - s / 7) * (1 - s / 7);
        best = tmax(best, v * wm);
    }
    return best;
}

// ---------------------------------------------------------------- the ground
// landH: the slope as if no gorge had ever been cut into it. rawH: the snow and rock itself. groundH: what holds you up (bridges too)
static float landHk(float x, float z, bool kick) {   // kick: with the kickers
    const Site& site = siteAt(z); const float zs = slopeZ(site, z);
    float base = -T_SLOPE * zs - 26 * vn1(zs / 240.0f, 11);
    float px = pathX(z), dx = x - px, adx = fabsf(dx);
    float valley = adx < 110 ? T_VALLEY * dx * dx : T_VALLEY * 110 * 110 + T_VALLEY * 220 * 85 * (1 - expf(-(adx - 110) / 85));   // the walls roll over into ridges, so the mountains beyond can be seen
    if (adx > 80) valley += smooth(80, 230, adx) * 46 * (vn2(x / 95.0f, z / 95.0f, 61) - 0.5f);
    // every shape on the run is long enough to read and ride at 130 km/h: nothing short that only rattles you
    float roll = T_ROLL * fbm2(x / 80.0f, z / 80.0f, 21, 2);
    float bank = -T_BANK * pathC(z) * 18 * tanhf(dx / 18);   // the outside of every bend is built up, so you lean on it and it carries you round
    float wild = 16 * fbm2(x / 38.0f, z / 38.0f, 31, 3) * smooth(24, 70, adx);
    float mog = T_MOGUL * sinf(x * 0.36f) * sinf(z * 0.28f) * smooth(0.55f, 0.72f, vn1(z / 110.0f, 41)) * (1 - smooth(12, 22, adx));
    float hilly = zoneK(z, Z_HILLY), rocky = zoneK(z, Z_ROCKY), zone = 0;
    if (hilly > 0) zone += hilly * T_ROLLERS * (sinf(z / 13.0f + 0.3f * sinf(x / 23.0f)) + 0.2f * sinf(z / 21.0f + x / 15.0f));   // long waves across the run: hit the crests fast and they throw you
    if (rocky > 0) zone += rocky * 2.4f * (vn2(x / 18.0f, z / 18.0f, 51) - 0.5f);                                               // broken, lumpy ground
    const float ramp = kick ? kickerAdd(x, z) : 0;
    float rest = valley + bank + roll + wild + mog + zone + ramp;
    if (site.kind) { const float c = siteCalm(site, x, z, adx); rest = lerpf(rest, T_ROLL * 0.5f, c); if (site.kind == H_RAIL) rest += c * ramp; if (HOLLOW) rest += c * (0.7f * bank + 0.8f * zone + ramp); }   // (down there the floor still has a life of its own)
    if (site.kind == H_CAVE) rest += caveLift(site, z, adx);
    return base + rest;
}
static float landH(float x, float z) { return landHk(x, z, true); }
static float caveY(float z) { return landHk(pathX(z), z, false); }   // the middle of a cave's floor
static bool caveSolid(const vec3& p) {   // inside its ice: the walls, the roof, a pillar
    const Site* s = caveIn(p.z); if (!s) return false; const float u = p.x - pathX(p.z), W = caveW(*s, p.z); if (fabsf(u) > W + 6) return false;
    const float y = p.y - caveY(p.z), H = caveH(*s, p.z); if (y < -2 || y > caveRoof(u, W, H)) return false; if (y > caveCeil(u, W, H)) return !caveHole(*s, p.z, u);
    if (HOLLOW || fabsf(p.z - s->z) < 38) for (int i = 0; i < CPILLARS; i++) { const Pillar q = cavePillar(*s, i); if ((p.x - q.x) * (p.x - q.x) + (p.z - q.z) * (p.z - q.z) < q.r * q.r) return true; } return false;
}
// keeps whoever is at p inside a cave: 1 touched a wall, 2 the ceiling, 4 a pillar. r: how wide they are, tall: how tall, into: how fast
// they went into it. For the last 45 m before the mouth the way narrows towards it, so nobody arrives beside it or above it
static int caveHold(vec3& p, vec3& v, float r, float tall, float& into) {
    into = 0; const Site& s = siteAt(p.z); const float dz = p.z - s.z, front = p.z - s.ca + (s.ja ? 1000.0f : 0.0f); if (s.kind != H_CAVE || front < -45 || (!s.jb && p.z > s.cb)) return 0; int hit = 0;
    const float f = clampf(-front / 45, 0, 1), px = pathX(p.z), W = caveW(s, p.z), H = caveH(s, p.z), lim = W - 1.0f - r + 34 * f; float u = p.x - px;
    if (fabsf(u) > lim) { const float sg = u > 0 ? 1.0f : -1.0f, dp = (pathX(p.z + 0.5f) - pathX(p.z - 0.5f)); const vec3 out = norm(V(-sg, 0, sg * dp)); const float vi = dot(v, out); if (vi < 0) { into = -vi; v = v - out * vi; } u = sg * lim; p.x = px + u; hit |= 1; }
    const float top = caveY(p.z) + (f > 0 ? H * 0.8f : caveCeil(u, W, H)) - tall + 30 * f; if (p.y > top) { p.y = top; const float vy = -0.44f * tmax(v.z, 0.0f) - 1; if (v.y > vy) { into = tmax(into, v.y - vy); v.y = vy; } hit |= f > 0 ? 0 : 2; }
    if (HOLLOW || fabsf(dz) < 38) for (int i = 0; i < CPILLARS; i++) { const Pillar q = cavePillar(s, i); const float dx = p.x - q.x, dzz = p.z - q.z, d = sqrtf(dx * dx + dzz * dzz), rr = q.r + r; if (d >= rr) continue; const vec3 out = d > 1e-3f ? V(dx / d, 0, dzz / d) : V(1, 0, 0); p.x += out.x * (rr - d + 0.03f); p.z += out.z * (rr - d + 0.03f); const float vi = dot(v, out); if (vi < 0) { into = -vi; v = v - out * vi; } hit |= 4; }
    return hit;
}
static float rawH(float x, float z) { const Site& s = siteAt(z); const float h = landH(x, z); return s.kind == H_BRIDGE ? h - gorgeCut(s, x, z) : h; }
static float groundH(float x, float z) { const float h = rawH(x, z); float y; return deckAt(x, z, y) && y > h ? y : h; }
static bool inGorge(float x, float y, float z) { const Site& s = siteAt(z); return s.kind == H_BRIDGE && fabsf(z - s.z) < GORGEW + 3 && gorgeCut(s, x, z) > 1.2f && y < landH(x, z) - 1.2f; }   // over the edge, and below it
static vec3 groundN(float x, float z) {
    const float e = 0.35f;
    return norm(V(-(groundH(x + e, z) - groundH(x - e, z)) / (2 * e), 1, -(groundH(x, z + e) - groundH(x, z - e)) / (2 * e)));
}
static vec3 rawN(float x, float z) { const float e = 0.35f; return norm(V(-(rawH(x + e, z) - rawH(x - e, z)) / (2 * e), 1, -(rawH(x, z + e) - rawH(x, z - e)) / (2 * e))); }
// the rendered surface: groundH sampled on the 2.5 m grid and split into the same two triangles the mesh uses
static const float GC = 2.5f;
static float meshH(float x, float z) {
    float gx = x / GC, gz = z / GC, fx0 = floorf(gx), fz0 = floorf(gz), fx = gx - fx0, fz = gz - fz0;
    float x0 = fx0 * GC, z0 = fz0 * GC, ha = rawH(x0, z0), hd = rawH(x0 + GC, z0 + GC), y, h;
    if (fx >= fz) { float hb = rawH(x0 + GC, z0); h = ha + (hb - ha) * fx + (hd - hb) * fz; }
    else { float hc = rawH(x0, z0 + GC); h = ha + (hd - hc) * fx + (hc - ha) * fz; }
    return deckAt(x, z, y) && y > h ? y : h;
}
static float forestP(float x, float z) {
    float adx = fabsf(x - pathX(z)), woods = zoneK(z, Z_WOODS), rocky = zoneK(z, Z_ROCKY), vil = zoneK(z, Z_VILLAGE);
    float edge = T_RUNW * (1 - 0.3f * woods + 0.6f * vil);
    float p = (0.025f + 0.11f * woods) * T_TREES / 0.88f + T_TREES * smooth(edge, edge + T_FORESTEDGE * (1 - 0.5f * woods), adx);
    return p * (1 - 0.55f * rocky);
}

// ---------------------------------------------------------------- the chairlift: straight runs between stations, pylons every 45 m
// the lift follows only the big bends, far enough up the valley side that the S-bends never reach it
static float liftX(float z) { float o = (g_seed % 97) * 0.37f, k = 52 + T_PATHA2 - T_PATHA2 * sinf(1.3f + o) + T_RUNW - 17; float s = floorf(z / 200), t = z / 200 - s; return lerpf(pathLo(s * 200) + k, pathLo((s + 1) * 200) + k, t); }
static const float PYL = 45, PYLH = 12;

// ---------------------------------------------------------------- cabins
struct Cabin { float x, z, y, hw, hd, rot; };
static bool cabinAt(int cx, int cz, Cabin& c) {
    if (cx != 0 && cx != 1) return false;   // cabins only along the run: column 0 everywhere, column 1 (the other side) in villages
    float z = (cz + 0.5f) * 70 + (h01(0, cz, 902) - 0.5f) * 30, vil = zoneK(z, Z_VILLAGE);
    if (cx == 1 && vil < 0.5f) return false;
    if (h01(cx, cz, 901) > 0.32f + 0.68f * vil) return false;
    float side = h01(0, cz, 903) < 0.5f ? -1.0f : 1.0f; if (cx == 1) { side = -side; z += 20; }
    float x = pathX(z) + side * (vil > 0.5f ? 25 + h01(cx, cz, 904) * 5 : 31 + h01(cx, cz, 904) * 10);
    if (fabsf(x - liftX(z)) < 12 || siteBusy(z, 12)) return false;
    c.x = x; c.z = z; c.hw = 3.0f; c.hd = 3.8f; c.rot = 0; c.y = groundH(x, z); return true;
}
static bool cabinNear(float x, float z, Cabin& out, float margin) {
    int cz = (int)floorf(z / 70);
    for (int k = cz - 1; k <= cz + 1; k++) for (int cx = 0; cx < 2; cx++) { Cabin c; if (cabinAt(cx, k, c) && fabsf(x - c.x) < c.hw + margin && fabsf(z - c.z) < c.hd + margin) { out = c; return true; } }
    return false;
}
// ---------------------------------------------------------------- things that cross high over the run: telephone wires, another lift, a power line
enum { OV_PHONE, OV_LIFT, OV_POWER };
static const float OVS = 260;
struct Over { bool valid, has; int k; u32 seed, id; int kind, n; float z0, m; vec3 p[8]; float h[8]; };   // p: the foot of each pole, left to right; h: how tall it is
static Over g_over[32];
static const Over& overOf(int k) {
    Over& o = g_over[k & 31]; if (o.valid && o.k == k && o.seed == g_seed) return o;
    o.valid = true; o.has = false; o.k = k; o.seed = g_seed; o.n = 0; if (k < 1 || h01(k, 1, 841) >= T_OVER) return o;
    o.id = hash2(k, 2, 842); const float a = h01(k, 3, 843); o.kind = a < 0.45f ? OV_PHONE : a < 0.80f ? OV_LIFT : OV_POWER;
    if (zoneK((k + 0.5f) * OVS, Z_VILLAGE) > 0.3f) o.kind = OV_PHONE;
    static const float U[3][8] = { { -100, -62, -24, 24, 62, 100 }, { -133, -80, -27, 27, 80, 133 }, { -205, -145, -85, -27, 27, 85, 145, 205 } }; const int N = o.kind == OV_POWER ? 8 : 6;
    o.m = (h01(k, 4, 844) - 0.5f) * (o.kind == OV_PHONE ? 0.8f : 0.5f);   // it crosses at a slant
    for (int tries = 0; tries < 5 && !o.has; tries++) {
        o.z0 = (k + 0.15f + 0.5f * h01(k, 5, 845)) * OVS + tries * 17; o.n = 0; bool ok = !siteBusy(o.z0, 70), right = false;
        for (int i = 0; i < N && ok; i++) {
            const float u = U[o.kind][i], z = o.z0 + o.m * u, lx = liftX(z); float x = pathX(z) + u, h = o.kind == OV_PHONE ? 9.5f : o.kind == OV_LIFT ? 15.0f : 24.0f;
            if (o.kind == OV_PHONE) { if (x > lx - 8) break; }   // the wires stop short of the chairlift; the tall ones go over it
            else { if (fabsf(x - lx) < 10) x = lx + 12; if (o.kind == OV_LIFT) h = i == 0 || i == N - 1 ? 6.5f : fabsf(x - lx) < 40 ? 19.0f : h; }
            Cabin c; if (cabinNear(x, z, c, 3)) ok = false;
            o.p[o.n] = V(x, groundH(x, z), z); o.h[o.n++] = h; if (u > 0) right = true;
        }
        o.has = ok && right;
    }
    return o;
}
template<class F> static void forOvers(float z0, float z1, F f) { for (int k = (int)floorf(z0 / OVS); k <= (int)floorf(z1 / OVS); k++) { const Over& o = overOf(k); if (o.has) f(o); } }
// a strip is cut through the trees under it
static bool overNear(float x, float z) {
    bool hit = false; const float u = x - pathX(z);
    forOvers(z - 2 * OVS, z + OVS, [&](const Over& o) { const float reach = o.kind == OV_POWER ? 212.0f : o.kind == OV_LIFT ? 142.0f : 104.0f; if (fabsf(u) < reach && fabsf(z - o.z0 - o.m * u) < (o.kind == OV_PHONE ? 2.8f : 6.0f)) hit = true; });
    return hit;
}
// village lamp posts along both edges of the run
static const float LAMPS = 19;
struct Lamp { float x, y, z; };
static bool lampAt(int k, int side, Lamp& l) {
    float z = k * LAMPS + (side > 0 ? 9.5f : 0); if (zoneK(z, Z_VILLAGE) < 0.55f || siteBusy(z, 3)) return false;
    l.x = pathX(z) + side * 12.5f; l.z = z; l.y = groundH(l.x, l.z); return true;
}
// ---------------------------------------------------------------- slalom gates and grind rails, worked out once per slot
struct Gate { float x, z; };                                   // go between the poles, GATEW either side of x
struct Rail { float x, z, dx, dz, len; u32 id; };              // starts at x,z and runs len metres along the unit direction dx,dz
struct Feature { bool valid; int k; u32 seed; int nGate, nRail; Gate g[6]; Rail r[2]; };
static const float GATEW = 2.9f, RAILH = 0.75f; static const int GATES = 6;
static Feature g_feat[32];
static const Feature& featureOf(int k) {
    Feature& f = g_feat[k & 31]; if (f.valid && f.k == k && f.seed == g_seed) return f;
    f.valid = true; f.k = k; f.seed = g_seed; f.nGate = f.nRail = 0; if (k < 0 || siteTaken(k)) return f;
    if (slalomSlot(k)) {   // six gates, swinging from one side of the run to the other
        float s = h01(k, 32, 802) < 0.5f ? -1.0f : 1.0f;
        for (int i = 0; i < GATES; i++) { Gate& g = f.g[f.nGate++]; g.z = k * FSEG + 72 + i * 40; g.x = pathX(g.z) + s * (3.2f + 1.6f * h01(k, 33 + i, 803)); s = -s; }
        return f;
    }
    for (int h = 0; h < 2; h++) {   // a rail in each half, after the kicker if there is one, and only where it fits before the next
        int kk = k * 2 + h; if (h01(kk, 41, 811) > T_RAILS) continue; Kicker K; bool ramp = kickerOf(kk, K);
        float L = 26 + 14 * h01(kk, 42, 812), z = ramp ? K.z + 42 : kk * KSEG + 45 + 45 * h01(kk, 43, 813); if (z < 90) continue;
        Kicker K2; if (kickerOf(kk + 1, K2) && K2.z - K2.L - 12 < z + L) continue;
        float off = (h01(kk, 44, 814) - 0.5f) * 9; Rail& r = f.r[f.nRail++]; r.x = pathX(z) + off; r.z = z;
        float ex = pathX(z + L) + off - r.x, l = sqrtf(ex * ex + L * L); r.dx = ex / l; r.dz = L / l; r.len = l; r.id = hash2(kk, 45, 815);
    }
    return f;
}
// a rail follows the snow under it; its first few metres ramp up from the ground, so you can just ski onto it
static float railY(const Rail& r, float u) { return groundH(r.x + r.dx * u, r.z + r.dz * u) + 0.06f + RAILH * smooth(0, 5, u); }
static void railUV(const Rail& r, float x, float z, float& u, float& lat) { float ax = x - r.x, az = z - r.z; u = ax * r.dx + az * r.dz; lat = ax * r.dz - az * r.dx; }
template<class F> static void forFeatures(float z0, float z1, F f) { for (int k = (int)floorf(z0 / FSEG); k <= (int)floorf(z1 / FSEG); k++) f(featureOf(k)); }
// kept free of trees, rocks and logs
static bool featureNear(float x, float z) {
    bool hit = false;
    forFeatures(z - 20, z + 20, [&](const Feature& f) {
        for (int i = 0; i < f.nGate; i++) if (fabsf(z - f.g[i].z) < 13 && fabsf(x - f.g[i].x) < 5) hit = true;
        for (int i = 0; i < f.nRail; i++) { float u, l; railUV(f.r[i], x, z, u, l); if (u > -18 && u < f.r[i].len + 18 && fabsf(l) < 3.4f) hit = true; }
    });
    return hit;
}
static bool pillarRoom(float x, float z) {
    if (z < SSEG + 130) return false; if (featureNear(x - 1.5f, z) || featureNear(x + 1.5f, z)) return false;
    const int k = (int)floorf((z - 30) / KSEG); for (int kk = k - 1; kk <= k + 1; kk++) { Kicker K; if (kickerOf(kk, K) && z > K.z - K.L - 25 && z < K.z + 45 && fabsf(x - K.x) < K.w + 4) return false; } return true;
}
// chevron boards on the outside of the sharp bends, pointing the way round
static const float SIGNS = 15;
struct Sign { float x, y, z, side; u32 id; };                  // side: which edge it stands on; it points the other way
static bool signAt(int k, Sign& s) {
    float z = k * SIGNS + 6, c = pathC(z); if (z < 60 || fabsf(c) < 0.0040f) return false; if (zoneK(z, Z_VILLAGE) > 0.4f || siteBusy(z, 4)) return false;
    s.side = c > 0 ? -1.0f : 1.0f; s.z = z; s.x = pathX(z) + s.side * 15.5f; s.y = groundH(s.x, z); s.id = hash2(k, 77, 820); return true;
}
// fallen logs lying across the run in the woods: jump them or go round
struct Log { float x, y, z, yaw, half, r; u32 id; };
static const float LOGS = 62;
static std::vector<int> g_brokenLogs;   // logs you've smashed through this run (by slot), gone for good
static bool logAt(int k, Log& g) {
    float z = k * LOGS + 23 + (h01(k, 3, 951) - 0.5f) * 14; if (zoneK(z, Z_WOODS) < 0.6f || h01(k, 4, 952) > 0.7f || siteBusy(z, 40)) return false;
    for (int b : g_brokenLogs) if (b == k) return false;
    g.z = z; g.x = pathX(z) + (h01(k, 5, 953) - 0.5f) * 14; g.yaw = (h01(k, 6, 954) - 0.5f) * 0.7f; g.half = 3.0f + 2.5f * h01(k, 7, 955); g.r = 0.38f + 0.12f * h01(k, 8, 956);
    for (int i = -1; i <= 1; i++) if (featureNear(g.x + i * g.half, g.z)) return false;   // not across a gate or a rail
    g.y = groundH(g.x, g.z); g.id = hash2(k, 9, 957); return true;
}

// ---------------------------------------------------------------- trees
static const float TC = 6.5f;
struct Tree { float x, y, z, h, r; int kind; u32 id; };
static bool clearZone(float x, float z) {
    float adx = fabsf(x - pathX(z));
    if (z > -60 && z < 70 && adx < 26) return true;
    if (siteClear(x, z) || fabsf(x - liftX(z)) < 6.5f || overNear(x, z)) return true;
    int k = (int)floorf((z - 30) / KSEG);
    for (int kk = k - 1; kk <= k + 1; kk++) { Kicker K; if (kickerOf(kk, K) && z > K.z - K.L - 14 && z < K.z + 30 && fabsf(x - K.x) < K.w + 6) return true; }
    Cabin c; if (cabinNear(x, z, c, 3.5f)) return true;
    return featureNear(x, z);
}
static bool treeAt(int cx, int cz, Tree& t) {
    u32 s = hash2(cx, cz, 77u ^ g_seed) | 1u;
    float f1 = rnd01(s), f2 = rnd01(s), f3 = rnd01(s), f4 = rnd01(s), f5 = rnd01(s);
    float x = (cx + 0.1f + 0.8f * f1) * TC, z = (cz + 0.1f + 0.8f * f2) * TC;
    if (f3 >= forestP(x, z)) return false;
    if (clearZone(x, z)) return false;
    t.x = x; t.z = z; t.h = 6 + 9 * f4 * f4 + 2 * f5; t.kind = f5 < 0.1f ? 1 : 0; t.r = 0.38f + t.h * 0.015f; t.y = groundH(x, z); t.id = s; return true;
}
// placing a tree asks a lot of questions, so the answer for each cell is kept in a ring cache around wherever you are
struct TreeSlot { int cx, cz; bool valid, has; Tree t; };
static TreeSlot g_treeCache[128 * 128];
static bool treeAtC(int cx, int cz, Tree& t) {
    TreeSlot& s = g_treeCache[((cz & 127) << 7) | (cx & 127)];
    if (!s.valid || s.cx != cx || s.cz != cz) { s.valid = true; s.cx = cx; s.cz = cz; s.has = treeAt(cx, cz, s.t); }
    if (s.has) t = s.t; return s.has;
}
// trees that have been shot, chopped, blown up or skied through: they topple over and stop being in the way
struct Felled { float x, z, h; vec3 dir; float t; bool landed; bool wild = false; };   // wild: the mountain brought it down (a quake, a fire), so it can land on you
static std::unordered_map<u32, Felled> g_felled;
static std::unordered_map<u32, float> g_treeDmg;
// standing trees only, unless withFelled (the drawing wants the fallen ones too)
template<class F> static void forTrees(float x, float z, float rad, F f, bool withFelled = false) {
    int x0 = (int)floorf((x - rad) / TC), x1 = (int)floorf((x + rad) / TC), z0 = (int)floorf((z - rad) / TC), z1 = (int)floorf((z + rad) / TC);
    bool any = !g_felled.empty();
    for (int cz = z0; cz <= z1; cz++) for (int cx = x0; cx <= x1; cx++) { Tree t; if (treeAtC(cx, cz, t) && (withFelled || !any || !g_felled.count(t.id))) f(t); }
}

// ---------------------------------------------------------------- undergrowth: saplings, bare shrubs, dead grass, stumps. Nothing solid
static const float UC = 4.5f;
struct Bush { float x, y, z, s; int kind; u32 id; };           // kind 0 sapling, 1 shrub, 2 grass, 3 stump
struct BushSlot { int cx, cz; bool valid, has; Bush b; };
static BushSlot g_bushCache[64 * 64];
static bool bushAt(int cx, int cz, Bush& b) {
    u32 s = hash2(cx, cz, 909u ^ g_seed) | 1u; float f1 = rnd01(s), f2 = rnd01(s), f3 = rnd01(s), f4 = rnd01(s), f5 = rnd01(s);
    float x = (cx + f1) * UC, z = (cz + f2) * UC, adx = fabsf(x - pathX(z)); if (adx < 11.5f) return false;
    if (f3 > (adx < 16 ? 0.16f : 0.45f) * (1 - 0.6f * zoneK(z, Z_VILLAGE)) || clearZone(x, z)) return false;
    float rocky = zoneK(z, Z_ROCKY), woods = zoneK(z, Z_WOODS);
    b.kind = f4 < 0.40f - 0.3f * rocky ? 0 : f4 < 0.62f ? 1 : f4 < 0.92f - 0.2f * woods ? 2 : 3;
    b.x = x; b.z = z; b.y = groundH(x, z); b.s = 0.6f + 0.7f * f5; b.id = s; return true;
}
static bool bushAtC(int cx, int cz, Bush& b) {
    BushSlot& s = g_bushCache[((cz & 63) << 6) | (cx & 63)];
    if (!s.valid || s.cx != cx || s.cz != cz) { s.valid = true; s.cx = cx; s.cz = cz; s.has = bushAt(cx, cz, s.b); }
    if (s.has) b = s.b; return s.has;
}
template<class F> static void forBushes(float x, float z, float rad, F f) {
    int x0 = (int)floorf((x - rad) / UC), x1 = (int)floorf((x + rad) / UC), z0 = (int)floorf((z - rad) / UC), z1 = (int)floorf((z + rad) / UC);
    for (int cz = z0; cz <= z1; cz++) for (int cx = x0; cx <= x1; cx++) { Bush b; if (bushAtC(cx, cz, b)) f(b); }
}

// ---------------------------------------------------------------- rocks, snowmen, flags
static const float RC = 17;
struct Rock { float x, y, z, s; u32 id; };
static bool rockAt(int cx, int cz, Rock& r) {
    u32 s = hash2(cx, cz, 313u ^ g_seed) | 1u; float f1 = rnd01(s), f2 = rnd01(s), f3 = rnd01(s), f4 = rnd01(s);
    float x = (cx + 0.15f + 0.7f * f1) * RC, z = (cz + 0.15f + 0.7f * f2) * RC; float adx = fabsf(x - pathX(z));
    float rocky = zoneK(z, Z_ROCKY);
    float p = (adx < 12 ? 0.02f + 0.3f * rocky : 0.11f + 0.6f * rocky) * (1 - 0.8f * zoneK(z, Z_VILLAGE)); if (f3 >= p) return false; if (clearZone(x, z) && adx < 26) return false;
    if (fabsf(x - liftX(z)) < 4 || siteClear(x, z - 3) || siteClear(x, z + 3) || (adx < 16 && siteBusy(z, 40))) return false;
    r.x = x; r.z = z; r.s = 0.7f + (1.6f + 1.4f * rocky) * f4 * f4; if (adx < 26 && (featureNear(x - r.s, z) || featureNear(x + r.s, z))) return false;   // big ones keep further off the gates and rails
    r.y = groundH(x, z); r.id = s; return true;
}
template<class F> static void forRocks(float x, float z, float rad, F f) {
    int x0 = (int)floorf((x - rad) / RC), x1 = (int)floorf((x + rad) / RC), z0 = (int)floorf((z - rad) / RC), z1 = (int)floorf((z + rad) / RC);
    for (int cz = z0; cz <= z1; cz++) for (int cx = x0; cx <= x1; cx++) { Rock r; if (rockAt(cx, cz, r)) f(r); }
}
static const float SMC = 38;
struct Snowman { float x, y, z; u32 id; };
static bool snowmanAt(int cz, Snowman& m) {
    if (cz < 2 || h01(cz, 3, 707) > 0.45f) return false;
    float z = (cz + 0.5f) * SMC, side = h01(cz, 5, 708) < 0.5f ? -1.0f : 1.0f; if (siteBusy(z, 5)) return false; float x = pathX(z) + side * (9 + 9 * h01(cz, 6, 709));
    m.x = x; m.z = z; m.y = groundH(x, z); m.id = hash2(cz, 99, 710); return true;
}
