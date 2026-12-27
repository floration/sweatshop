// mountains.h - the seven mountains you can pick, and the big things built into them: gorges with a rotten bridge over, frozen
// lakes and railway crossings. The run is cut into 300 m slots; a slot is either ordinary or has exactly one of these in the
// middle of it. Included by world.h, which asks this file how the ground is bent to make room for them.
#pragma once

enum { H_NONE, H_BRIDGE, H_LAKE, H_RAIL, H_CAVE, H_COUNT };
struct Mtn {
    const char *name, *blurb, *blurb2;
    float slope, bend, roll, valley, trees, runw, kick, kickH, rollers, gates, rails;   // each times the slider of that name
    int nz, z[4]; float unlock;                                                          // which kinds of stretch it has, in the order they open up
    float hz[H_COUNT];                                                                   // chance per slot: -, a gorge, a lake, a railway, an ice cave
    int ev; float evGap; float hour;                                                     // the event it's known for, how often anything happens, what time you start (0: the slider)
    vec3 snow, fir, rock;
};
// (zones: 1 woods, 2 rockfield, 3 rollers, 4 village)
static const int NMTN = 7;
static const Mtn MTNS[NMTN] = {
    { "WHITEPINE", "the home mountain. a bit of everything, all the way down.", "every kind of stretch, now and then a gorge, a lake or a railway", 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, { 1, 2, 3, 4 }, 1, { 0, 0.07f, 0.07f, 0.07f, 0.10f }, 1, 1, 0, V(1, 1, 1), V(1, 1, 1), V(1, 1, 1) },
    { "BROKENBACK", "red rock, tight walls, and gorges with rotten bridges.", "keep your speed up on the planks. they fall in behind you", 1.08f, 0.85f, 1.15f, 1.7f, 0.55f, 0.95f, 1, 1.1f, 1.15f, 0.7f, 0.8f, 2, { 2, 3, 2, 3 }, 0.25f, { 0, 0.50f, 0, 0, 0.07f }, 4, 1, 16.4f, V(1.0f, 0.965f, 0.93f), V(1.05f, 0.98f, 0.70f), V(1.75f, 0.92f, 0.62f) },
    { "GLASSWATER", "wide, open and gentle, with frozen lakes.", "the ice has no grip, and it breaks up behind you", 0.90f, 1.25f, 0.8f, 0.6f, 0.75f, 1.35f, 0.9f, 1, 0.8f, 1.2f, 1, 1, { 1, 1, 1, 1 }, 0.25f, { 0, 0, 0.45f, 0, 0.18f }, 3, 1, 7.0f, V(0.93f, 0.98f, 1.04f), V(0.80f, 0.98f, 1.12f), V(0.85f, 1.0f, 1.2f) },
    { "IRON PASS", "villages, larch woods and a working railway.", "bells mean a train. beat it, jump it or brake", 0.97f, 1, 1, 1, 0.95f, 1, 1, 1, 1, 1, 1.4f, 2, { 4, 1, 4, 1 }, 0.25f, { 0, 0, 0, 0.55f, 0.06f }, 2, 1, 10.0f, V(1.0f, 0.99f, 0.96f), V(1.75f, 1.02f, 0.42f), V(1.05f, 0.98f, 0.9f) },
    { "THE WIDOWMAKER", "steep, dark, and always about to come down on you.", "avalanches, with every other hazard in the way of them", 1.20f, 1.05f, 1.2f, 1.25f, 0.8f, 1.05f, 1.2f, 1.2f, 1.15f, 0.6f, 0.8f, 3, { 3, 2, 1, 3 }, 0.15f, { 0, 0.13f, 0.11f, 0.13f, 0.11f }, 0, 0.5f, 18.6f, V(0.95f, 0.96f, 1.0f), V(0.62f, 0.72f, 0.72f), V(0.62f, 0.62f, 0.70f) },
    { "HOLLOW GLACIER", "one ice cave that never ends. you don't come back out.", "halls, pipes, frozen rivers. they drop from the roof", 0.95f, 0.9f, 1, 1, 0.8f, 1, 1, 0.75f, 0.7f, 1, 1.2f, 2, { 3, 2, 3, 2 }, 0.25f, { 0, 0, 0, 0, 0 }, 4, 1, 12.0f, V(0.95f, 0.98f, 1.03f), V(0.80f, 0.95f, 1.10f), V(0.75f, 0.90f, 1.10f) },
    { "SLEIGHBELL", "it's christmas here all year. nobody is happy about it.", "elves, reindeer, gingerbread. then santa. then krampus", 1.02f, 1.05f, 1.05f, 1, 1.15f, 1.05f, 1.1f, 1, 1, 1, 1.2f, 2, { 4, 1, 3, 4 }, 0.25f, { 0, 0.05f, 0.14f, 0.10f, 0.08f }, 3, 1.1f, 16.9f, V(1, 1, 1), V(0.80f, 1.12f, 0.85f), V(1, 1, 1) } };
static int g_mtn = 0;
#define MT MTNS[g_mtn]
#define HOLLOW (g_mtn == 5)
#define XMAS (g_mtn == 6)
// in the hollow glacier every slot is a stretch of the same cave, and each stretch is one of these
enum { CH_HALL, CH_RIVER, CH_PIPE, CH_CATH };
static const char* CH_NAMES[4] = { "THE BLUE HALL", "THE FROZEN RIVER", "THE PIPE", "THE CATHEDRAL" };

static const float SSEG = 300, GORGEW = 15, GORGED = 48, DECKW = 4.4f, LAKEF = 60, LAKEW = 27, RAILF = 4;   // half a gorge across, how deep, half a bridge wide, half a lake long and wide
struct Site { bool valid; int k; u32 seed; int mtn, kind; float z, pre, x, xa, xb, ya, yb, hw; float ca, cb, hl, hr; bool ja, jb; int ch; bool lava; };   // cave: where it begins and ends, whether it runs on into the next one there, how long and wide the hole in its roof is   // z: the middle. pre: how much of the slope went on level ground before here. bridge: its two ends. rail: how far to each tunnel
static Site g_site[64]; static std::vector<float> g_sitePre; static u32 g_preSeed = 0; static int g_preMtn = -1;
static void clearSites() { for (auto& s : g_site) s.valid = false; g_sitePre.clear(); }

static int chamberRaw(int k) { static const int FIRST[5] = { CH_HALL, CH_HALL, CH_CATH, CH_PIPE, CH_RIVER }; if (k < 5) return FIRST[k < 0 ? 0 : k]; const float a = h01(k, 61, 971); return a < 0.34f ? CH_HALL : a < 0.54f ? CH_RIVER : a < 0.76f ? CH_PIPE : CH_CATH; }
static int chamberOf(int k) { const int c = chamberRaw(k); return k >= 5 && c == chamberRaw(k - 1) ? CH_HALL : c; }
static int siteKind(int k) {
    if (HOLLOW) return k < 1 ? H_NONE : H_CAVE;
    if (k < 2) return H_NONE; int best = H_NONE; for (int i = 1; i < H_COUNT; i++) if (MT.hz[i] > MT.hz[best]) best = i;
    if (k == 4 && T_HAZARDS > 0) return H_CAVE;              // and every mountain has an ice cave a bit over a kilometre down
    if (k == 2 && MT.hz[best] > 0.3f) return best;   // the one it's known for turns up early, so you know what you've picked
    float a = h01(k, 51, 861) / tmax(0.001f, T_HAZARDS); for (int i = 1; i < H_COUNT; i++) { if (a < MT.hz[i]) return i; a -= MT.hz[i]; } return H_NONE;
}
// how far along the slope you are after z metres: it stands still on a lake and a railway, and runs a bit quicker either side
static const float SITEA = 0.28f;
static void siteDip(int kind, float& F, float& in, float& out) { F = kind == H_LAKE ? LAKEF : RAILF; in = kind == H_LAKE ? 32.0f : 14.0f; out = kind == H_LAKE ? 52.0f : 18.0f; }
static float rampI(float t) { t = clampf(t, 0, 1); return t * t * t - 0.5f * t * t * t * t; }   // a smooth step, summed up
static float upTo(float z, float a, float b) { return z <= a ? 0 : z >= b ? (b - a) * 0.5f + z - b : (b - a) * rampI((z - a) / (b - a)); }   // 0 before a, then rising to 1 at b and staying there: its sum up to z
static float siteLoss(int kind, float c, float z0, float z) {   // metres of slope lost by z in this slot
    if (kind != H_LAKE && kind != H_RAIL) return 0; float F, in, out; siteDip(kind, F, in, out);
    const float A = kind == H_LAKE ? SITEA : 0.1f, E = upTo(z, z0, z0 + 30) - upTo(z, z0 + SSEG - 30, z0 + SSEG), D = upTo(z, c - F - in, c - F) - upTo(z, c + F, c + F + out); return (1 + A) * D - A * E;
}
static float siteMid(int k, int kind) { float c = (k + 0.5f) * SSEG; if (kind == H_RAIL) c = (floorf(c / 45) + 0.5f) * 45; return c; }   // (a railway runs between two lift towers)
static float landH(float x, float z); static float pathX(float z); static float liftX(float z);
static const char* chName(const Site& s) { return s.lava ? "THE MAGMA CHAMBER" : CH_NAMES[s.ch]; }
static const Site& siteOf(int k) {
    Site& s = g_site[k & 63]; if (s.valid && s.k == k && s.seed == g_seed && s.mtn == g_mtn) return s;
    if (g_preSeed != g_seed || g_preMtn != g_mtn) { g_sitePre.clear(); g_preSeed = g_seed; g_preMtn = g_mtn; }
    while (k >= 0 && (int)g_sitePre.size() <= k) { const int i = (int)g_sitePre.size(); if (!i) { g_sitePre.push_back(0); continue; } const int q = siteKind(i - 1); g_sitePre.push_back(g_sitePre[i - 1] + siteLoss(q, siteMid(i - 1, q), (i - 1) * SSEG, i * SSEG)); }
    Site n = {}; n.valid = true; n.k = k; n.seed = g_seed; n.mtn = g_mtn; n.kind = siteKind(k); n.z = siteMid(k, n.kind); n.pre = k >= 0 ? g_sitePre[k] : 0; n.x = pathX(n.z); n.hw = tmin(48.0f, liftX(n.z) - n.x - 11);
    if (n.kind == H_CAVE) { n.ca = n.z - 82; n.cb = n.z + 82; n.lava = k > 4 && h01(k, 63, 977) < T_LAVACAVE * (HOLLOW ? 0.5f : 1.0f);   /* now and then it isn't ice */ if (HOLLOW) { n.ca = k == 1 ? SSEG + 60 : k * SSEG; n.cb = (k + 1) * SSEG; n.ja = k > 1; n.jb = true; n.ch = n.lava ? CH_HALL : chamberOf(k); if (n.lava) {} else if (n.ch == CH_CATH) { n.hl = 26; n.hr = 9; } else if (n.ch == CH_HALL && k > 2 && h01(k, 62, 973) < 0.5f) { n.hl = 13; n.hr = 6; } } }
    s = n;
    if (n.kind == H_BRIDGE) { const float h = GORGEW + 3; n.xa = pathX(n.z - h); n.xb = pathX(n.z + h); n.ya = landH(n.xa, n.z - h); n.yb = landH(n.xb, n.z + h); g_site[k & 63] = n; }
    else if (n.kind) { n.ya = n.yb = landH(n.x, n.z); g_site[k & 63] = n; }
    return g_site[k & 63];
}
static inline const Site& siteAt(float z) { return siteOf((int)floorf(z / SSEG)); }
static float slopeZ(const Site& s, float z) { return z - s.pre - siteLoss(s.kind, s.z, s.k * SSEG, z); }
// ---- the ice caves: a tunnel through a tongue of glacier, with a wide, high hall in the middle. Its floor is part of the ordinary
// ground, bent up at both sides so you can ride the walls; its ceiling is worked out from these (heights are above the middle of the floor)
static const float CAVEF = 82;   // half the length of an ordinary one (they're all from Site::ca to cb)
#define CPILLARS (HOLLOW ? 8 : 4)   // pillars of ice in the hall
static float caveEdge(const Site& s, float z) { return tmin(z - s.ca + (s.ja ? 1000.0f : 0.0f), s.cb - z + (s.jb ? 1000.0f : 0.0f)); }   // how far in from the nearest mouth (under 0: outside)
static float caveHall(const Site& s, float z) { return HOLLOW ? 1 - smooth(55, 135, fabsf(z - s.z)) : 1 - smooth(0.12f, 0.52f, fabsf(z - s.z) / CAVEF); }
static float caveW(const Site& s, float z) { static const float A[4] = { 8, 2, -3, 14 }; const float n = 1.3f * (vn1(z / 17.0f, 75) * 2 - 1); return n + (HOLLOW ? 16.0f + A[s.ch] * caveHall(s, z) : 12.0f + 5.5f * caveHall(s, z)); }     // half its width
static float caveH(const Site& s, float z) { static const float A[4] = { 11, 2, 0, 19 }; const float n = 1.4f * (vn1(z / 13.0f, 76) * 2 - 1); return n + (HOLLOW ? 16.0f + A[s.ch] * caveHall(s, z) : 10.5f + 8.5f * caveHall(s, z)); }     // how high it is in the middle
static bool caveHole(const Site& s, float z, float u) { if (s.hl <= 0) return false; const float d = (z - s.z) / s.hl, e = u / s.hr, q = d * d + e * e; return q < 1.3f && q < 0.72f + 0.55f * vn2(z * 0.22f + 9, u * 0.3f, 972); }   // where the roof has fallen in, and you can see the sky
static float caveCeil(float u, float W, float H) { const float a = fabsf(u) / (W + 0.6f); return a >= 1 ? 0 : H * powf(1 - powf(a, 2.6f), 0.45f); }   // u: metres off the middle
static float caveRoof(float u, float W, float H) { return (H + 3) * (1 - 0.30f * (u / (W + 3)) * (u / (W + 3))); }                                  // the snow on top
static float caveSide(float adx, float W) { const float q = clampf(adx - (W - 6), 0, 8.6f); return 0.11f * q * q; }
static float caveLift(const Site& s, float z, float adx) {   // what it does to the ground: the walls you can ride, and the glacier heaped up either side
    const float e = caveEdge(s, z), k = smooth(-27, -2, e); if (k <= 0) return 0;
    const float W = caveW(s, z), H = caveH(s, z), side = caveSide(adx, W), m = smooth(-16, -1, e);
    return k * lerpf(side, tmax(side, tmin(0.72f * (H + 3), HOLLOW ? 10.0f : 99.0f)), m * smooth(W + 2, W + 5, adx)) * (1 - smooth(W + 7, W + 36, adx));
}
static const Site* caveIn(float z, float pad = 0) { const Site& s = siteAt(z); return s.kind == H_CAVE && caveEdge(s, z) > -pad ? &s : 0; }
static bool deepIn(float z) { return HOLLOW && z > SSEG + 220; }   // so far in that nothing outside can be seen
static bool caveRiver(const Site& s, float z) { return HOLLOW && s.ch == CH_RIVER && fabsf(z - s.z) < 105 + 14 * vn1(z / 5.0f, 974); }
static bool caveIce(float x, float z) { const Site* s = caveIn(z, 2); return s && (caveRiver(*s, z) || fabsf(x - pathX(z)) > caveW(*s, z) - 5); }   // bare ice up the sides, groomed snow down the middle
struct Pillar { float x, z, r; };
static bool pillarRoom(float x, float z);   // (world.h: not in the way of a kicker or a rail)
static Pillar hollowPillar(const Site& s, int i) {   // worked out once: everything that moves asks about these
    static struct { bool valid; int k; u32 seed; Pillar p[8]; } C[16]; auto& c = C[s.k & 15];
    if (!c.valid || c.k != s.k || c.seed != g_seed) { c.valid = true; c.k = s.k; c.seed = g_seed; const int n = s.ch == CH_CATH ? 8 : s.ch == CH_HALL ? 6 : s.ch == CH_RIVER ? 3 : 0; for (int q = 0; q < 8; q++) { Pillar& p = c.p[q]; p.x = 1e6f; p.z = s.z; p.r = 0; if (q >= n) continue;
        const float z = s.z + (q - (n - 1) * 0.5f) * (s.ch == CH_RIVER ? 55.0f : 27.0f) + (h01(s.k, q, 911) - 0.5f) * 12, x = pathX(z) + ((q + s.k) & 1 ? 1.0f : -1.0f) * lerpf(4.5f, caveW(s, z) - 8, h01(s.k, q, 913)); if (!pillarRoom(x, z)) continue; p.x = x; p.z = z; p.r = (s.ch == CH_CATH ? 1.2f : 0.8f) + 0.7f * h01(s.k, q, 912); } }
    return c.p[i];
}
static Pillar cavePillar(const Site& s, int i) { if (HOLLOW) return hollowPillar(s, i); Pillar p; p.z = s.z - 30 + 20 * i + (h01(s.k, i, 911) - 0.5f) * 8; p.r = 0.8f + 0.45f * h01(s.k, i, 912); p.x = pathX(p.z) + ((i + s.k) & 1 ? 1.0f : -1.0f) * (3.5f + 5.0f * h01(s.k, i, 913)); return p; }
// 0..1: how much the ordinary lumps and walls are smoothed away here to make room
static float siteCalm(const Site& s, float x, float z, float adx) {
    const float dz = fabsf(z - s.z);
    if (s.kind == H_CAVE) return (1 - smooth(6, 38, -caveEdge(s, z))) * (HOLLOW ? 1 - smooth(44, 74, adx) : 1 - smooth(26, 58, adx));
    if (s.kind == H_LAKE) return smooth(s.z - LAKEF - 26, s.z - LAKEF, z) * (1 - smooth(s.z + LAKEF, s.z + LAKEF + 30, z)) * (1 - smooth(LAKEW, LAKEW + 17, adx));
    if (s.kind == H_RAIL) return tmax((1 - smooth(4, 13, dz)) * (1 - smooth(s.hw, s.hw + 5, fabsf(x - s.x))), (1 - smooth(14, 46, dz)) * (1 - smooth(12, 28, adx)));   // (the way up to the ramp and down from it is even, so every crossing throws you alike)
    if (s.kind == H_BRIDGE) return 0.85f * (1 - smooth(GORGEW + 8, GORGEW + 45, dz)) * (1 - smooth(9, 24, adx));
    return 0;
}
static float gorgeCut(const Site& s, float x, float z) {   // how deep the gorge is here. It closes up before it gets to the lift
    const float dz = fabsf(z - s.z), dx = x - s.x; if (dz > GORGEW + 9) return 0; const float w = GORGEW + smooth(8, 20, fabsf(dx)) * 7 * (vn1(x / 11.0f, 63) - 0.35f);
    return GORGED * (1 - smooth(w - 2.0f, w + 2.0f, dz)) * (1 - smooth(105, 140, -dx)) * (1 - smooth(-26, -12, x - liftX(z)));
}
// ---- the bridges: which are down, and the one that's on its way down (everything uphill of g_brFront has gone)
static std::vector<int> g_brGone; static int g_brK = -1; static float g_brFront = 0;
static bool brGone(int k) { for (int b : g_brGone) if (b == k) return true; return false; }
static float deckX(const Site& s, float z) { return lerpf(s.xa, s.xb, (z - s.z) / (2 * GORGEW + 6) + 0.5f); }
static float deckY(const Site& s, float z) { const float u = clampf((z - s.z) / (2 * GORGEW + 6) + 0.5f, 0, 1); return lerpf(s.ya, s.yb, u) - 0.9f * 4 * u * (1 - u); }
static bool deckAt(float x, float z, float& y) {
    const Site& s = siteAt(z); if (s.kind != H_BRIDGE || fabsf(z - s.z) > GORGEW + 3 || fabsf(x - deckX(s, z)) > DECKW) return false;
    if (s.k == g_brK ? z < g_brFront : (!g_brGone.empty() && brGone(s.k))) return false; y = deckY(s, z); return true;
}
static bool iceAt(float x, float z) { const Site& s = siteAt(z); return s.kind == H_LAKE && fabsf(z - s.z) < LAKEF + 1 && fabsf(x - pathX(z)) < LAKEW; }
// is there one of these within m metres up or down the run
static bool siteBusy(float z, float m) {
    for (int i = -1; i <= 1; i++) { const Site& s = siteAt(z + i * m); if (s.kind == H_CAVE ? caveEdge(s, z) > -18 - m : s.kind && fabsf(z - s.z) < (s.kind == H_LAKE ? LAKEF + 18 : s.kind == H_BRIDGE ? GORGEW + 6 : 9.0f) + m) return true; } return false; }
static bool siteClear(float x, float z) {   // kept clear of trees, rocks and bushes
    const Site& s = siteAt(z); if (!s.kind) return false; const float dz = fabsf(z - s.z), adx = fabsf(x - pathX(z));
    if (s.kind == H_LAKE) return dz < LAKEF + 14 && adx < LAKEW + 9;
    if (s.kind == H_BRIDGE) return gorgeCut(s, x, z) > 0.05f || dz < GORGEW + 4.5f || (dz < GORGEW + 55 && adx < 11);
    if (s.kind == H_CAVE) { const float e = caveEdge(s, z); return e > -30 && adx < (e < -8 ? 17.0f : HOLLOW ? 48.0f : 30.0f); }
    return (dz < 9 && fabsf(x - s.x) < s.hw + 12) || (dz < 60 && adx < 12);
}
// the holes in a lake that are there when you arrive
static const int LHOLES = 5;
struct Hole { float x, z, r, t; int k; };   // t: seconds until it goes (under 0: open water)
static std::vector<Hole> HOLES;             // the ones that have opened up since: behind you, and wherever something blew up
static Hole lakeHole(const Site& s, int i) { Hole h; h.k = s.k; h.t = -1; h.z = s.z - LAKEF + 22 + (i + 0.6f * h01(s.k, i, 871)) * (2 * LAKEF - 34) / LHOLES; h.r = 1.8f + 1.5f * h01(s.k, i, 872); h.x = pathX(h.z) + (h01(s.k, i, 873) - 0.5f) * 32; return h; }
