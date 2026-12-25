// game.h - the sticky ball, the endless world around it, the Mayor, and everything drawn each frame.
// The world has no edges and no end. Ahead of you it builds little places at your own size (a picnic, a desk,
// a garden, a toy rug, a park, a farm, a street, a beach, a carnival, a city, a desert, a mountain range, a patch
// of space), with loose things scattered in between, and drops whatever falls far behind. Anything you touch that
// is smaller than the ball sticks to it.
#pragma once
#include "catalog.h"
#include "items.h"
#include "levels.h"
#include "render.h"
#include "font.h"

static const double K_GROW = 0.3;     // how much of a thing's volume becomes ball
static const float PICK = 1.0f;       // things whose biggest side is under PICK ball radii stick
static const float CORE = 0.72f;      // the core is drawn smaller than the ball and buried under lumps; the stuck things make up the rest

enum { M_STILL, M_WALK, M_DRIVE, M_FLY };
struct Obj { int type; u32 seed; vec3 pos; float yaw, scale; vec3 vel; float phase, noPick, wanderT, walkYaw, spin, flyH, jig; u8 mode; bool air, idle, gold, keep, perched; signed char cls; };
// every thing, sorted by size, so a spawner can grab "something about this big" quickly
struct SizePool { std::vector<int> id; std::vector<float> sz;
    void build(u32 th) { id.clear(); sz.clear(); for (size_t i = 0; i < g_types.size(); i++) if (!th || (g_types[i].th & th)) id.push_back((int)i);
        std::sort(id.begin(), id.end(), [](int a, int b) { return g_types[a].size < g_types[b].size; }); for (int i : id) sz.push_back(g_types[i].size); }
    int count(float lo, float hi) const { size_t a = std::lower_bound(sz.begin(), sz.end(), lo) - sz.begin(), b = std::upper_bound(sz.begin(), sz.end(), hi) - sz.begin(); return b > a ? (int)(b - a) : 0; }
    int pick(float lo, float hi) const { size_t a = std::lower_bound(sz.begin(), sz.end(), lo) - sz.begin(), b = std::upper_bound(sz.begin(), sz.end(), hi) - sz.begin(); if (b <= a) return -1; return id[a + rndi((int)(b - a))]; }
};
struct Decal { vec3 pos; float yaw, sx, sz; u8 shape, pat; vec3 c1, c2; };
struct Area { vec3 c; float rad; };
struct Stuck { int type; u32 seed; float scale; Xf local, from; vec3 dirL, off; float dist, anim; bool gold, fresh; };   // fresh: new to the Thingopedia when it was rolled up
struct Lump { Xf local; vec3 col; u8 prim; bool gold; };   // a buried thing's colour left on the ball's surface, in units of r
struct Bit { vec3 p, v; float life, max, size; vec3 col; u8 kind; };   // kind 0 confetti, 1 dust puff, 2 sparkle
struct Popup { std::string text; vec3 col; float t; bool big; };
struct Input { float steer, throttle; bool boost; };
struct Zone { u32 gA, gB, top, hor; };
static const Zone ZONES[] = {
    { 0x9BE8A8, 0xCBF5C4, 0x6EC8FF, 0xFFE4F2 }, { 0xFFC8A0, 0xFFE6CC, 0x9A8CFF, 0xFFF0D8 }, { 0xC8B0FF, 0xE6DAFF, 0xFF8CC8, 0xFFF0FA },
    { 0xFFE680, 0xFFF4C0, 0x5ED0E8, 0xF0FFF4 }, { 0xFFA8D0, 0xFFD6E8, 0x7A6CFF, 0xFFE8F8 }, { 0x8CE0E0, 0xCFF5F0, 0xFF9A6C, 0xFFF4E0 },
    { 0x6A58B0, 0x8470C8, 0x1A1050, 0x8A6AC0 }, { 0x4A70B0, 0x6A90D0, 0x101838, 0x7080C8 } };
static const int NZONE_DAY = 6;
static const char* QUIPS[] = { "look at you go!", "it's getting chunky!", "bigger! BIGGER!", "the neighbours are worried.", "mum would be so proud.",
    "lumpy, sticky glory!", "nothing is safe.", "keep on rollin'!", "that's a lot of stuff!", "is it lunch yet?", "the world feels smaller.",
    "roll-tastic!", "unstoppable!", "squish squash!", "everything must go!", "what a beautiful mess." };
static const char* CNAME[8] = { "RED", "PINK", "ORANGE", "YELLOW", "GREEN", "BLUE", "PURPLE", "WHITE" };
static const u32 CSHOW[8] = { 0xFF4A4A, 0xFF7FC0, 0xFF9A3D, 0xFFE14D, 0x5EE07A, 0x5EA8FF, 0xB58CFF, 0xFFFFFF };
static int colorClass(vec3 c) {
    float mx = tmax(c.x, tmax(c.y, c.z)), mn = tmin(c.x, tmin(c.y, c.z)), s = mx > 0 ? (mx - mn) / mx : 0;
    if (s < 0.22f) return mx > 0.62f ? 7 : -1;
    if (mx < 0.35f) return -1;
    float h; float dd = mx - mn; if (mx == c.x) h = 60 * fmodf((c.y - c.z) / dd + 6, 6.0f); else if (mx == c.y) h = 60 * ((c.z - c.x) / dd + 2); else h = 60 * ((c.x - c.y) / dd + 4);
    if (h < 12 || h >= 345) return (s < 0.55f && mx > 0.8f) ? 1 : 0;
    if (h < 40) return (mx < 0.6f) ? -1 : 2;
    if (h < 70) return 3;
    if (h < 165) return 4;
    if (h < 255) return 5;
    if (h < 290) return 6;
    return 1;
}
static std::unordered_map<std::string, int> g_typeIdx;
static void indexTypes() { g_typeIdx.clear(); for (size_t i = 0; i < g_types.size(); i++) g_typeIdx[g_types[i].name] = (int)i; }
static int tid(const char* n) { auto it = g_typeIdx.find(n); if (it != g_typeIdx.end()) return it->second; LOG("no type %s", n); return 0; }
static std::string upper(std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c = c - 'a' + 'A'; return s; }

static std::string fmtNum(double v) {   // 1234567 -> "1,234,567"
    char b[64]; snprintf(b, sizeof b, "%.0f", v); std::string s = b, o; int n = (int)s.size();
    for (int i = 0; i < n; i++) { o += s[i]; int left = n - 1 - i; if (left > 0 && left % 3 == 0) o += ','; } return o;
}
static std::string fmtSize(double d) {
    char b[96];
    if (d < 0.001) snprintf(b, sizeof b, "%.2f mm", d * 1000);
    else if (d < 0.01) snprintf(b, sizeof b, "%.1f mm", d * 1000);
    else if (d < 1) { int mm = (int)(d * 1000 + 0.5); snprintf(b, sizeof b, "%d cm %d mm", mm / 10, mm % 10); }
    else if (d < 1000) { int cm = (int)(d * 100 + 0.5); snprintf(b, sizeof b, "%d m %d cm", cm / 100, cm % 100); }
    else if (d < 1e6) { int m = (int)(d + 0.5); snprintf(b, sizeof b, "%d km %d m", m / 1000, m % 1000); }
    else if (d < 1.5e11 * 0.3) return fmtNum(d / 1000) + " km";
    else if (d < 9.46e15 * 0.1) snprintf(b, sizeof b, "%.2f AU", d / 1.496e11);
    else { double ly = d / 9.4607e15; if (ly < 1e3) snprintf(b, sizeof b, "%.2f light years", ly); else if (ly < 1e6) snprintf(b, sizeof b, "%.1f thousand ly", ly / 1e3); else if (ly < 1e9) snprintf(b, sizeof b, "%.1f million ly", ly / 1e6); else if (ly < 1e12) snprintf(b, sizeof b, "%.1f billion ly", ly / 1e9); else snprintf(b, sizeof b, "%.2e ly", ly); }
    return b;
}
static double milestone(int i) { static const double m[3] = { 2, 5, 10 }; return m[i % 3] * pow(10.0, i / 3) * 0.1; }

// the places the world builds: m = the size of their typical thing, ext = their radius (both in metres, at natural size)
struct SetDef { const char* name; float m, ext; };
static const SetDef SETS[] = { { "picnic", 0.07f, 0.9f }, { "desk", 0.04f, 0.6f }, { "garden", 0.07f, 1.0f }, { "toy rug", 0.15f, 1.3f }, { "park", 1.5f, 15 },
    { "farm", 2.5f, 20 }, { "street", 4.5f, 50 }, { "beach", 1.2f, 16 }, { "carnival", 12, 70 }, { "city", 80, 420 }, { "desert", 100, 450 }, { "mountains", 1500, 8000 }, { "space", 3e6f, 4e7f } };
static const int NSETS = sizeof SETS / sizeof SETS[0];

struct Game {
    struct SC { vec3 c; float yaw, k; };
    Audio* au = 0;
    int lastHit = -1, hitFrames = 0; float contactT = -100; vec3 contactN = { 1, 0, 0 };
    vec3 pos, vel; Xf R; double vol; float r, rPrev, heading, camYaw, boostT, boostCd, stunT, shake, rollDist, time, dist, bannerT, zoneBlend, popTimer, bestD, hintT, pulse;
    int things, mileIdx, zone, prevZone, popNote, combo, bestCombo, goldens; float comboT; std::string banner, banner2;
    std::vector<Obj> objs; std::vector<Decal> decals; std::vector<Area> areas; std::vector<Stuck> stuck; std::vector<Lump> lumps; size_t lumpNext = 0; std::vector<Bit> bits; std::vector<Popup> pops;
    std::vector<u8> found; std::vector<int> recent;   // recent: the newest Thingopedia finds, for the pause screen
    enum Mode { TITLE, SELECT, CUTSCENE, PLAY, PAUSE, RESULTS } mode = TITLE; bool autoplay = true; float modeT = 0;
    // story mode
    int level = -1;                     // -1: endless
    float levelT = 0, levelTotal = 0, growK = (float)K_GROW, goalT = -1; bool goalHit = false; int newFound = 0;
    int stars[NLEVELS] = {}; float levelBest[NLEVELS] = {}; int menuSel = 0, selLevel = 0, lastStars = 0; bool building = false;
    std::vector<Line> script; int lineIdx = 0; float lineT = 0; int afterScene = 0; int lineShown = 0;   // afterScene: 0 start playing, 1 back to level select
    SizePool pool, allPool; u32 coreSum[3] = {}; vec3 coreCol = { 0.5f, 0.4f, 0.55f };
    const LevelDef* LD() const { return level >= 0 ? &levels()[level] : 0; }
    bool unlocked(int i) const { return i == 0 || stars[i - 1] > 0; }
    vec3 camPos, camF, camR, camU; float tanX = 1, tanY = 1;
    // the Mayor
    std::string talkText; float talkT = 0, talkDur = 0, duckShow = 0, nextBeat = 18; int talkShown = 0; bool beatIsEvent = false;
    struct Req { bool on; int kind, cls, tag, need, got; float left, total; std::string what; } req = {};
    struct Ev { int kind; float left, acc; int type; std::string name; } ev = {};
    float spurtT = 0;
    // daily challenge: the same world for everyone on the same day, and five minutes to grow as big as you can
    static constexpr float DAILY_SECS = 300;
    bool daily = false; u32 dailyDay = 0; float dailyBest = 0, dailyT = 0; bool dailyNewBest = false;
    static u32 today() { SYSTEMTIME st; GetLocalTime(&st); return st.wYear * 10000u + st.wMonth * 100u + st.wDay; }
    static std::string dayName(u32 d) { static const char* M[12] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" }; char b[32]; snprintf(b, sizeof b, "%u %s %u", d % 100, M[((d / 100) % 100 + 11) % 12], d / 10000); return b; }
    // the results turntable: the best things on the finished ball, with labels
    struct Trophy { int idx; std::string label; vec3 col; }; std::vector<Trophy> trophies;
    // Councillor Goose's own ball: it rolls things up too. Whichever ball is clearly bigger can roll up the other
    struct Rival { bool on = false; vec3 pos = { 0, 0, 0 }, vel = { 0, 0, 0 }, goal = { 0, 0, 0 }; Xf R = xfIdent(); double vol = 0; float r = 0, heading = 0, stunT = 0, respawnT = 0, thinkT = 0, hitCd = 0;
                   int things = 0, eaten = 0, stole = 0, spawns = 0; bool chase = false; } rv;
    bool rivalHere() const { return level != 0; }   // not on the first level, which teaches you to roll
    float climbT = 0, climbLast = -100;
    int statSets = 0, statReq = 0, statReqOk = 0, statEv = 0;   // for the self-test

    float startR() const { return level >= 0 ? levels()[level].startD * 0.5f : 0.05f; }
    void reset() {
        if (allPool.id.empty()) allPool.build(0);
        if (daily && level < 0) { u32 d = today(); if (d != dailyDay) { dailyDay = d; dailyBest = 0; } g_rng = hashu(dailyDay * 2654435761u + 12345u) | 1u; dailyT = DAILY_SECS; dailyNewBest = false; }
        rv = Rival(); rv.respawnT = level >= 0 ? 35 : 45; trophies.clear(); climbT = 0; climbLast = -100;
        if (level >= 0) { const LevelDef& L = levels()[level]; pool.build(L.th); levelTotal = levelT = L.minutes * 60; goalHit = false; goalT = -1; newFound = 0;
            // growth is tuned so a steady roller reaches the goal about 60% of the way through. EFF is how many
            // orders of magnitude per minute the self-test autopilot manages at growK = 1 in each place.
            static const float EFF[NLEVELS] = { 0.63f, 0.42f, 0.45f, 0.45f, 0.39f, 0.42f, 0.31f, 0.26f, 0.43f, 0.38f, 0.36f, 0.31f, 0.3f, 0.3f, 0.2f };
            float orders = log10f(L.goalD / L.startD); growK = (float)K_GROW * clampf(orders / (0.6f * L.minutes) / EFF[level], 0.25f, 3.0f); }
        else { pool = allPool; growK = (float)K_GROW; }
        pos = V(0, startR(), 0); vel = V(0, 0, 0); R = xfIdent(); r = rPrev = startR(); vol = (double)r * r * r; heading = camYaw = 0; boostT = boostCd = stunT = shake = rollDist = 0; pulse = 0;
        time = 0; dist = 0; bannerT = 0; things = 0; mileIdx = 0; while (milestone(mileIdx) <= 2 * r + 1e-6) mileIdx++; zone = prevZone = 0; zoneBlend = 1; popTimer = 9; popNote = 0; hintT = 0;
        combo = 0; comboT = 9; bestCombo = 0; goldens = 0;
        objs.clear(); decals.clear(); areas.clear(); stuck.clear(); lumps.clear(); lumpNext = 0; bits.clear(); pops.clear(); banner.clear();
        req = Req(); ev = Ev(); talkText.clear(); talkT = talkDur = 0; duckShow = 0; nextBeat = 16; beatIsEvent = false; spurtT = 0;
        if (found.size() != g_types.size()) found.assign(g_types.size(), 0);
        // the ball starts out already lumpy with things from this place, so the core hardly shows
        coreSum[0] = coreSum[1] = coreSum[2] = 0;
        for (int i = 0; i < 170; i++) { int t = pool.id[rndi((int)pool.id.size())]; float z = rnd(-1, 1), a = rnd(0, 2 * PI), q = sqrtf(1 - z * z); addLump(V(q * cosf(a), z, q * sinf(a)), partColor(g_types[t].parts[g_types[t].bigPart].col, rnd32(g_rng)), false); }
        if (level >= 0) { building = true; buildLevel(level); building = false; }
        else {   // start next to a picnic, with a garden off to the side
            placeSet(0, pos + V(0, 0, r * 9), 0.3f, 1.0f); placeSet(2, pos + V(r * 14, 0, r * 3), 1.1f, 1.0f); placeSet(1, pos + V(-r * 13, 0, r * 6), -0.6f, 1.0f); }
        fill();
    }
    void buildLevel(int lv);   // layouts.h
    void buildStage(FrameDesc& f, int w, int h);   // specials.h
    vec3 fwd() const { return V(sinf(heading), 0, cosf(heading)); }

    // ---------------- spawning
    float goldChance() const { return ev.kind == 4 ? 0.12f : 0.012f; }
    Obj& addObj(int type, vec3 p, float yaw, float scale, int mode = -1) {
        const ObjType& T = g_types[type]; Obj o; o.type = type; o.seed = rnd32(g_rng); o.scale = scale; o.yaw = yaw; o.vel = V(0, 0, 0); o.phase = rnd(0, 10); o.noPick = 0; o.wanderT = rnd(0, 3);
        o.walkYaw = yaw; o.spin = 0; o.air = false; o.idle = false; o.jig = 0; o.flyH = 0; o.keep = building; o.perched = false;
        o.mode = mode >= 0 ? (u8)mode : (T.flags & F_WALK) ? M_WALK : (T.flags & F_FLY) ? M_FLY : M_STILL;
        if ((T.flags & F_FLOAT) && p.y <= 0) p.y = scale * rnd(0.1f, 0.6f);
        if (o.mode == M_FLY) { o.flyH = p.y > 0 ? p.y : scale * rnd(1.5f, 4.5f); p.y = o.flyH; o.walkYaw = rnd(0, 2 * PI); }
        o.pos = p; o.gold = rnd() < goldChance() && !(T.flags & F_FLOAT);
        o.cls = (signed char)colorClass(partColor(T.parts[T.bigPart].col, o.seed));
        objs.push_back(o); return objs.back();
    }
    int pickType(float target, float& scale) {
        // this place's own things first; if it has nothing near that size, anything at all
        int n = pool.count(target * 0.45f, target * 2.2f);
        int t = pool.pick(target * 0.45f, target * 2.2f); if (t < 0) t = pool.pick(target * 0.2f, target * 5); if (t < 0 || (level >= 0 && (rnd() < 0.04f || (n < 24 && rndi(24) >= n)))) { int t2 = allPool.pick(target * 0.45f, target * 2.2f); if (t2 >= 0 && (t < 0 || level < 0)) t = t2; }
        if (t >= 0) { scale = g_types[t].size * rnd(0.85f, 1.18f); return t; }
        t = rndi((int)g_types.size()); scale = target * rnd(0.85f, 1.18f); return t;
    }
    // story-level helpers: coordinates in metres around the start, and things of a size range from this level
    int poolPick(float lo, float hi) {   // this level's own things, topped up with anything when it has few of that size
        int n = pool.count(lo, hi); if (level >= 0 && n < 16 && rndi(16) >= n) { int t = allPool.pick(lo, hi); if (t >= 0) return t; }
        int t = pool.pick(lo, hi); if (t < 0) t = allPool.pick(lo, hi); return t; }
    int putI(const char* name, float x, float z, float yaw = 999, float mul = 1, int mode = -1) { SC s = { V(0, 0, 0), 0, 1 }; return putAt(s, tid(name), x, z, yaw, mul, mode); }
    int putAt(const SC& s, int t, float x, float z, float yaw = 999, float mul = 1, int mode = -1, float y = 0) {
        vec3 p = at(s, x, z); vec3 dd = p - pos; dd.y = 0; float sc = g_types[t].size * mul * s.k * rnd(0.92f, 1.08f);
        if (len(dd) < r * 1.6f + sc * 0.5f) return -1; p.y = y;
        addObj(t, p, yaw > 900 ? rnd(0, 2 * PI) : s.yaw + yaw, sc, mode); if (y > 0) objs.back().perched = true; return (int)objs.size() - 1;
    }
    void sprinkle(float cx, float cz, float ra, float rb, int n, float lo, float hi, int mode = -1) {
        SC s = { V(0, 0, 0), 0, 1 };
        for (int i = 0; i < n; i++) { int t = poolPick(lo, hi); if (t < 0) return; float a = rnd(0, 2 * PI), d = sqrtf(rnd(ra * ra, rb * rb)); putAt(s, t, cx + cosf(a) * d, cz + sinf(a) * d, 999, 1, mode); }
    }
    void sprinkleT(float cx, float cz, float ra, float rb, int n, std::initializer_list<const char*> names, float mul = 1, int mode = -1) {
        SC s = { V(0, 0, 0), 0, 1 };
        for (int i = 0; i < n; i++) { float a = rnd(0, 2 * PI), d = sqrtf(rnd(ra * ra, rb * rb)); putAt(s, tid(*(names.begin() + rndi((int)names.size()))), cx + cosf(a) * d, cz + sinf(a) * d, 999, mul, mode); }
    }
    // stand things on a piece of furniture: on each shelf height (as a fraction of its size), along its front and back edges
    void stock(int base, std::initializer_list<float> ys, float depth, int perRow, float lo, float hi, bool bothSides = true, bool top = false) {
        if (base < 0) return; Obj b = objs[base]; float S = b.scale; float c = cosf(b.yaw), sn = sinf(b.yaw); vec3 ax = V(c, 0, -sn), az = V(sn, 0, c);
        int t0 = poolPick(lo, hi);
        for (float y : ys) for (int side = 0; side < (bothSides ? 2 : 1); side++) for (int i = 0; i < perRow; i++) {
            int t = rnd() < 0.6f ? t0 : poolPick(lo, hi); if (t < 0) continue; if (rnd() < 0.15f) t0 = t;
            float sc = g_types[t].size * rnd(0.9f, 1.1f); float x = (-0.45f + 0.9f * (i + 0.5f) / perRow) * S;
            float z = top ? rnd(-0.4f, 0.4f) * depth * S : (side ? -1 : 1) * (depth * 0.5f * S + g_types[t].hz * sc * 0.15f);
            vec3 p = b.pos + ax * x + az * z; p.y = y * S;
            addObj(t, p, b.yaw + (side ? PI : 0) + rnd(-0.2f, 0.2f), sc, M_STILL); objs.back().perched = true; objs.back().keep = true;
        }
    }
    void scatter(vec3 c, float target) {
        float scale; int t = pickType(target, scale); const ObjType& T = g_types[t];
        int n = 1; if (scale < r * 0.45f) n = 1 + rndi(5); else if (scale < r) n = 1 + rndi(3); if (T.flags & F_WALK) n = 2 + rndi(3); if (T.flags & F_FLOAT) n = 1;
        float spread = scale * 1.6f * sqrtf((float)n) + scale; bool line = rnd() < 0.25f; float la = rnd(0, 2 * PI);
        for (int i = 0; i < n; i++) {
            vec3 off = line ? V(cosf(la), 0, sinf(la)) * ((i - n * 0.5f) * scale * 1.5f) : V(rnd(-1, 1), 0, rnd(-1, 1)) * spread;
            vec3 p = c + off; p.y = 0; vec3 dd = p - pos; dd.y = 0; if (len(dd) < r * 2.5f + scale) continue;
            addObj(t, p, line ? la : rnd(0, 2 * PI), scale * rnd(0.9f, 1.1f));
        }
    }
    // --- set pieces
    vec3 at(const SC& s, float x, float z) const { float c = cosf(s.yaw), sn = sinf(s.yaw); vec3 p = s.c + V(c * x + sn * z, 0, -sn * x + c * z) * s.k; p.y = 0; return p; }
    Obj* put(const SC& s, const char* name, float x, float z, float yawOff = 999, float mul = 1, int mode = -1) {
        int t = tid(name); vec3 p = at(s, x, z); vec3 dd = p - pos; dd.y = 0; float sc = g_types[t].size * mul * s.k * rnd(0.92f, 1.08f);
        if (len(dd) < r * 1.6f + sc * 0.5f) return 0;
        return &addObj(t, p, yawOff > 900 ? rnd(0, 2 * PI) : s.yaw + yawOff, sc, mode);
    }
    void dec(const SC& s, int shape, int pat, float x, float z, float sx, float sz, u32 c1, u32 c2, float yawOff = 0) {
        Decal d; d.pos = at(s, x, z); d.yaw = s.yaw + yawOff; d.sx = sx * s.k; d.sz = sz * s.k; d.shape = (u8)shape; d.pat = (u8)pat; d.c1 = rgb(c1); d.c2 = rgb(c2); decals.push_back(d);
    }
    template<class F> void many(int n, F f) { for (int i = 0; i < n; i++) f(i); }
    const char* pickOf(std::initializer_list<const char*> l) { int i = rndi((int)l.size()); return *(l.begin() + i); }
    void placeSet(int id, vec3 c, float yaw, float k) {
        SC s = { c, yaw, k }; Area a; a.c = c; a.rad = SETS[id].ext * k; areas.push_back(a); statSets++;
        switch (id) {
        case 0: {   // picnic
            dec(s, 0, 1, 0, 0, 1.25f, 1.0f, 0xFF5A6A, 0xFFF4F4);
            many(14, [&](int) { put(s, pickOf({ "cupcake", "apple", "donut", "sushi", "teacup", "strawberry", "cherry", "egg", "ice cream", "pizza slice", "banana", "gumdrop", "candy" }), rnd(-0.55f, 0.55f), rnd(-0.42f, 0.42f)); });
            put(s, "cake", 0.1f, 0.05f); put(s, "mug", -0.4f, 0.3f);
            many(9, [&](int i) { put(s, "ant", 0.75f + i * 0.04f, -0.55f - i * 0.03f, 2.4f, 1, M_WALK); });
            break; }
        case 1: {   // desk mess
            dec(s, 0, 6, 0, 0, 0.62f, 0.46f, 0xFFFFFF, 0x8AB4FF); dec(s, 0, 6, 0.25f, 0.18f, 0.5f, 0.38f, 0xFFFDF0, 0x8AB4FF, 0.4f);
            many(6, [&](int i) { put(s, "crayon", -0.2f + i * 0.035f, 0.12f, 1.5708f); });
            put(s, "pencil", 0.1f, -0.1f, 0.3f); many(2, [&](int i) { put(s, "eraser", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); });
            many(4, [&](int) { put(s, "paperclip", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); }); many(6, [&](int) { put(s, "coin", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); });
            many(3, [&](int) { put(s, "die", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); }); many(4, [&](int) { put(s, "marble", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); });
            many(5, [&](int) { put(s, "lego brick", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); }); many(3, [&](int) { put(s, "thumbtack", rnd(-0.3f, 0.3f), rnd(-0.2f, 0.2f)); });
            put(s, "battery", -0.25f, -0.15f); put(s, "alarm clock", 0.42f, -0.25f); put(s, "book", -0.45f, 0.3f); put(s, "rubik cube", 0.2f, 0.25f);
            break; }
        case 2: {   // garden
            dec(s, 1, 7, 0, 0, 1.4f, 1.4f, 0x9A6A44, 0x6A4028);
            for (int i = 0; i < 4; i++) for (int j = 0; j < 5; j++) put(s, (i & 1) ? "tulip" : "flower", -0.4f + j * 0.2f + rnd(-0.03f, 0.03f), -0.3f + i * 0.2f, 999);
            many(4, [&](int) { put(s, "mushroom", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); }); many(3, [&](int) { put(s, "snail", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); });
            many(2, [&](int) { put(s, "frog", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); }); many(4, [&](int) { put(s, "ladybug", rnd(-0.6f, 0.6f), rnd(-0.6f, 0.6f)); });
            many(3, [&](int) { put(s, "acorn", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); }); many(3, [&](int) { put(s, "butterfly", rnd(-0.6f, 0.6f), rnd(-0.6f, 0.6f)); });
            put(s, "watering can", 0.85f, 0.2f); put(s, "garden gnome", -0.8f, -0.4f, 0.6f);
            break; }
        case 3: {   // toy rug
            dec(s, 1, 5, 0, 0, 2.2f, 2.2f, 0xBDE0FF, 0xFFFFFF);
            many(4, [&](int) { put(s, "toy car", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); }); many(2, [&](int) { put(s, "teddy bear", rnd(-0.8f, 0.8f), rnd(-0.8f, 0.8f)); });
            many(2, [&](int) { put(s, "rubik cube", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); }); many(8, [&](int) { put(s, "lego brick", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); });
            put(s, "beach ball", 0.5f, -0.6f, 999, 0.6f); many(3, [&](int) { put(s, "rubber duck", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); });
            many(5, [&](int) { put(s, "marble", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); }); put(s, "alarm clock", -0.7f, 0.6f); many(2, [&](int) { put(s, "book", rnd(-0.9f, 0.9f), rnd(-0.9f, 0.9f)); });
            many(2, [&](int) { put(s, "balloon", rnd(-0.8f, 0.8f), rnd(-0.8f, 0.8f)); }); put(s, "paper plane", 0, 0);
            break; }
        case 4: {   // park
            dec(s, 0, 0, 0, 0, 30, 2.2f, 0xF0DCB0, 0xE0C898, 0.4f);
            dec(s, 1, 3, 2, 4, 11, 11, 0x6EC8FF, 0xF4DCA0);
            many(3, [&](int) { put(s, "rubber duck", 2 + rnd(-3, 3), 4 + rnd(-3, 3), 999, 7); });
            for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.4f; put(s, "bench", 2 + cosf(a) * 8, 4 + sinf(a) * 8, -a - 1.5708f); }
            many(7, [&](int) { float a = rnd(0, 2 * PI); put(s, "tree", cosf(a) * rnd(11, 14), sinf(a) * rnd(11, 14)); });
            many(3, [&](int i) { put(s, "lamp post", -8 + i * 8, -3); }); many(5, [&](int) { put(s, "person", rnd(-10, 10), rnd(-10, 10)); });
            many(2, [&](int) { put(s, "dog", rnd(-8, 8), rnd(-8, 8)); }); many(3, [&](int) { put(s, "balloon", rnd(-8, 8), rnd(-8, 8), 999, 2.5f); });
            put(s, "ice cream", -6, 6, 999, 5); many(3, [&](int) { put(s, "pigeon" == 0 ? "cat" : "cat", rnd(-10, 10), rnd(-10, 10)); }); put(s, "trash can", -3, -4);
            break; }
        case 5: {   // farm
            dec(s, 0, 4, 6, 0, 18, 12, 0x9A7A4A, 0x7AB858);
            for (int i = 0; i < 11; i++) put(s, "fence", -12 + i * 2.2f, -9, 0); for (int i = 0; i < 8; i++) put(s, "fence", -13.2f, -7.8f + i * 2.2f, 1.5708f);
            put(s, "barn", -6, 4, 0.3f); many(3, [&](int) { put(s, "haystack", rnd(-12, 12), rnd(-6, 10)); });
            many(4, [&](int) { put(s, "cow", rnd(-10, 12), rnd(-8, 8)); }); many(4, [&](int) { put(s, "sheep", rnd(-10, 12), rnd(-8, 8)); });
            many(3, [&](int) { put(s, "pig", rnd(-10, 12), rnd(-8, 8)); }); many(7, [&](int) { put(s, "chicken", rnd(-8, 4), rnd(-4, 8)); });
            put(s, "tractor", 8, -2, 0.5f); put(s, "windmill", 12, 9); put(s, "mailbox", -12, -10.5f);
            break; }
        case 6: {   // street
            dec(s, 0, 2, 0, 0, 110, 8, 0x6A6A84, 0xFFD040); dec(s, 0, 0, 0, 5.6f, 110, 3, 0xE0D8EC, 0xC8C0D8); dec(s, 0, 0, 0, -5.6f, 110, 3, 0xE0D8EC, 0xC8C0D8);
            for (int i = 0; i < 7; i++) { put(s, "house", -45 + i * 15 + rnd(-2, 2), 12.5f, PI); put(s, "house", -45 + i * 15 + rnd(-2, 2), -12.5f, 0); }
            many(4, [&](int i) { put(s, "car", -40 + i * 24 + rnd(-4, 4), 2, PI, 1, M_DRIVE); }); many(4, [&](int i) { put(s, "car", -30 + i * 22 + rnd(-4, 4), -2, 0, 1, M_DRIVE); });
            put(s, "bus", rnd(-30, 30), -2, 0, 1, M_DRIVE);
            many(5, [&](int i) { put(s, "car", -50 + i * 22, (i & 1) ? 3.4f : -3.4f, (i & 1) ? PI : 0); });
            many(8, [&](int i) { put(s, "lamp post", -49 + i * 14, (i & 1) ? 5 : -5); }); many(4, [&](int i) { put(s, "mailbox", -40 + i * 26, (i & 1) ? 7.5f : -7.5f, (i & 1) ? PI : 0); });
            many(3, [&](int) { put(s, "fire hydrant", rnd(-50, 50), rnd(0, 1) > 0.5f ? 6.2f : -6.2f); }); many(6, [&](int) { put(s, "tree", rnd(-50, 50), rnd(0, 1) > 0.5f ? 8 : -8); });
            many(7, [&](int) { put(s, "person", rnd(-50, 50), rnd(0, 1) > 0.5f ? 5.8f : -5.8f); }); many(2, [&](int) { put(s, "bicycle", rnd(-40, 40), 6, 0); });
            many(3, [&](int) { put(s, "trash can", rnd(-50, 50), -6.5f); }); many(4, [&](int i) { put(s, "traffic cone", 20 + i * 1.5f, 0.5f); });
            many(3, [&](int) { put(s, "dog", rnd(-50, 50), 6); }); many(2, [&](int) { put(s, "cat", rnd(-50, 50), -6); });
            break; }
        case 7: {   // beach
            dec(s, 0, 7, 0, 0, 32, 16, 0xF4DCA0, 0xE0BC80); dec(s, 0, 3, 0, -13, 34, 11, 0x5EC8FF, 0xFFFFFF);
            many(4, [&](int i) { put(s, "beach umbrella", -10 + i * 6 + rnd(-1, 1), rnd(0, 5)); });
            many(5, [&](int i) { u32 cc = PALETTE[rndi(NPAL)]; dec(s, 0, 4, -11 + i * 5 + rnd(-1, 1), rnd(-2, 4), 1, 2, cc, 0xFFFFFF, rnd(-0.4f, 0.4f)); });
            many(4, [&](int) { put(s, "beach ball", rnd(-12, 12), rnd(-4, 6)); }); many(5, [&](int) { put(s, "person", rnd(-12, 12), rnd(-4, 6)); });
            many(3, [&](int) { put(s, "penguin", rnd(-12, 12), rnd(-5, 2)); }); put(s, "castle", 6, -3, 999, 0.012f); put(s, "castle", 8, -2, 999, 0.008f);
            many(3, [&](int) { put(s, "ice cream", rnd(-12, 12), rnd(0, 6), 999, 3); }); many(3, [&](int) { put(s, "sneaker", rnd(-12, 12), rnd(0, 6)); });
            put(s, "rubber duck", 2, -10, 999, 15);
            break; }
        case 8: {   // carnival
            dec(s, 1, 5, 0, 0, 110, 110, 0xFFE0A0, 0xFFC8D8);
            put(s, "ferris wheel", 0, 25, 0); many(4, [&](int) { put(s, "hot air balloon", rnd(-40, 40), rnd(-40, 40)); });
            many(8, [&](int i) { float a = i * 0.785f; put(s, "tent", cosf(a) * 30, sinf(a) * 30, -a, 3); }); put(s, "castle", -25, -15, 999, 0.3f);
            put(s, "rocket", 25, -20); many(8, [&](int) { put(s, "balloon", rnd(-40, 40), rnd(-40, 40), 999, 12); });
            dec(s, 0, 0, 0, -40, 120, 3, 0x9A7A5A, 0x7A5A3A); put(s, "train", -30, -40, 0, 1, M_DRIVE); put(s, "train", 20, -40, 0, 1, M_DRIVE);
            many(8, [&](int) { put(s, "person", rnd(-35, 35), rnd(-35, 35), 999, 1); }); many(3, [&](int) { put(s, "elephant", rnd(-35, 35), rnd(-35, 35)); });
            many(2, [&](int) { put(s, "giraffe", rnd(-35, 35), rnd(-35, 35)); });
            break; }
        case 9: {   // city
            for (int i = -1; i <= 1; i++) { dec(s, 0, 2, 0, i * 110.0f, 420, 22, 0x6A6A84, 0xFFD040); dec(s, 0, 2, i * 110.0f, 0, 420, 22, 0x6A6A84, 0xFFD040, 1.5708f); }
            for (int bx = -1; bx <= 1; bx += 2) for (int bz = -1; bz <= 1; bz += 2) { many(4, [&](int) { bool tall = rnd() < 0.35f; put(s, tall ? "skyscraper" : "tower block", bx * 55 + rnd(-25, 25), bz * 55 + rnd(-25, 25), 0, tall ? rnd(0.5f, 0.9f) : rnd(0.6f, 1.3f)); }); }
            for (int bx = -1; bx <= 1; bx += 2) many(2, [&](int) { put(s, "tower block", bx * 165 + rnd(-20, 20), rnd(-150, 150), 0); });
            many(6, [&](int i) { put(s, "bus", rnd(-200, 200), (i & 1) ? 5.0f : -5.0f + 110 * (i % 3 - 1), (i & 1) ? PI : 0, 1, M_DRIVE); });
            many(10, [&](int) { put(s, "car", rnd(-200, 200), rnd(-1, 1) > 0 ? 4 : -4, 0, 1, M_DRIVE); }); put(s, "stadium", 165, 165, 0.3f, 0.8f); put(s, "lighthouse", -165, -165);
            break; }
        case 10: {  // desert
            dec(s, 0, 7, 0, 0, 900, 700, 0xF4D49A, 0xE0B070);
            many(3, [&](int i) { put(s, "pyramid", -150 + i * 150 + rnd(-30, 30), rnd(50, 150)); }); many(4, [&](int) { put(s, "stone head", rnd(-300, 300), rnd(-200, 100), 999); });
            many(6, [&](int) { put(s, "potted cactus", rnd(-350, 350), rnd(-250, 250), 999, 150); }); many(2, [&](int) { put(s, "ufo", rnd(-200, 200), rnd(-200, 200), 999, 2); });
            many(3, [&](int) { put(s, "elephant", rnd(-300, 300), rnd(-300, 300), 999, 6); }); put(s, "desert island", 280, -250, 999, 0.05f);
            break; }
        case 11: {  // mountains
            dec(s, 1, 3, 0, -1500, 3500, 3500, 0x6EC8FF, 0xFFFFFF);
            many(8, [&](int i) { put(s, i % 3 == 2 ? "volcano" : "mountain", -6000 + i * 1600 + rnd(-300, 300), 2500 + rnd(-800, 800)); });
            many(5, [&](int) { put(s, "cloud", rnd(-6000, 6000), rnd(-3000, 3000), 999, 8); }); many(6, [&](int) { put(s, "hill", rnd(-6000, 6000), rnd(-6000, 0), 999, 3); });
            put(s, "desert island", 0, -1500, 999, 0.6f);
            break; }
        case 12: {  // space junk
            dec(s, 1, 5, 0, 0, 5e7f, 5e7f, 0x4A3A80, 0x5A4A98);
            many(4, [&](int) { put(s, "moon", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f)); }); many(2, [&](int) { put(s, "planet", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f)); });
            many(14, [&](int) { put(s, "asteroid", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f), 999, rnd(10, 40)); }); many(3, [&](int) { put(s, "comet", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f), 999, 60); });
            many(3, [&](int) { put(s, "space station", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f), 999, 1500); }); many(3, [&](int) { put(s, "ufo", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f), 999, 2e5f); });
            put(s, "rocket", rnd(-2e7f, 2e7f), rnd(-2e7f, 2e7f), 999, 5e4f);
            break; }
        }
    }
    bool trySet(float dmin) {
        int ids[NSETS]; int n = 0; float k = 1;
        for (int i = 0; i < NSETS; i++) if (SETS[i].m > r * 0.2f && SETS[i].m < r * 1.3f && SETS[i].ext < r * 24) ids[n++] = i;
        int id;
        if (n == 0 || rnd() < 0.3f) { id = rndi(NSETS); k = r * rnd(0.35f, 1.0f) / SETS[id].m; if (SETS[id].ext * k > r * 24) return false; }   // a giant (or teeny) version
        else id = ids[rndi(n)];
        float ext = SETS[id].ext * k;
        for (int tries = 0; tries < 4; tries++) {
            float a = heading + (rnd() + rnd() - 1.0f) * 1.3f, d = dmin + ext; vec3 c = pos + V(sinf(a), 0, cosf(a)) * d; c.y = 0;
            bool ok = true; for (const Area& ar : areas) { vec3 dd = ar.c - c; if (len(dd) < ar.rad + ext) { ok = false; break; } }
            if (!ok) continue;
            placeSet(id, c, rnd(0, 2 * PI), k); return true;
        }
        return false;
    }
    void spawnGroup(float dmin, float dmax, bool front) {
        if (front && level < 0 && objs.size() < 2600 && rnd() < 0.45f && trySet(dmin)) return;
        float a = front ? heading + (rnd() + rnd() + rnd() - 1.5f) * 1.6f : rnd(0, 2 * PI), d = rnd(dmin, dmax);
        vec3 c = pos + V(sinf(a), 0, cosf(a)) * d; c.y = 0;
        float u = rnd(), lr = u < 0.8f ? rnd(-3.4f, -0.05f) : rnd(0.05f, 1.9f);
        scatter(c, r * powf(2.0f, lr));
    }
    int relevantCount() const { if (objs.size() > (level >= 0 ? 6500u : 3200u)) return 1 << 20; int n = 0; float R2 = r * 44 * r * 44; for (const Obj& o : objs) { if (o.scale < r * 0.06f || o.scale > r * 1.3f) continue; vec3 d = o.pos - pos; if (d.x * d.x + d.z * d.z < R2) n++; } return n; }
    int TARGET() const { return level >= 0 ? 420 : 560; }
    void fill() { for (int k = 0; k < 2000 && relevantCount() < TARGET(); k++) spawnGroup(r * 2.5f, r * 42, false); }

    // ---------------- feedback
    void popup(const std::string& s, vec3 c, bool big = false) { Popup p; p.text = s; p.col = c; p.t = 0; p.big = big; pops.push_back(p); if (pops.size() > 6) pops.erase(pops.begin()); }
    static std::string nameOf(const Obj& o) {
        const ObjType& T = g_types[o.type]; float k = o.scale / T.size; std::string pre;
        if (k > 1e12f) pre = "omniversal "; else if (k > 1e6f) pre = "cosmic "; else if (k > 1000) pre = "colossal "; else if (k > 30) pre = "giant "; else if (k > 3) pre = "big "; else if (k < 0.05f) pre = "itty-bitty "; else if (k < 0.33f) pre = "teeny ";
        return (o.gold ? "golden " : "") + pre + T.name;
    }
    void sfx(int id, float g, float rate = 1, float pan = 0) { if (au && (mode == PLAY || mode == RESULTS)) au->play(id, g, rate, pan); }
    void say(const std::string& s, int who = 0) { talkText = s; talkT = 0; talkShown = 0; talkDur = 2.2f + s.size() * 0.05f; talkWho = who; }
    void burst(vec3 c, int n, float spd, bool gold = false) { for (int k = 0; k < n; k++) { Bit b; b.p = c; b.v = V(rnd(-1, 1), rnd(0.3f, 1.4f), rnd(-1, 1)) * spd; b.life = b.max = rnd(0.4f, 0.9f); b.size = r * rnd(0.05f, 0.1f); b.col = gold ? rgb(rnd() < 0.5f ? 0xFFD040 : 0xFFF4A0) : rgb(PALETTE[rndi(NPAL)]); b.kind = gold ? 2 : 0; bits.push_back(b); } }

    void pick(size_t i) {
        Obj o = objs[i]; objs[i] = objs.back(); objs.pop_back();
        const ObjType& T = g_types[o.type];
        Xf ori = xfYaw(o.yaw, V(0, 0, 0));
        vec3 cen = o.pos + V(0, T.height * 0.5f * o.scale, 0);
        vec3 dir = norm(cen - pos);
        float dd = r * CORE * 0.97f + o.scale * 0.12f;
        Xf W0 = ori; W0.x = W0.x * o.scale; W0.y = W0.y * o.scale; W0.z = W0.z * o.scale; W0.t = o.pos;
        Xf W = W0; W.t = pos + dir * dd - rot(W, V(0, T.height * 0.5f, 0));
        Stuck s; s.type = o.type; s.seed = o.seed; s.scale = o.scale; s.dist = dd; s.anim = 0; s.gold = o.gold;
        s.local.x = rotT(R, W.x); s.local.y = rotT(R, W.y); s.local.z = rotT(R, W.z); s.local.t = rotT(R, W.t - pos);
        s.from = s.local; s.from.t = rotT(R, W0.t - pos); s.dirL = rotT(R, dir); s.off = s.local.t - s.dirL * dd;
        s.fresh = mode == PLAY && !found[o.type]; stuck.push_back(s);
        // growth, with a bonus for combos and golden things
        if (comboT < 1.3f) combo++; else combo = 1; comboT = 0; bestCombo = tmax(bestCombo, combo);
        double mult = (o.gold ? 5.0 : 1.0) * (1.0 + 0.02 * tmin(combo, 30));
        vol += growK * mult * (double)o.scale * o.scale * o.scale;
        // anything that was standing on it falls off
        dropPerched(o); things++; pulse = tmin(1.0f, pulse + o.scale / r * 0.6f);
        // music: chained pickups climb the scale
        static const int PENTA[5] = { 0, 2, 4, 7, 9 };
        if (popTimer > 0.7f) popNote = 0; else popNote = tmin(popNote + 1, 12); popTimer = 0;
        float semi = PENTA[popNote % 5] + 12.0f * (popNote / 5) - 5 + (o.scale > r * 0.5f ? -12 : 0) + (au ? (float)au->mus.key : 0);
        float rate = powf(2.0f, semi / 12.0f); float pan = clampf(dot(cen - camPos, camR) / (r * 4), -0.8f, 0.8f);
        sfx(o.scale > r * 0.55f ? S_GULP : S_POP, 0.5f, rate, pan);
        if (T.snd != S_POP && T.snd != S_THUD) sfx(T.snd, 0.45f, rnd(0.9f, 1.15f), pan);
        burst(cen, o.gold ? 16 : 6, r * 3, o.gold);
        if (o.gold) { goldens++; sfx(S_SPARKLE, 0.5f); }
        if (powCd <= 0 && (o.scale > r * 0.6f || o.gold)) { static const char* W_[6] = { "MAGNIFICENT!", "SPLENDID!", "DELICIOUS!", "BRAVO!", "GULP!", "SUPERB!" }; pow_(W_[rndi(6)], 7, rgb(PALETTE[rndi(NPAL)]), true); powCd = 1.2f; }
        bool isNew = mode == PLAY && !found[o.type]; if (mode == PLAY) found[o.type] = 1;
        if (isNew) { newFound++; recent.push_back(o.type); if (recent.size() > 40) recent.erase(recent.begin()); }
        if (isNew && mode == PLAY) { sfx(S_NEW, 0.45f); popup("NEW! " + nameOf(o), rgb(0xFFE14D), true); }
        else popup(nameOf(o), o.gold ? rgb(0xFFD040) : partColor(1, o.seed));
        // the Mayor's order
        if (req.on) { bool match = req.kind == 0 ? o.cls == req.cls : (T.tags & (1 << req.tag)) != 0; if (match) { req.got++; sfx(S_DING, 0.3f, 1 + req.got * 0.04f); if (req.got >= req.need) finishRequest(true); } }
    }
    void dropPerched(const Obj& o) {   // anything that was standing on o falls off
        const ObjType& T = g_types[o.type]; float hx = T.hx * o.scale * 1.05f, hz = T.hz * o.scale * 1.6f, top = T.height * o.scale * 1.05f; float c = cosf(o.yaw), sn = sinf(o.yaw);
        for (Obj& q : objs) if (q.perched) { vec3 d = q.pos - o.pos; float lx = d.x * c - d.z * sn, lz = d.x * sn + d.z * c; if (fabsf(lx) < hx && fabsf(lz) < hz && q.pos.y <= top) { q.perched = false; q.air = true; q.vel = V(rnd(-0.3f, 0.3f), 0.5f, rnd(-0.3f, 0.3f)) * q.scale; q.spin = rnd(-3, 3); } }
    }
    void bury(const Stuck& s) { const ObjType& T = g_types[s.type]; addLump(norm(s.dirL), partColor(T.parts[T.bigPart].col, s.seed), s.gold); }
    void addLump(vec3 d, vec3 col, bool gold) {
        Lump l; vec3 t1 = norm(cross(d, fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0))), t2 = cross(d, t1);
        float a = rnd(0, 2 * PI); vec3 u = t1 * cosf(a) + t2 * sinf(a), w = cross(d, u);
        float sz = rnd(0.22f, 0.38f); l.prim = (u8)(rnd() < 0.55f ? PR_SPHERE : PR_CUBE);
        l.local.x = u * (sz * rnd(0.8f, 1.3f)); l.local.y = d * (sz * (l.prim == PR_CUBE ? 0.5f : 0.75f)); l.local.z = w * (sz * rnd(0.7f, 1.1f)); l.local.t = d * (CORE * 0.97f);
        l.col = col; l.gold = gold;
        if (lumps.size() < 420) lumps.push_back(l); else { lumps[lumpNext] = l; lumpNext = (lumpNext + 1) % lumps.size(); }
        // the core takes on the average colour of what's on it, a little darker, so gaps between lumps don't stand out
        coreCol = mix(coreCol, col * 0.7f, 0.03f);
    }
    void knockOff(int n, vec3 away) {
        for (int k = 0; k < n && !stuck.empty(); k++) {
            int i = (int)stuck.size() - 1 - rndi(tmin(30, (int)stuck.size())); Stuck s = stuck[i]; stuck.erase(stuck.begin() + i);
            vec3 c = pos + rot(R, s.local.t); vec3 out = norm(c - pos);
            Obj& o = addObj(s.type, V(c.x, tmax(c.y, 0.0f), c.z), rnd(0, 2 * PI), s.scale, M_STILL); o.seed = s.seed; o.gold = s.gold;
            o.vel = (norm(out + away) * 3.5f + V(0, 5, 0)) * r * rnd(0.7f, 1.2f); o.noPick = 1.2f; o.spin = rnd(-12, 12); o.air = true;
            vol -= growK * 0.8 * (double)s.scale * s.scale * s.scale; double mn = (double)startR() * startR() * startR(); if (vol < mn) vol = mn;
            sfx(S_PLINK, 0.25f, rnd(0.8f, 1.3f));
        }
    }

    // ---------------- the Mayor: orders and events
    void startRequest() {
        int ccount[8] = {}, tcount[8] = {}; float R2 = r * r * 46 * 46;
        for (const Obj& o : objs) { if (o.scale > r * 1.25f || o.scale < r * 0.04f) continue; vec3 d = o.pos - pos; if (d.x * d.x + d.z * d.z > R2) continue; if (o.cls >= 0) ccount[(int)o.cls]++; int tg = g_types[o.type].tags; for (int b = 0; b < 8; b++) if (tg & (1 << b)) tcount[b]++; }
        int opts[16], no = 0; for (int c = 0; c < 8; c++) if (ccount[c] >= 14) opts[no++] = c; for (int b = 0; b < 8; b++) if (tcount[b] >= 14) opts[no++] = 8 + b;
        if (!no) { nextBeat = 6; return; }
        int pick_ = opts[rndi(no)]; int cnt = pick_ < 8 ? ccount[pick_] : tcount[pick_ - 8];
        statReq++; req.on = true; req.kind = pick_ < 8 ? 0 : 1; req.cls = pick_ < 8 ? pick_ : 0; req.tag = pick_ < 8 ? 0 : pick_ - 8; req.got = 0;
        req.need = (int)clampf(cnt / 3.0f, 5, 15); req.total = req.left = 45.0f + req.need * 2.5f;
        req.what = req.kind == 0 ? std::string(CNAME[req.cls]) + " THINGS" : std::string(TAGNAME[req.tag]);
        char b[200]; static const char* L[4] = { "Quack! Mayor Duck here. Roll me up %d %s, and be quick about it!", "I simply MUST have %d %s for my museum! Chop chop!",
            "Attention, sticky citizen! Bring me %d %s, pronto!", "Ooh, I'm feeling peckish for %d %s. Go go go!" };
        snprintf(b, sizeof b, L[rndi(4)], req.need, req.what.c_str()); say(b); sfx(S_DING, 0.4f);
    }
    void finishRequest(bool ok) {
        req.on = false; nextBeat = rnd(14, 22); beatIsEvent = true;
        if (ok) { statReqOk++; vol *= 1.33; spurtT = 2.5f; sfx(S_FANFARE, 0.6f, 1.12f); burst(pos + V(0, r, 0), 50, r * 6); popup("GROWTH SPURT!", rgb(0xFF7FE0), true);
            static const char* L[4] = { "MAGNIFICENT! Have a growth spurt on me!", "Quack-tastic! You're my favourite blob!", "Yes yes YES! Bigger for you!", "Splendid! The museum thanks you!" }; say(L[rndi(4)]); }
        else { sfx(S_SAD, 0.5f); static const char* L[3] = { "Time's up! I forgive you. I am famously generous.", "No %s?! Fine. I didn't want them. I am above wanting.", "Too slow! But I'm still magnificent, so it evens out." }; char b[160]; snprintf(b, sizeof b, L[rndi(3)], req.what.c_str()); say(b); }
    }
    void startEvent() {
        int k = 1 + rndi(4); ev.kind = k; statEv++; ev.acc = 0; beatIsEvent = false;
        float target = r * rnd(0.25f, 0.6f), sc; ev.type = pickType(target, sc);
        if (k == 2) { int tries = 0; while (!(g_types[ev.type].flags & F_WALK) && tries++ < 40) ev.type = pickType(r * rnd(0.3f, 0.8f), sc); if (!(g_types[ev.type].flags & F_WALK)) k = ev.kind = 1; }
        std::string nm = upper(g_types[ev.type].name); char b[200];
        if (k == 1) { ev.left = 12; ev.name = "RAINING " + nm + "S!"; snprintf(b, sizeof b, "Look up! It's raining %sS! Catch them before they land!", nm.c_str()); }
        else if (k == 2) { ev.left = 14; ev.name = nm + " PARADE!"; snprintf(b, sizeof b, "It's the annual %s PARADE! Roll right through it!", nm.c_str());
            vec3 f = fwd(), side = V(f.z, 0, -f.x); vec3 c = pos + f * (r * 16) - side * (r * 14);
            for (int i = 0; i < 16; i++) { float s = r * rnd(0.3f, 0.7f); Obj& o = addObj(ev.type, c + side * (i * r * 1.8f) + f * rnd(-1, 1) * r, 0, s, M_WALK); o.walkYaw = atan2f(side.x, side.z); o.wanderT = 30; } }
        else if (k == 3) { ev.left = 7; ev.name = "MAGNET MODE!"; snprintf(b, sizeof b, "MAGNET MODE! Little things nearby want to be your friend!"); }
        else { ev.left = 18; ev.name = "GOLDEN HOUR!"; snprintf(b, sizeof b, "GOLDEN HOUR! Shiny golden things are worth five times as much!"); }
        say(b); sfx(S_FANFARE, 0.45f, 0.9f);
    }
    void endEvent() { ev.kind = 0; nextBeat = rnd(12, 20); }

    // ---------------- story mode: cutscenes, the clock, results
    int talkWho = WHO_DUCK; float gooseShow = 0, heckleT = 60;
    int starsFor(double D) const { if (level < 0) return 0; const LevelDef& L = levels()[level]; return D >= L.goalD * 2.5 ? 3 : D >= L.goalD * 1.5 ? 2 : D >= L.goalD ? 1 : 0; }
    // afterScene: 0 start playing the level, 1 back to level select, 2 the level's intro next, 3 this level's special next
    int special = -1; u32 seenSpecials = 0; float rollCardT = 9;
    void music(int style, u32 seed) { if (au) au->setStyle(style, seed); }
    void startScene(const std::vector<Line>& s, int after) { script = s; lineIdx = 0; lineT = 0; lineShown = 0; afterScene = after; mode = CUTSCENE; modeT = 0; talkText.clear(); if (script.empty()) endScene(); }
    int specialAfter(int lv) const { for (int i = 0; i < NSPECIALS; i++) if (specials()[i].after == lv) return i; return -1; }
    void startSpecial(int id, int after) { special = id; const SpecialDef& S = specials()[id]; music(S.music, 101 + id * 17); startScene(S.lines, after); if (au) au->play(S_GONG, 0.5f); }
    void endScene() {
        if (special >= 0) seenSpecials |= 1u << special;
        int was = special; special = -1;
        if (afterScene == 2) { music(levels()[level].music, 7 + level * 31); startScene(levels()[level].intro, 0); return; }
        if (afterScene == 3) { int sp = specialAfter(level); if (sp >= 0 && was < 0) { startSpecial(sp, 1); return; } }
        if (afterScene == 0) { mode = PLAY; modeT = 0; hintT = 0; heckleT = rnd(45, 70); nextBeat = 14; rollCardT = 0; if (au) au->play(S_TAIKO, 0.8f); }
        else { level = -1; autoplay = true; reset(); mode = SELECT; modeT = 0; music(0, 1); }
    }
    void advanceScene() {
        if (mode != CUTSCENE || script.empty()) return;
        if (special >= 0 && modeT < 2.4f) { modeT = 2.4f; return; }
        int n = (int)strlen(script[lineIdx].text); if (lineShown < n) { lineShown = n; lineT = n / 40.0f; return; }
        lineIdx++; lineT = 0; lineShown = 0; if (au) au->play(S_TICK, 0.35f, 1.2f);
        if (lineIdx >= (int)script.size()) endScene();
    }
    void updateScene(float dt) {
        if (script.empty()) return; if (special >= 0 && modeT < 2.4f) { duckShow = gooseShow = 0; return; }   // the title card first
        const Line& l = script[lineIdx]; lineT += dt; int n = (int)strlen(l.text); int show = tmin(n, (int)(lineT * 40));
        while (lineShown < show) { char ch = l.text[lineShown++]; if (lineShown % 3 == 0 && ch != ' ' && au && l.who != WHO_SIGN) au->play(l.who == WHO_GOOSE ? S_HONK : S_BABBLE, l.who == WHO_GOOSE ? 0.12f : 0.3f, l.who == WHO_GOOSE ? rnd(1.3f, 1.6f) : l.who == WHO_PIP ? rnd(1.6f, 2.0f) : rnd(0.85f, 1.35f)); }
        duckShow = clampf(duckShow + (l.who == WHO_DUCK ? dt : -dt) * 4, 0, 1); gooseShow = clampf(gooseShow + (l.who == WHO_GOOSE ? dt : -dt) * 4, 0, 1);
        camYaw += dt * 0.08f;
    }
    void finishLevel() {
        double D = 2.0 * r; lastStars = starsFor(D); mode = RESULTS; modeT = 0; talkText.clear(); req.on = false; ev.kind = 0; pows.clear();
        if (lastStars > stars[level]) stars[level] = lastStars; if (D > levelBest[level]) levelBest[level] = (float)D;
        pickTrophies();
        if (au) au->play(S_GONG, 0.7f);
    }
    void finishDaily() {
        double D = 2.0 * r; lastStars = 0; dailyNewBest = D > dailyBest; if (dailyNewBest) dailyBest = (float)D; if (D > bestD) bestD = (float)D;
        mode = RESULTS; modeT = 0; talkText.clear(); req.on = false; ev.kind = 0; pows.clear(); pickTrophies();
        if (au) au->play(S_GONG, 0.7f);
    }
    void pickTrophies() {   // up to four labelled things for the results turntable: the biggest, a golden one, a brand-new find
        trophies.clear(); std::vector<int> ord; for (int i = 0; i < (int)stuck.size(); i++) if (stuck[i].dist + stuck[i].scale * 0.5f >= r * CORE * 1.02f) ord.push_back(i);
        std::sort(ord.begin(), ord.end(), [&](int a, int b) { return stuck[a].scale > stuck[b].scale; });
        auto has = [&](int i) { for (const Trophy& t : trophies) if (t.idx == i || stuck[t.idx].type == stuck[i].type) return true; return false; };
        auto add = [&](int i, const char* what, vec3 c) { if (i < 0 || has(i) || trophies.size() >= 4) return; Trophy t; t.idx = i; t.label = std::string(what) + (stuck[i].gold ? "golden " : "") + g_types[stuck[i].type].name; t.col = c; trophies.push_back(t); };
        for (int k = 0, n = 0; k < (int)ord.size() && n < 2; k++) if (!has(ord[k])) { add(ord[k], n == 0 ? "BIGGEST: " : "HUGE: ", rgb(0xFFE14D)); n++; }
        for (int i : ord) if (stuck[i].gold) { add(i, "SHINY: ", rgb(0xFFD040)); break; }
        for (int i : ord) if (stuck[i].fresh) { add(i, "NEW: ", rgb(0x7CE0FF)); break; }
    }
    void afterResults() { if (level < 0) { daily = false; autoplay = true; reset(); mode = TITLE; modeT = 0; music(0, 1); return; }
        const LevelDef& L = levels()[level]; int sp = specialAfter(level); bool show = lastStars && sp >= 0 && !(seenSpecials & (1u << sp));
        startScene(lastStars ? L.win : L.lose, show ? 3 : 1); }
    void startLevel(int lv) { level = lv; autoplay = false; mode = CUTSCENE; reset(); duckShow = gooseShow = 0; special = -1;
        int sp = specialAfter(lv - 1); if (lv == 0 && sp >= 0 && !(seenSpecials & 1u)) { startSpecial(sp, 2); return; }
        music(levels()[lv].music, 7 + lv * 31); startScene(levels()[lv].intro, 0); }
    void replaySpecial(int id) { level = -1; autoplay = true; reset(); duckShow = gooseShow = 0; startSpecial(id, 1); }
    // comic sound-effect words that pop up over the action
    struct Pow { std::string s; float x, y, t, size; vec3 c; bool rb; };
    std::vector<Pow> pows; float powCd = 0, gorT = 0;
    void pow_(const std::string& s, float size, vec3 c, bool rb = false) { if (mode != PLAY || pows.size() > 5) return; Pow p; p.s = s; p.x = rnd(0.25f, 0.75f); p.y = rnd(0.22f, 0.5f); p.t = 0; p.size = size; p.c = c; p.rb = rb; pows.push_back(p); }
    void heckle() {
        static const char* G[] = { "HONK! Is that ball for ants?", "Vote Goose! Gold statues for everyone! HONK!", "I've seen bigger meatballs.", "HONK HONK. That's goose for 'boring'.",
            "My statue is shinier than your ball.", "Roll, roll, roll your... whatever that is. HONK.", "Is it supposed to be that lumpy?", "Tick tock, little ball! HONK!" };
        say(G[rndi(8)], WHO_GOOSE); }
    void updateMayor(float dt) {
        bool g = talkWho == WHO_GOOSE;
        if (talkText.size()) { talkT += dt; int show = tmin((int)talkText.size(), (int)(talkT * 32)); while (talkShown < show) { char ch = talkText[talkShown++]; if (talkShown % 3 == 0 && ch != ' ' && au && mode == PLAY) au->play(g ? S_HONK : S_BABBLE, g ? 0.12f : 0.32f, g ? rnd(1.3f, 1.6f) : rnd(0.85f, 1.35f)); } if (talkT > talkDur) talkText.clear(); }
        duckShow = clampf(duckShow + (talkText.size() && !g ? dt : -dt) * 3.5f, 0, 1); gooseShow = clampf(gooseShow + (talkText.size() && g ? dt : -dt) * 3.5f, 0, 1);
        if (mode == SELECT) return;
        if (level >= 0 && mode == PLAY && !talkText.size()) { heckleT -= dt; if (heckleT <= 0) { heckleT = rnd(50, 80); heckle(); } }
        if (mode == TITLE) { if (!talkText.size() && time > 1.0f && fmodf(time, 14.0f) < dt * 1.5f) { static const char* L[3] = { "Welcome to KARAMATI! Press ENTER and roll up EVERYTHING in my honour!", "I'm Mayor Duck. Everything you see is mine, and soon it'll be on a ball!", "Nobody has ever been this magnificent. I've checked." }; say(L[rndi(3)]); } return; }
        if (req.on) { req.left -= dt; if (req.left <= 0) finishRequest(false); }
        if (ev.kind) {
            ev.left -= dt; ev.acc += dt;
            if (ev.kind == 1) while (ev.acc > 0.12f) { ev.acc -= 0.12f; vec3 f = fwd(), side = V(f.z, 0, -f.x); vec3 p = pos + f * (r * rnd(1, 14)) + side * (r * rnd(-8, 8)); p.y = r * rnd(8, 14);
                Obj& o = addObj(ev.type, p, rnd(0, 2 * PI), r * rnd(0.2f, 0.6f), M_STILL); o.pos.y = p.y; o.air = true; o.vel = V(0, -r * 2, 0); o.spin = rnd(-4, 4); }
            if (ev.kind == 1 || ev.kind == 3 || ev.kind == 4) { if (ev.acc > 1e9f) ev.acc = 0; }
            if (ev.left <= 0) endEvent();
        }
        if (!req.on && !ev.kind) { nextBeat -= dt; if (nextBeat <= 0) { if (beatIsEvent) startEvent(); else startRequest(); } }
    }

    // ---------------- simulation
    void autopilot(Input& in) {
        in.steer = 0; in.throttle = 1; in.boost = false; vec3 f = fwd(); float best = 1e30f; vec3 goal = pos + f * r * 5; bool danger = false; float dangerSide = 0;
        for (const Obj& o : objs) {
            vec3 d = o.pos - pos; d.y = 0; float dl = len(d); if (dl > r * 30 || dl < 1e-6f) continue; float ca = dot(d * (1 / dl), f);
            if (o.scale < r * PICK * 0.95f) { if (ca < 0.2f || (o.mode == M_FLY && o.pos.y > r * 1.6f)) continue; float score = dl * (1.6f - ca) / tmax(o.scale / r, 0.05f); if (score < best) { best = score; goal = o.pos; } }
            else if (dl < r * 3.5f + o.scale && ca > 0.6f) { danger = true; dangerSide = dot(d, V(f.z, 0, -f.x)) > 0 ? 1.0f : -1.0f; }
        }
        vec3 g = goal - pos; float want = atan2f(g.x, g.z); float diff = wrapAngle(want - heading); in.steer = clampf(diff * 2.5f, -1, 1);
        if (fabsf(diff) > 0.7f && len(g) < r * 5) in.throttle = -0.8f;   // slow down to turn, or it orbits its target forever
        if (danger) in.steer = dangerSide > 0 ? -1.0f : 1.0f;
        if (popTimer > 6) { in.steer = sinf(time * 0.3f) * 0.6f; in.throttle = 1; }
        if (time - contactT < 0.6f) { float away = atan2f(contactN.x, contactN.z); in.steer = clampf(wrapAngle(away - heading) * 3, -1, 1); in.throttle = 0.5f; }
        if (stunT > 0) in.throttle = -1;
        // wedged against something big for a while? back off and swing round
        apT += 1 / 60.0f; if (apT > 4) { if (len(pos - apPos) < r * 2) { apEsc = 2.5f; apDir = rnd() < 0.5f ? -1.0f : 1.0f; } apT = 0; apPos = pos; }
        if (apEsc > 0) { apEsc -= 1 / 60.0f; in.steer = apDir; in.throttle = apEsc > 1.6f ? -1.0f : 1.0f; }
    }
    vec3 apPos = { 0, 0, 0 }; float apT = 0, apEsc = 0, apDir = 1;
    void update(float dt, Input in) {
        time += dt; modeT += dt; popTimer += dt; hintT += dt; comboT += dt; spurtT = tmax(0.0f, spurtT - dt); pulse = tmax(0.0f, pulse - dt * 2.5f);
        if (mode == RESULTS) { auto at = [&](float th) { return modeT - dt < th && modeT >= th && au; };
            bool cheer = lastStars > 0 || (level < 0 && dailyNewBest); if (at(1.3f)) { au->play(cheer ? S_FANFARE : S_SAD, 0.6f); if (cheer) { au->play(S_YAY, 0.45f); au->play(S_CHEER, 0.4f); } else au->play(S_SLIDEDOWN, 0.4f); }
            for (int k = 0; k < lastStars; k++) if (at(1.8f + k * 0.45f)) au->play(S_DING, 0.6f, 1 + k * 0.26f); return; }
        for (Pow& p : pows) p.t += dt; while (!pows.empty() && pows[0].t > 1.3f) pows.erase(pows.begin());
        rollCardT += dt; powCd -= dt;
        if (mode == PLAY && rollCardT - dt < 0.95f && rollCardT >= 0.95f && au) { au->play(S_TAIKO, 0.9f, 1.15f); au->play(S_WAHOO, 0.5f); }
        if (mode == PAUSE) return;
        if (mode == CUTSCENE) { updateScene(dt); return; }
        if (autoplay) autopilot(in);
        if (level >= 0 && mode == PLAY) {
            levelT -= dt; const LevelDef& L = levels()[level];
            if (!goalHit && 2 * r >= L.goalD) { goalHit = true; goalT = 0; sfx(S_FANFARE, 0.7f, 1.0f); sfx(S_CHEER, 0.5f); burst(pos + V(0, r * 1.5f, 0), 60, r * 6);
                say("As I predicted! Keep rolling for more stars, or press ENTER to bask in it!"); }
            if (goalT >= 0) goalT += dt;
            if (levelT <= 10 && levelT + dt > 10) say(goalHit ? "Ten seconds! Grab everything you can!" : "Ten seconds left! Hurry hurry HURRY!");
            if (levelT > 0 && levelT < 10 && (int)levelT != (int)(levelT + dt)) sfx(S_TICK, 0.6f, 1.4f);
            if (levelT <= 0) { levelT = 0; finishLevel(); return; }
        }
        if (daily && level < 0 && mode == PLAY) {
            dailyT -= dt;
            if (dailyT <= 10 && dailyT + dt > 10) say("Ten seconds! Make it count, it's on the record!");
            if (dailyT > 0 && dailyT < 10 && (int)dailyT != (int)(dailyT + dt)) sfx(S_TICK, 0.6f, 1.4f);
            if (dailyT <= 0) { dailyT = 0; finishDaily(); return; }
        }
        updateMayor(dt);
        if (comboT > 1.3f && combo >= 8) { char b[64]; snprintf(b, sizeof b, "%d COMBO! SWEET!", combo); popup(b, rgb(0xFF7FE0), true); combo = 0; }
        if (comboT > 1.3f) combo = 0;
        // ball
        float turn = 2.3f * (stunT > 0 ? 0.35f : 1.0f); heading = wrapAngle(heading + in.steer * turn * dt);
        if (in.boost && boostCd <= 0) { boostT = 0.55f; boostCd = 2.0f; sfx(S_WHOOSH, 0.6f); }
        boostT -= dt; boostCd -= dt; stunT -= dt; shake = tmax(0.0f, shake - dt * 2);
        vec3 f = fwd(); float th = clampf(in.throttle, -1, 1);
        float sp = r * (th >= 0 ? lerpf(2.7f, 5.4f, th) : lerpf(2.7f, 0.3f, -th)); if (boostT > 0) sp = r * 10;
        float k = stunT > 0 ? 0.5f : (boostT > 0 ? 6.0f : 3.0f); float a = 1 - expf(-k * dt);
        if (stunT <= 0) { vel.x += (f.x * sp - vel.x) * a; vel.z += (f.z * sp - vel.z) * a; } else { vel.x *= 1 - a * 0.3f; vel.z *= 1 - a * 0.3f; }
        vel.y -= r * 30 * dt; pos += vel * dt;
        if (pos.y < r) { pos.y = r; vel.y = vel.y < -r * 3 ? -vel.y * 0.3f : 0; }
        vec3 hv = V(vel.x, 0, vel.z); float hs = len(hv);
        if (hs > 1e-9f) { vec3 ax = norm(cross(V(0, 1, 0), hv)); float ang = hs * dt / r; R.x = rotAxis(R.x, ax, ang); R.y = rotAxis(R.y, ax, ang); R.z = rotAxis(R.z, ax, ang); orthonormalize(R); }
        dist += hs * dt; rollDist += hs * dt;
        float rt = (float)cbrt(vol); r = r + (rt - r) * (1 - expf(-5 * dt));
        camYaw = camYaw + wrapAngle(heading - camYaw) * (1 - expf(-3.2f * dt));
        // dust behind a fast ball
        if ((hs > r * 4.5f || boostT > 0) && rnd() < dt * 12) { Bit b; b.p = pos - norm(hv) * r * 0.9f + V(rnd(-1, 1) * r * 0.5f, -r * 0.85f, rnd(-1, 1) * r * 0.5f); b.v = V(rnd(-1, 1), 1.2f, rnd(-1, 1)) * (r * 0.6f) - hv * 0.1f; b.life = b.max = rnd(0.35f, 0.55f); b.size = r * rnd(0.13f, 0.22f); b.col = V(1, 1, 1); b.kind = 1; bits.push_back(b); }
        // things
        vec3 fw = fwd(); float far2 = (r * 52) * (r * 52), vfar2 = (r * 140) * (r * 140); float tiny = r * 0.02f; float g = r * 25;
        bool magnet = ev.kind == 3;
        for (size_t i = 0; i < objs.size();) {
            Obj& o = objs[i]; const ObjType& T = g_types[o.type];
            vec3 d = o.pos - pos; float h2 = d.x * d.x + d.z * d.z;
            if ((!o.keep && h2 > far2 && (d.x * fw.x + d.z * fw.z < 0 || h2 > vfar2)) || (o.scale < tiny && h2 > r * r * 9)) { objs[i] = objs.back(); objs.pop_back(); continue; }
            o.noPick -= dt; o.phase += dt; o.jig = tmax(0.0f, o.jig - dt * 3);
            if (o.air) { o.vel.y -= g * dt; o.pos += o.vel * dt; o.yaw += o.spin * dt; if (o.pos.y <= 0) { o.pos.y = 0; o.air = false; o.vel = V(0, 0, 0); o.jig = 1; } }
            else if (o.mode == M_WALK) {
                bool canPick = o.scale < r * PICK; float spd;
                if (canPick && h2 < r * r * 49) { o.walkYaw = atan2f(d.x, d.z); spd = tmin(o.scale * 3.0f, r * 1.7f); o.idle = false; }
                else { o.wanderT -= dt; if (o.wanderT < 0) { o.wanderT = rnd(1, 4); o.walkYaw = rnd(0, 2 * PI); o.idle = rnd() < 0.3f; } spd = o.idle ? 0 : o.scale * 0.7f; }
                vec3 md = V(sinf(o.walkYaw), 0, cosf(o.walkYaw)); o.pos += md * (spd * dt);
                float want = (T.flags & F_FACEZ) ? atan2f(md.x, md.z) : atan2f(-md.z, md.x); o.yaw = o.yaw + wrapAngle(want - o.yaw) * (1 - expf(-8 * dt));
                if (spd > 0) o.spin += dt * spd / o.scale * 6;
            }
            else if (o.mode == M_DRIVE) { vec3 fx = (T.flags & F_FACEZ) ? V(sinf(o.yaw), 0, cosf(o.yaw)) : V(cosf(o.yaw), 0, -sinf(o.yaw)); bool scared = o.scale < r * PICK && h2 < r * r * 36; o.pos += fx * (o.scale * (scared ? 3.0f : 1.6f) * dt); o.spin += dt * 8; }
            else if (o.mode == M_FLY) {
                o.wanderT -= dt; if (o.wanderT < 0) { o.wanderT = rnd(2, 5); o.walkYaw += rnd(-1.5f, 1.5f); }
                float spd = o.scale * 0.9f; if (o.scale < r * PICK && h2 < r * r * 36) { o.walkYaw = atan2f(d.x, d.z); spd = tmin(o.scale * 2.5f, r * 1.4f); }
                vec3 md = V(sinf(o.walkYaw), 0, cosf(o.walkYaw)); o.pos += md * (spd * dt); o.pos.y = o.flyH + sinf(o.phase * 2.2f) * o.scale * 0.3f;
                float want = (T.flags & F_FACEZ) ? atan2f(md.x, md.z) : atan2f(-md.z, md.x); o.yaw = o.yaw + wrapAngle(want - o.yaw) * (1 - expf(-3 * dt));
            }
            // magnet mode: only small things, only close by, and only a gentle tug
            if (magnet && o.scale < r * 0.5f && h2 < r * r * 30 && !o.air && !o.perched) { float dl = sqrtf(h2) + 1e-20f; float pull = r * 1.6f * (1 - dl / (r * 5.5f)); o.pos -= V(d.x, 0, d.z) * (tmax(0.0f, pull) * dt / dl); if (o.mode == M_FLY) o.flyH = tmax(r * 0.5f, o.flyH - r * dt); }
            if (T.flags & F_SPIN) o.yaw += dt * 0.2f;
            // touch: sphere against the thing's upright box
            vec3 lc = pos - o.pos; float cy = cosf(o.yaw), sy = sinf(o.yaw);
            vec3 ax = V(cy, 0, -sy), az = V(sy, 0, cy); float lx = dot(lc, ax), lz = dot(lc, az), ly = lc.y;
            float hx = T.hx * o.scale, hz = T.hz * o.scale, hh = T.height * o.scale;
            float qy = clampf(ly, 0, hh), tp = lerpf(1.0f, T.taper, qy / tmax(hh, 1e-20f)); hx *= tp; hz *= tp;   // cones and lumps narrow toward the top
            float qx = clampf(lx, -hx, hx), qz = clampf(lz, -hz, hz);
            vec3 dl = V(lx - qx, ly - qy, lz - qz); float dd = len(dl);
            if (dd < r) {
                if (o.scale < r * PICK && o.noPick <= 0) { pick(i); continue; }
                if (o.scale >= r * PICK) {
                    lastHit = o.type; hitFrames++; contactT = time;
                    vec3 nl = dd > 1e-9f ? dl * (1 / dd) : V(1, 0, 0); vec3 n = ax * nl.x + V(0, nl.y, 0) + az * nl.z;
                    if (n.y > 0.7f) { pos += n * (r - dd); if (vel.y < 0) vel.y = 0; }
                    else { vec3 nh = norm(V(n.x, 0, n.z)); contactN = nh; pos += nh * (r - dd + r * 0.01f); float vn = dot(vel, nh);
                        // sticky climbing: keep pushing into something big and the ball creeps up its side, then rolls out on top
                        // (a soft push, no bonk, unless you zoom into it)
                        if (!autoplay && in.throttle > 0.3f && boostT <= 0 && dot(fwd(), nh) < -0.55f && hh < r * 6 && ly < hh + r * 1.05f) {
                            if (time - climbLast > 0.25f) climbT = 0; climbLast = time; climbT += dt;
                            if (vn < 0) { vel -= nh * vn; vn = 0; } if (climbT > 0.2f) vel.y = tmax(vel.y, r * 2.4f); }
                        if (vn < 0) { vel -= nh * (vn * 1.6f); float hit = -vn / r;
                            if (hit > 1.2f) { o.jig = 1; if (hit > 2.5f && powCd <= 0) { static const char* B_[4] = { "BONK!", "WHOMP!", "OOF!", "HOW RUDE!" }; pow_(B_[rndi(4)], 8, rgb(0xFF5A5A)); powCd = 0.8f; }sfx(o.scale > r * 4 ? S_THUD : S_BOING, clampf(hit / 6, 0.2f, 0.8f), rnd(0.9f, 1.1f)); stunT = 0.25f + clampf(hit / 20, 0, 0.4f); shake = tmin(1.0f, hit / 8); if (T.snd == S_MOO || T.snd == S_YELP || T.snd == S_MEOW || T.snd == S_QUACK) sfx(T.snd, 0.4f); }
                            if (hit > 3.2f) knockOff(1 + (int)((hit - 3) / 2), nh); } }
                }
            }
            i++;
        }
        if (mode == PLAY) updateRival(dt);
        for (size_t i = 0; i < decals.size();) { const Decal& dc = decals[i]; vec3 d = dc.pos - pos; float h2 = d.x * d.x + d.z * d.z; float ext = tmax(dc.sx, dc.sz) * 0.6f; float lim = r * 52 + ext; if (h2 > lim * lim && (d.x * fw.x + d.z * fw.z < 0 || h2 > (r * 140 + ext) * (r * 140 + ext))) { decals[i] = decals.back(); decals.pop_back(); } else i++; }
        for (size_t i = 0; i < areas.size();) { vec3 d = areas[i].c - pos; if (len(d) > r * 60 + areas[i].rad) { areas[i] = areas.back(); areas.pop_back(); } else i++; }
        // stuck things fly in, then ride outward with the growing surface. Once one is tiny next to the ball it
        // melts into a lump of its own colour, so the ball is always a clump of everything you rolled up
        float dr = r - rPrev; rPrev = r;
        for (size_t i = 0; i < stuck.size();) { Stuck& s = stuck[i]; s.anim = tmin(1.0f, s.anim + dt * 6);
            if (dr != 0) { s.dist = r * CORE * 0.97f + s.scale * 0.12f; s.local.t = s.dirL * s.dist + s.off; }
            if (s.scale < r * 0.07f) { bury(s); stuck[i] = stuck.back(); stuck.pop_back(); } else i++; }
        if (stuck.size() > 900) { size_t n = stuck.size() - 900; for (size_t i = 0; i < n; i++) bury(stuck[i]); stuck.erase(stuck.begin(), stuck.begin() + n); }
        // keep the world full ahead
        for (int k2 = 0; k2 < 40 && relevantCount() < TARGET(); k2++) spawnGroup(r * 34, r * 46, true);
        for (size_t i = 0; i < bits.size();) { Bit& b = bits[i]; b.life -= dt; if (b.kind == 0 || b.kind == 2) b.v.y -= r * 12 * dt; else b.v = b.v * (1 - dt * 2); b.p += b.v * dt; if (b.life <= 0) { bits[i] = bits.back(); bits.pop_back(); } else i++; }
        for (Popup& p : pops) p.t += dt; while (!pops.empty() && pops[0].t > 3.5f) pops.erase(pops.begin());
        // milestones
        if (2 * r >= milestone(mileIdx)) {
            double m = milestone(mileIdx); mileIdx++;
            static const char* WOW[] = { "WOWEE!", "OH MY!", "HOORAY!", "YAHOO!", "SUPER!", "GOOD GRIEF!", "HOT DOG!", "ZOWIE!" };
            banner = std::string(WOW[rndi(8)]) + " " + fmtSize(m) + "!"; banner2 = QUIPS[rndi(sizeof QUIPS / sizeof QUIPS[0])]; bannerT = 0.0001f;
            prevZone = zone; zone = (2 * r > 2e7f) ? NZONE_DAY + (mileIdx & 1) : mileIdx % NZONE_DAY; zoneBlend = 0; sfx(S_FANFARE, 0.6f);
            burst(pos + V(0, r * 1.5f, 0), 30, r * 5);
        }
        if (bannerT > 0) { bannerT += dt; if (bannerT > 4) bannerT = 0; }
        zoneBlend = tmin(1.0f, zoneBlend + dt / 2.5f);
        if (mode == PLAY && level < 0 && 2 * r > bestD) bestD = 2 * r;   // story balls don't count toward the endless record
        if (au) { au->roll = mode == PLAY ? clampf(hs / (r * 6), 0, 1) : 0; au->rollPitch = 1; }
        if (mode == PLAY) { gorT = hs > r * 4.5f ? gorT + dt : 0; if (gorT > 2.5f && powCd <= 0) { { static const char* R_[4] = { "ZOOOM!", "UNSTOPPABLE!", "WHEEE!", "MAJESTIC!" }; pow_(R_[rndi(4)], 5.5f, V(1, 1, 1)); } gorT = 0; powCd = 1.5f; } }
        // keep the numbers small: shift the whole world back under the ball now and then
        if (fabsf(pos.x) > r * 1500 || fabsf(pos.z) > r * 1500) {
            float L = logf(r * 2.5f) / logf(4.0f), s0 = powf(4.0f, floorf(L)), P = 32 * s0;
            vec3 off = V(floorf(pos.x / P) * P, 0, floorf(pos.z / P) * P);
            pos -= off; for (Obj& o : objs) o.pos -= off; for (Bit& b : bits) b.p -= off; for (Decal& d : decals) d.pos -= off; for (Area& a2 : areas) a2.c -= off; rv.pos -= off; rv.goal -= off;
        }
    }

    // ---------------- Councillor Goose's rival ball
    void placeRival(bool first) {   // in from the edge of view, a bit smaller than you
        float a = heading + rnd(-1.2f, 1.2f); float rr = r * rnd(0.7f, 0.95f);
        rv.pos = pos + V(sinf(a), 0, cosf(a)) * (r * rnd(20, 28)); rv.pos.y = rr; rv.r = rr; rv.vol = (double)rr * rr * rr; rv.vel = V(0, 0, 0);
        rv.heading = a + PI; rv.stunT = 0; rv.thinkT = 0; rv.goal = pos; rv.hitCd = 2; rv.on = true; rv.spawns++;
        if (first) { say(rv.spawns == 1 ? "HONK! Two can play at this game! Meet the GOOSE BALL!" : "HONK! I'm back, and I brought a fresh ball!", WHO_GOOSE); sfx(S_HONK, 0.5f, 0.9f); }
    }
    void updateRival(float dt) {
        if (!rivalHere()) return;
        if (!rv.on) { rv.respawnT -= dt; if (rv.respawnT <= 0) placeRival(true); return; }
        rv.stunT -= dt; rv.hitCd -= dt; rv.thinkT -= dt;
        vec3 d = rv.pos - pos; float dl = sqrtf(d.x * d.x + d.z * d.z);
        // a goose that falls far behind, or wanders out of the world, waddles back in at about your size
        if (dl > r * 48 || rv.r < r * 0.2f) { placeRival(false); return; }
        float rr = rv.r;
        if (rv.thinkT <= 0) { rv.thinkT = 0.25f;
            float best = 1e30f; vec3 fw = V(sinf(rv.heading), 0, cosf(rv.heading)); rv.goal = rv.pos + fw * (rr * 6);
            for (const Obj& o : objs) { if (o.air || o.scale >= rr * PICK * 0.95f) continue; vec3 q = o.pos - rv.pos; q.y = 0; float ql = len(q); if (ql > rr * 25 || ql < 1e-6f) continue;
                float score = ql * (1.5f - dot(q * (1 / ql), fw) * 0.5f) / tmax(o.scale / rr, 0.05f); if (score < best) { best = score; rv.goal = o.pos; } }
            rv.chase = rr > r * 1.15f && dl < r * 22 && rv.hitCd <= 0; if (rv.chase) rv.goal = pos;            // bigger: come and get you
            else if (r > rr * 1.15f && dl < r * 9) rv.goal = rv.pos + V(d.x, 0, d.z) * 3; }      // smaller: waddle away
        vec3 g = rv.goal - rv.pos; float want = atan2f(g.x, g.z); float diff = wrapAngle(want - rv.heading);
        rv.heading = wrapAngle(rv.heading + clampf(diff, -2.2f * dt, 2.2f * dt));
        vec3 f = V(sinf(rv.heading), 0, cosf(rv.heading)); float sp = tmax(rr, r * 0.75f) * (fabsf(diff) > 1.2f ? 1.8f : (rv.chase ? 4.4f : 3.6f));   // a small goose still waddles at a decent clip
        float a = 1 - expf(-3 * dt);
        if (rv.stunT <= 0) { rv.vel.x += (f.x * sp - rv.vel.x) * a; rv.vel.z += (f.z * sp - rv.vel.z) * a; } else { rv.vel.x *= 1 - a * 0.5f; rv.vel.z *= 1 - a * 0.5f; }
        rv.pos += V(rv.vel.x, 0, rv.vel.z) * dt; rv.pos.y = rr;
        { float hs = sqrtf(rv.vel.x * rv.vel.x + rv.vel.z * rv.vel.z); if (hs > 1e-9f) { vec3 ax = norm(cross(V(0, 1, 0), V(rv.vel.x, 0, rv.vel.z))); float ang = hs * dt / rr; rv.R.x = rotAxis(rv.R.x, ax, ang); rv.R.y = rotAxis(rv.R.y, ax, ang); rv.R.z = rotAxis(rv.R.z, ax, ang); orthonormalize(rv.R); } }
        // the goose ball against things: small ones stick, big ones bonk it
        for (size_t i = 0; i < objs.size();) {
            Obj& o = objs[i]; if (o.air) { i++; continue; } const ObjType& T = g_types[o.type];
            vec3 q = o.pos - rv.pos; float reach = rr + (tmax(T.hx, T.hz) * 1.5f + T.height) * o.scale; if (q.x * q.x + q.z * q.z > reach * reach) { i++; continue; }
            vec3 lc = rv.pos - o.pos; float cy = cosf(o.yaw), sy = sinf(o.yaw); vec3 ax = V(cy, 0, -sy), az = V(sy, 0, cy); float lx = dot(lc, ax), lz = dot(lc, az), ly = lc.y;
            float hx = T.hx * o.scale, hz = T.hz * o.scale, hh = T.height * o.scale; float qy = clampf(ly, 0, hh), tp = lerpf(1.0f, T.taper, qy / tmax(hh, 1e-20f)); hx *= tp; hz *= tp;
            float qx = clampf(lx, -hx, hx), qz = clampf(lz, -hz, hz); vec3 dv = V(lx - qx, ly - qy, lz - qz); float dd = len(dv);
            if (dd >= rr) { i++; continue; }
            if (o.scale < rr * PICK && o.noPick <= 0) {
                rv.vol += growK * 1.1 * clampf(r / rr, 1.0f, 4.0f) * (o.gold ? 3.0 : 1.0) * (double)o.scale * o.scale * o.scale; rv.things++;   // catches up faster when it's behind
                if (o.keep && dl < r * 12 && rnd() < 0.25f) sfx(S_HONK, 0.15f, rnd(1.4f, 1.7f));
                Obj gone = o; objs[i] = objs.back(); objs.pop_back(); dropPerched(gone); continue; }
            vec3 nl = dd > 1e-9f ? dv * (1 / dd) : V(1, 0, 0); vec3 n = ax * nl.x + az * nl.z; float nn = len(n); if (nn < 1e-6f) { i++; continue; } n = n * (1 / nn);
            rv.pos += n * (rr - dd + rr * 0.01f); float vn = dot(rv.vel, n); if (vn < 0) { rv.vel -= n * (vn * 1.5f); if (-vn > rr * 1.5f) rv.stunT = 0.3f; rv.heading = wrapAngle(rv.heading + (rnd() < 0.5f ? 1.0f : -1.0f) * rnd(0.6f, 1.4f)); }
            i++;
        }
        // don't let the goose run away with it: never much more than half again your size
        { double cap = (double)r * 1.5; cap = cap * cap * cap; if (rv.vol > cap) rv.vol = cap; }
        rv.r = rr + ((float)cbrt(rv.vol) - rr) * (1 - expf(-5 * dt));
        // ball against ball
        vec3 cd = pos - rv.pos; float cl = len(cd);
        if (cl < r + rv.r * 0.95f && cl > 1e-6f && rv.hitCd <= 0) {
            vec3 n = norm(V(cd.x, 0, cd.z));
            if (r > rv.r * 1.15f) {   // you roll up the goose ball
                double got = growK * 1.5 * (double)rv.r * rv.r * rv.r; vol += got; things += 1 + rv.things / 4; rv.eaten++; pulse = 1; shake = tmin(1.0f, shake + 0.6f);
                burst(rv.pos + V(0, rv.r, 0), 50, r * 6, true); sfx(S_GULP, 0.7f, 0.7f); sfx(S_HONK, 0.6f, 0.8f); sfx(S_CHEER, 0.45f);
                popup("GOOSE'S BALL!", rgb(0xFFD040), true); powCd = 0; pow_("GOT YOU, GOOSE!", 7.5f, rgb(0xFFD040), true); powCd = 1.5f;
                static const char* G_[3] = { "HONK?! My beautiful ball! This is ELECTION FRAUD!", "HONK! I demand a recount! And a new ball!", "You'll be hearing from my lawyers. HONK." };
                say(G_[rndi(3)], WHO_GOOSE); rv.on = false; rv.respawnT = rnd(30, 45);
            } else if (rv.r > r * 1.15f) {   // the goose ball rams you and knocks things off
                double before = vol; knockOff(3 + rndi(3), n); rv.vol += (before - vol) * 0.8; rv.stole++;
                vel += n * (r * 6); stunT = 0.6f; shake = 1; rv.vel = rv.vel * -0.5f; rv.stunT = 0.5f; rv.hitCd = 8;   // then it waddles off to gloat for a while rv.heading = wrapAngle(rv.heading + PI);
                sfx(S_THUD, 0.7f); sfx(S_HONK, 0.6f, 1.2f); powCd = 0; pow_("HONK!!", 8, rgb(0xFF5A5A)); powCd = 1.0f;
                static const char* T_[3] = { "HONK HONK! Mine now!", "Bigger is better. Vote Goose!", "Ooh, I'll take that. And that. HONK!" }; say(T_[rndi(3)], WHO_GOOSE);
            } else {   // about the same size: bounce off each other
                float push = (r + rv.r * 0.95f - cl) * 0.5f; pos += n * push; rv.pos -= n * push; float rel = dot(vel - rv.vel, n);
                if (rel < 0) { vel -= n * rel; rv.vel += n * rel; } rv.hitCd = 0.4f; rv.stunT = 0.3f; sfx(S_BOING, 0.5f, 0.8f); if (powCd <= 0) { pow_("BONK!", 7, rgb(0xFF9A2A)); powCd = 0.8f; }
            }
        }
    }
    void drawRival() {
        if (!rv.on) return;
        float rr = rv.r; Xf b = rv.R; float cs = rr * 2 * CORE; b.x = b.x * cs; b.y = b.y * cs; b.z = b.z * cs; b.t = rv.pos; inst(PR_SPHERE, b, rgb(0xEDE8DC), 3, rgb(0xFFFFFF));
        u32 h = 0xC0FFEEu; static const u32 COL[5] = { 0xFFD040, 0xF6F6FA, 0xFF9A2A, 0xC02040, 0xFFE89A };
        for (int i = 0; i < 70; i++) { float z = rnd01(h) * 2 - 1, a = rnd01(h) * 2 * PI, q = sqrtf(1 - z * z); vec3 dl = V(q * cosf(a), z, q * sinf(a));
            float sz = rr * (0.24f + rnd01(h) * 0.2f); Xf m = xfEuler(rnd01(h) * 360, rnd01(h) * 360, 0); m = scaled(m, sz, sz * (0.7f + rnd01(h) * 0.6f), sz);
            Xf w2; w2.x = rot(rv.R, m.x); w2.y = rot(rv.R, m.y); w2.z = rot(rv.R, m.z); w2.t = rv.pos + rot(rv.R, dl * (rr * CORE * 0.97f)); u32 c = COL[rnd32(h) % 5];
            inst(rnd01(h) < 0.5f ? PR_SPHERE : PR_CUBE, w2, rgb(c), c == 0xFFD040 ? 5 : 0); }
        shadow(rv.pos, rr * 1.15f, 0.45f);
        // Councillor Goose, pushing it along
        vec3 f = V(sinf(rv.heading), 0, cosf(rv.heading)); float s = rr * 0.55f; vec3 base = rv.pos - f * (rr * 1.02f + s * 0.25f); base.y = 0;
        Xf o = xfYaw(atan2f(-f.z, f.x), base); o.t.y += fabsf(sinf(time * 7)) * s * 0.05f; actorGoose(o, s, false); shadow(base, s * 0.5f, 0.35f);
    }

    // ---------------- drawing
    FrameDesc* F = 0; int W = 1, H = 1; int layer = 0;   // layer: 0 world, 1 detail (no outline), 2 front
    void inst(int prim, const Xf& w, vec3 c, int kind = 0, vec3 c2 = V(0, 0, 0), float alpha = 1) {
        Inst I; vec3 t = w.t - camPos;
        I.r[0] = w.x.x; I.r[1] = w.y.x; I.r[2] = w.z.x; I.r[3] = t.x; I.r[4] = w.x.y; I.r[5] = w.y.y; I.r[6] = w.z.y; I.r[7] = t.y; I.r[8] = w.x.z; I.r[9] = w.y.z; I.r[10] = w.z.z; I.r[11] = t.z;
        I.col[0] = c.x; I.col[1] = c.y; I.col[2] = c.z; I.col[3] = alpha; I.prm[0] = (float)kind; I.prm[1] = c2.x; I.prm[2] = c2.y; I.prm[3] = c2.z;
        if (layer == 2 && kind == 0) I.prm[0] = 6;   // the Mayor does not bend with the world
        if (kind == 1) F->ground.push_back(I); else if (kind == 2) { if (prim == PR_GRID) F->decals[PR_GRID].push_back(I); else F->shadows.push_back(I); } else if (kind == 4) F->decals[prim].push_back(I);
        else if (layer == 2) F->front[prim].push_back(I); else if (layer == 1) F->detail[prim].push_back(I); else F->opaque[prim].push_back(I);
    }
    void drawType(int type, u32 seed, const Xf& w, bool gold = false) { for (const Part& p : g_types[type].parts) inst(p.prim, mul(w, p.xf), partColor(p.col, seed), gold ? 5 : 0); }
    void shadow(vec3 p, float rad, float a) { Xf m = xfIdent(); m.x = V(rad * 2, 0, 0); m.y = V(0, rad * 0.01f, 0); m.z = V(0, 0, rad * 2); m.t = V(p.x, 0, p.z); inst(rad > r * 0.5f ? PR_GRID : PR_CYL, m, V(0, 0, 0), 2, V(0, 0, 0), a); }
    static Xf scaled(Xf m, float sx, float sy, float sz) { m.x = m.x * sx; m.y = m.y * sy; m.z = m.z * sz; return m; }
    void drawPip() {   // the little pusher behind the ball
        vec3 f = fwd(); float h = r * 0.8f; vec3 base = pos - f * (r * 1.02f + h * 0.18f); base.y = 0;
        float yaw = atan2f(f.x, f.z); Xf o = xfYaw(yaw, base); float ph = rollDist / (h * 0.35f);
        actorPip(o, h, ph);
        { float b = fabsf(sinf(ph)) * 0.05f; Xf m = o; m.t = mul(o, V(0.12f, 0.6f + b, -0.22f) * h); Xf rr = xfEuler(-60 - 20 * sinf(ph * 2), 0, 0); m = mul(m, rr); m = scaled(m, 0.1f * h, 0.35f * h, 0.03f * h); inst(PR_CUBE, m, rgb(0xFF6FA8)); }   // scarf tail flapping
        shadow(base, h * 0.3f, 0.35f);
    }
    void drawMayor() {   // a rubber duck in a top hat, in the corner of the screen
        if (duckShow <= 0.001f) return;
        float D = r * 1.2f, s = D * tanY * 0.42f; float e = smooth(0, 1, duckShow);
        vec3 anchor = camPos + camF * D + camR * (D * tanX * (0.8f + (1 - e) * 0.7f)) - camU * (D * tanY * 0.97f);
        bool talking = talkText.size() ? talkShown < (int)talkText.size() : (mode == CUTSCENE && !script.empty() && lineShown < (int)strlen(script[lineIdx].text)); float bob = sinf(time * 9) * 0.03f * (talking ? 1 : 0.3f);
        vec3 X = norm(camF * -0.5f - camR * 0.86f), Y = camU, Z = cross(X, Y); Xf o; o.x = X; o.y = Y; o.z = Z; o.t = anchor + camU * (bob * s);
        layer = 2; actorDuck(o, s, talking); layer = 0;
    }
    // a part of a character, placed in the character's own frame o (units of s), rotated then scaled
    void part(const Xf& o, float s, int prim, vec3 at_, vec3 sz, u32 col, float rx = 0, float ry = 0, float rz = 0, int kind = 0) {
        Xf m = o; Xf rr = xfEuler(rx, ry, rz); m = mul(m, rr); m = scaled(m, sz.x * s, sz.y * s, sz.z * s); m.t = mul(o, at_ * s); inst(prim, m, rgb(col), kind); }
    void actorDuck(const Xf& o, float s, bool talking, float wave = 0) {   // Mayor Duck: faces +x
        auto P2 = [&](int prim, vec3 at_, vec3 sz, u32 col, float rx = 0, float ry = 0, float rz = 0) { part(o, s, prim, at_, sz, col, rx, ry, rz); };
        if (wave > 0) P2(PR_SPHERE, V(0.05f, 0.75f + 0.15f * sinf(time * 14), 0.42f), V(0.28f, 0.42f, 0.18f), 0xFFD83A, 30 * sinf(time * 14), 0, 0);   // a waving wing
        float beak = talking ? fabsf(sinf(time * 18)) * 12 : 0;
        P2(PR_SPHERE, V(-0.1f, 0.35f, 0), V(1.0f, 0.7f, 0.8f), 0xFFD83A);
        P2(PR_SPHERE, V(0.32f, 0.88f, 0), V(0.6f, 0.58f, 0.58f), 0xFFD83A);
        P2(PR_CUBE, V(0.66f, 0.86f, 0), V(0.3f, 0.07f, 0.26f), 0xFF8A20, 0, 0, beak); P2(PR_CUBE, V(0.64f, 0.78f, 0), V(0.26f, 0.06f, 0.22f), 0xFF7A10, 0, 0, -beak);
        P2(PR_SPHERE, V(0.5f, 0.98f, 0.16f), V(0.16f, 0.16f, 0.16f), 0xFFFFFF); P2(PR_SPHERE, V(0.5f, 0.98f, -0.16f), V(0.16f, 0.16f, 0.16f), 0xFFFFFF);
        P2(PR_SPHERE, V(0.57f, 0.97f, 0.17f), V(0.07f, 0.08f, 0.07f), INK); P2(PR_SPHERE, V(0.57f, 0.97f, -0.15f), V(0.07f, 0.08f, 0.07f), INK);
        P2(PR_TORUS, V(0.56f, 0.98f, -0.16f), V(0.26f, 0.26f, 0.26f), GOLD, 0, 0, 90);
        P2(PR_CYL, V(0.3f, 1.16f, 0), V(0.62f, 0.04f, 0.62f), 0x2A2238); P2(PR_CYL, V(0.3f, 1.36f, 0), V(0.38f, 0.38f, 0.38f), 0x2A2238); P2(PR_CYL, V(0.3f, 1.22f, 0), V(0.39f, 0.08f, 0.39f), 0xFF6FA8);
        P2(PR_CONE, V(0.5f, 0.58f, 0.1f), V(0.16f, 0.2f, 0.16f), 0xFF3A5A, -90, 0, 0); P2(PR_CONE, V(0.5f, 0.58f, -0.1f), V(0.16f, 0.2f, 0.16f), 0xFF3A5A, 90, 0, 0); P2(PR_SPHERE, V(0.54f, 0.58f, 0), V(0.08f, 0.08f, 0.08f), 0xFF3A5A);
        P2(PR_SPHERE, V(-0.6f, 0.55f, 0), V(0.3f, 0.3f, 0.3f), 0xFFD83A);
    }
    void drawGoose() {   // Councillor Goose: tall, white, smug, with a gold chain of office. Bottom left corner.
        if (gooseShow <= 0.001f) return;
        float D = r * 1.2f, s = D * tanY * 0.4f; float e = smooth(0, 1, gooseShow);
        vec3 anchor = camPos + camF * D - camR * (D * tanX * (0.78f + (1 - e) * 0.7f)) - camU * (D * tanY * 0.97f);
        bool talking = talkText.size() ? talkShown < (int)talkText.size() : (mode == CUTSCENE && !script.empty() && lineShown < (int)strlen(script[lineIdx].text));
        float bob = sinf(time * 8) * 0.03f * (talking ? 1 : 0.3f);
        vec3 X = norm(camF * -0.5f + camR * 0.86f), Y = camU, Z = cross(X, Y); Xf o; o.x = X; o.y = Y; o.z = Z; o.t = anchor + camU * (bob * s);
        layer = 2; actorGoose(o, s, talking); layer = 0;
    }
    void actorGoose(const Xf& o, float s, bool talking, bool gold = false) {   // Councillor Goose: faces +x
        auto P2 = [&](int prim, vec3 at_, vec3 sz, u32 col, float rx = 0, float ry = 0, float rz = 0) { part(o, s, prim, at_, sz, col, rx, ry, rz, gold ? 5 : 0); };
        float beak = talking ? fabsf(sinf(time * 16)) * 14 : 0;
        P2(PR_SPHERE, V(-0.15f, 0.35f, 0), V(1.0f, 0.62f, 0.75f), 0xF6F6FA);
        P2(PR_SPHERE, V(-0.62f, 0.5f, 0), V(0.35f, 0.3f, 0.3f), 0xE8E8F0, 0, 0, 30);
        P2(PR_CYL, V(0.22f, 0.85f, 0), V(0.2f, 0.7f, 0.2f), 0xF6F6FA, 0, 0, -12);
        P2(PR_SPHERE, V(0.32f, 1.25f, 0), V(0.4f, 0.36f, 0.34f), 0xF6F6FA);
        P2(PR_CONE, V(0.62f, 1.2f, 0), V(0.16f, 0.36f, 0.14f), 0xFF8A20, 0, 0, -90 + beak); P2(PR_CONE, V(0.6f, 1.15f, 0), V(0.1f, 0.26f, 0.1f), 0xE86A10, 0, 0, -100 - beak);
        P2(PR_SPHERE, V(0.42f, 1.32f, 0.12f), V(0.12f, 0.12f, 0.12f), WHITE); P2(PR_SPHERE, V(0.42f, 1.32f, -0.12f), V(0.12f, 0.12f, 0.12f), WHITE);
        P2(PR_SPHERE, V(0.47f, 1.31f, 0.13f), V(0.06f, 0.07f, 0.06f), INK); P2(PR_SPHERE, V(0.47f, 1.31f, -0.11f), V(0.06f, 0.07f, 0.06f), INK);
        P2(PR_CUBE, V(0.44f, 1.42f, 0.12f), V(0.16f, 0.03f, 0.05f), INK, 0, 0, -20); P2(PR_CUBE, V(0.44f, 1.42f, -0.12f), V(0.16f, 0.03f, 0.05f), INK, 0, 0, -20);   // grumpy brows
        P2(PR_TORUS, V(0.2f, 0.62f, 0), V(0.42f, 0.2f, 0.42f), GOLD, 0, 0, 25); P2(PR_CYL, V(0.36f, 0.45f, 0), V(0.16f, 0.04f, 0.16f), GOLD, 0, 0, 80);
        P2(PR_CUBE, V(-0.1f, 0.42f, 0), V(0.12f, 0.75f, 0.78f), 0xC02040, 0, 0, 35);   // sash
        for (int sd = -1; sd <= 1; sd += 2) P2(PR_CYL, V(-0.1f, 0.0f, sd * 0.15f), V(0.06f, 0.2f, 0.06f), 0xFF8A20);
    }
    void actorPip(const Xf& o, float h, float ph) {   // Pip, the intern: faces +z, h tall. ph drives the walk cycle
        auto P2 = [&](int prim, vec3 at_, vec3 sz, u32 col) { part(o, h, prim, at_, sz, col); };
        float b = fabsf(sinf(ph)) * 0.05f;
        P2(PR_SPHERE, V(0, 0.42f + b, 0), V(0.42f, 0.5f, 0.38f), 0x7CE06A);
        P2(PR_SPHERE, V(0, 0.82f + b, 0.03f), V(0.5f, 0.46f, 0.46f), 0x7CE06A);
        P2(PR_SPHERE, V(-0.1f, 0.88f + b, 0.22f), V(0.14f, 0.18f, 0.08f), 0xFFFFFF); P2(PR_SPHERE, V(0.1f, 0.88f + b, 0.22f), V(0.14f, 0.18f, 0.08f), 0xFFFFFF);
        P2(PR_SPHERE, V(-0.1f, 0.88f + b, 0.26f), V(0.07f, 0.09f, 0.04f), INK); P2(PR_SPHERE, V(0.1f, 0.88f + b, 0.26f), V(0.07f, 0.09f, 0.04f), INK);
        P2(PR_SPHERE, V(-0.17f, 0.76f + b, 0.2f), V(0.08f, 0.05f, 0.03f), 0xFF9AB8); P2(PR_SPHERE, V(0.17f, 0.76f + b, 0.2f), V(0.08f, 0.05f, 0.03f), 0xFF9AB8);   // rosy cheeks
        P2(PR_CYL, V(0, 1.12f + b, 0), V(0.03f, 0.2f, 0.03f), INK); P2(PR_SPHERE, V(0, 1.24f + b, 0), V(0.1f, 0.1f, 0.1f), 0xFF6FA8);
        P2(PR_TORUS, V(0, 0.62f + b, 0.0f), V(0.42f, 0.35f, 0.4f), 0xFF6FA8);   // scarf
        P2(PR_SPHERE, V(-0.22f, 0.5f + b, 0.22f), V(0.13f, 0.13f, 0.13f), 0x7CE06A); P2(PR_SPHERE, V(0.22f, 0.5f + b, 0.22f), V(0.13f, 0.13f, 0.13f), 0x7CE06A);
        for (int sd = -1; sd <= 1; sd += 2) { float fz = sinf(ph + (sd > 0 ? PI : 0)) * 0.16f; float fy = tmax(0.0f, cosf(ph + (sd > 0 ? PI : 0))) * 0.08f; P2(PR_CUBE, V(sd * 0.12f, 0.05f + fy, fz), V(0.14f, 0.1f, 0.24f), 0xFF9A3D); }
    }
    void actorBall(vec3 c, float rad, u32 seed, float spin = 0) {   // a rolled-up ball for the stage: a core with a crust of bright lumps
        Xf R2 = xfEuler(0, 0, spin * 57.3f); Xf b = R2; b = scaled(b, rad * 2 * 0.86f, rad * 2 * 0.86f, rad * 2 * 0.86f); b.t = c; inst(PR_SPHERE, b, rgb(0x8A6AA0), 3, rgb(0xA888C0));
        u32 h = seed * 2654435761u + 1;
        for (int i = 0; i < 46; i++) { float z = rnd01(h) * 2 - 1, a = rnd01(h) * 2 * PI, rr = sqrtf(1 - z * z); vec3 d = V(rr * cosf(a), z, rr * sinf(a)); vec3 dl = rot(R2, d);
            float sz = rad * (0.28f + rnd01(h) * 0.22f); Xf m = xfEuler(rnd01(h) * 360, rnd01(h) * 360 + spin * 57.3f, 0); m = scaled(m, sz, sz * (0.7f + rnd01(h) * 0.6f), sz); m.t = c + dl * (rad * 0.86f);
            inst(rnd01(h) < 0.5f ? PR_SPHERE : PR_CUBE, m, rgb(PALETTE[rnd32(h) % NPAL])); }
    }
    void drawClutter(vec3 grass) {   // grass tufts, flowers and pebbles, at two sizes that cross-fade as the ball grows
        float L = log2f(r * 1.5f); float T0 = floorf(L), fr = L - T0;
        for (int tier = 0; tier < 2; tier++) {
            float cell = powf(2.0f, T0 + tier) * 0.7f; float sz = tier == 0 ? (1 - fr) : fr; if (sz < 0.02f) continue;
            int RN = tier == 0 ? 11 : 6; int cx = (int)floorf(pos.x / cell), cz = (int)floorf(pos.z / cell);
            for (int j = -RN; j <= RN; j++) for (int i = -RN; i <= RN; i++) {
                u32 h = hashu((u32)(cx + i) * 73856093u ^ (u32)(cz + j) * 19349663u ^ (u32)(T0 + tier + 100) * 83492791u);
                int kind = h % 10; if (kind >= 7) continue;
                float fx = ((h >> 8) & 255) / 255.0f, fz = ((h >> 16) & 255) / 255.0f; vec3 p = V((cx + i + fx) * cell, 0, (cz + j + fz) * cell);
                vec3 d = p - pos; float dl = sqrtf(d.x * d.x + d.z * d.z); float fade = 1 - smooth(RN * cell * 0.6f, RN * cell * 0.95f, dl); if (fade <= 0.01f) continue;
                if (dl < r * 1.1f) continue;
                bool onDecal = false; for (const Decal& dc : decals) { vec3 q = p - dc.pos; float ex = tmax(dc.sx, dc.sz) * 0.5f; if (q.x * q.x + q.z * q.z < ex * ex) { float c = cosf(dc.yaw), s = sinf(dc.yaw); float lx = q.x * c - q.z * s, lz = q.x * s + q.z * c; if (dc.shape == 1 ? (lx * lx + lz * lz < dc.sx * dc.sx * 0.25f) : (fabsf(lx) < dc.sx * 0.5f && fabsf(lz) < dc.sz * 0.5f)) { onDecal = true; break; } } }
                if (onDecal) continue;
                float s = cell * (0.12f + ((h >> 24) & 15) / 15.0f * 0.1f) * sz * fade; float yaw = (h & 1023) * 0.006f;
                if (kind < 4) { for (int k = 0; k < 3; k++) { Xf m = xfEuler((k - 1) * 18.0f, yaw + k * 2.1f, 0); m = scaled(m, s * 0.18f, s * (0.8f + 0.2f * k), s * 0.18f); m.t = p + V((k - 1) * s * 0.12f, s * 0.4f, 0); inst(PR_CONE, m, grass * (0.82f + 0.06f * k)); } }
                else if (kind < 6) { Xf m = scaled(xfIdent(), s * 0.05f, s * 0.6f, s * 0.05f); m.t = p + V(0, s * 0.3f, 0); inst(PR_CYL, m, grass * 0.8f); Xf hd = scaled(xfIdent(), s * 0.3f, s * 0.18f, s * 0.3f); hd.t = p + V(0, s * 0.62f, 0); inst(PR_SPHERE, hd, rgb(PALETTE[(h >> 4) % NPAL])); Xf c2 = scaled(xfIdent(), s * 0.12f, s * 0.1f, s * 0.12f); c2.t = p + V(0, s * 0.7f, 0); inst(PR_SPHERE, c2, rgb(0xFFF4A0)); }
                else { Xf m = scaled(xfYaw(yaw, V(0, 0, 0)), s * 0.35f, s * 0.18f, s * 0.28f); m.t = p + V(0, s * 0.04f, 0); inst(PR_SPHERE, m, mix(grass, V(0.75f, 0.72f, 0.85f), 0.7f)); }
            }
        }
    }
    void buildFrame(FrameDesc& f, int w, int h) {
        if (mode == CUTSCENE && special >= 0) { buildStage(f, w, h); return; }
        F = &f; W = w; H = h; f.clear(); layer = 0;
        float sh = shake * shake; vec3 cf = V(sinf(camYaw), 0, cosf(camYaw)); float dist_ = r * 6.4f, hgt = r * 2.7f;
        if (mode == TITLE || mode == SELECT || mode == CUTSCENE || mode == RESULTS) { float a = time * 0.12f; cf = V(sinf(camYaw + 0.6f * sinf(a)), 0, cosf(camYaw + 0.6f * sinf(a))); dist_ = r * 7.5f; hgt = r * 3.2f; }
        if (boostT > 0) dist_ *= 1.08f;
        bool turntable = mode == RESULTS && modeT > 1.2f;   // results: spin round the finished ball, which sits on the left
        if (turntable) { float a = camYaw + (modeT - 1.2f) * 0.45f; cf = V(sinf(a), 0, cosf(a)); dist_ = r * 4.4f; hgt = r * 1.3f; }
        camPos = pos - cf * dist_ + V(0, hgt, 0) + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (r * 0.08f * sh);
        if (camPos.y < r * 0.3f) camPos.y = r * 0.3f;
        vec3 look = turntable ? pos + norm(cross(cf, V(0, 1, 0))) * (r * 1.25f) + V(0, r * 0.1f, 0) : pos + cf * (r * 1.6f) + V(0, r * 0.55f, 0);
        camF = norm(look - camPos); camR = norm(cross(camF, V(0, 1, 0))); camU = cross(camR, camF);
        float fov = 31.0f + (boostT > 0 ? 4.0f : 0.0f);
        f.camR = camR; f.camU = camU; f.camF = camF; f.tanY = tanf(fov * PI / 180); f.tanX = f.tanY * (float)w / (float)h; f.zn = r * 0.05f; f.zf = r * 120; tanX = f.tanX; tanY = f.tanY;
        f.camWorld = camPos; f.time = time;
        float fogEnd = r * 34; f.fogEnd = fogEnd; f.outline = 0.0012f; f.curve = 1.0f / (r * 120);
        { float ch = tmax(camPos.y, r * 0.3f); f.horizonDip = sinf(atanf(sqrtf(2 * ch * f.curve))); }
        float L = logf(r * 2.5f) / logf(4.0f); f.patScale = powf(4.0f, floorf(L)); f.patBlend = smooth(0.0f, 1.0f, L - floorf(L));
        const Zone& z0 = ZONES[prevZone], &z1 = ZONES[zone]; float zb = smooth(0, 1, zoneBlend);
        vec3 gA = mix(rgb(z0.gA), rgb(z1.gA), zb), gB = mix(rgb(z0.gB), rgb(z1.gB), zb), top = mix(rgb(z0.top), rgb(z1.top), zb), hor = mix(rgb(z0.hor), rgb(z1.hor), zb);
        int gStyle = 0; f.skyStyle = 0;
        if (const LevelDef* L = LD()) { gA = rgb(L->gA); gB = rgb(L->gB); top = rgb(L->top); hor = rgb(L->hor); gStyle = L->ground; f.skyStyle = (float)L->sky; }
        else if (2 * r > 2e7f) f.skyStyle = 1;
        f.fogCol[0] = hor.x; f.fogCol[1] = hor.y; f.fogCol[2] = hor.z; f.skyTop[0] = top.x; f.skyTop[1] = top.y; f.skyTop[2] = top.z; f.skyHor[0] = hor.x; f.skyHor[1] = hor.y; f.skyHor[2] = hor.z;
        f.sunDir = norm(V(0.45f, 0.35f, -0.8f));
        { Xf g = xfIdent(); float s = r * 250; g.x = V(s, 0, 0); g.z = V(0, 0, s); g.t = V(camPos.x, 0, camPos.z); inst(PR_PLANE, g, gA, 1, gB, (float)(gStyle + 1)); }
        for (const Decal& d : decals) { vec3 rel = d.pos - camPos; float ext = tmax(d.sx, d.sz) * 0.71f; if (len(rel) > fogEnd * 1.1f + ext) continue;
            Xf m = xfYaw(d.yaw, d.pos); m = scaled(m, d.sx, 1, d.sz); m.t.y = 0; inst(PR_GRID, m, d.c1, 4, d.c2, (float)(d.pat + 16 * d.shape)); }
        // ball, stuck things, pusher
        { float pz = 1 + pulse * 0.06f * sinf(time * 30); Xf b = R; float cs = r * 2 * CORE * pz; b.x = b.x * cs; b.y = b.y * cs; b.z = b.z * cs; b.t = pos; inst(PR_SPHERE, b, spurtT > 0 && fmodf(time, 0.2f) < 0.1f ? rgb(0xFFE14D) : coreCol, 3, coreCol * 1.15f);
          for (const Lump& l : lumps) { Xf w2; w2.x = rot(R, l.local.x) * r * pz; w2.y = rot(R, l.local.y) * r * pz; w2.z = rot(R, l.local.z) * r * pz; w2.t = pos + rot(R, l.local.t) * (r * pz); inst(l.prim, w2, l.col, l.gold ? 5 : 0); } }
        for (const Stuck& s : stuck) { if (s.dist + s.scale * 0.5f < r * CORE * 1.02f) continue; Xf l = s.local;
            if (s.anim < 1) { float t = smooth(0, 1, s.anim); l.x = mix(s.from.x, s.local.x, t); l.y = mix(s.from.y, s.local.y, t); l.z = mix(s.from.z, s.local.z, t); l.t = mix(s.from.t, s.local.t, t) + norm(s.local.t) * (sinf(t * PI) * s.scale * 0.6f); }
            Xf w2; w2.x = rot(R, l.x); w2.y = rot(R, l.y); w2.z = rot(R, l.z); w2.t = pos + rot(R, l.t); drawType(s.type, s.seed, w2, s.gold); }
        shadow(pos, r * 1.15f, 0.45f);
        drawPip(); drawRival();
        if (stunT > 0) for (int i = 0; i < 5; i++) { float a = time * 6 + i * 1.2566f; Xf m = xfEuler(0, time * 200, 0); m = scaled(m, r * 0.16f, r * 0.16f, r * 0.16f); m.t = pos + V(cosf(a) * r * 0.7f, r * 1.35f, sinf(a) * r * 0.7f); inst(PR_SPHERE, m, rgb(0xFFE14D)); }
        // the world
        float cull = fogEnd * 1.25f;
        for (const Obj& o : objs) {
            vec3 rel = o.pos - camPos; float d = len(rel); if (d > cull + o.scale) continue; if (dot(rel, camF) < -o.scale * 2) continue;
            if (o.scale < r * 0.012f && d > r * 6) continue;
            const ObjType& T = g_types[o.type]; Xf w2 = xfYaw(o.yaw, o.pos); float sy = 1, sxz = 1, lift = 0;
            if (T.flags & F_BOB) { float b = sinf(o.phase * 2.6f + o.seed % 7) * 0.05f; sy = 1 + b; sxz = 1 - b * 0.5f; }
            if (o.mode == M_WALK) { float c = fabsf(sinf(o.spin)); if (T.flags & F_HOP) lift = c * T.height * o.scale * 0.6f; else { sy = 1 + c * 0.07f; sxz = 1 - c * 0.03f; } }
            if (o.mode == M_DRIVE) { sy = 1 + 0.03f * sinf(o.spin); }
            if (T.flags & F_FLOAT) lift = sinf(o.phase * 0.8f + o.seed % 5) * o.scale * 0.04f;
            if (o.jig > 0) { float j = o.jig * sinf(o.jig * 30) * 0.15f; sy *= 1 - j; sxz *= 1 + j * 0.6f; }
            w2.t.y += lift; w2 = scaled(w2, o.scale * sxz, o.scale * sy, o.scale * sxz);
            drawType(o.type, o.seed, w2, o.gold);
            if (d < fogEnd) shadow(V(o.pos.x, 0, o.pos.z), T.footR * o.scale * 1.1f, (o.mode == M_FLY || (T.flags & F_FLOAT)) ? 0.15f : (o.air ? 0.2f : 0.35f));
            if (o.gold && rnd() < 0.08f) { Bit b; b.p = o.pos + V(rnd(-1, 1) * o.scale * 0.5f, rnd(0, 1) * T.height * o.scale, rnd(-1, 1) * o.scale * 0.5f); b.v = V(0, o.scale * 0.6f, 0); b.life = b.max = 0.6f; b.size = o.scale * 0.08f; b.col = rgb(0xFFF4A0); b.kind = 2; bits.push_back(b); }
        }
        layer = 1; if (level < 0 || LD()->grass) drawClutter(mix(gA, V(0.2f, 0.45f, 0.25f), 0.35f));
        for (const Bit& b : bits) { float t = b.life / b.max;
            if (b.kind == 1) { float s = b.size * (1.4f - t * 0.6f) * tmin(1.0f, t * 3); Xf m = scaled(xfIdent(), s, s * 0.8f, s); m.t = b.p; inst(PR_SPHERE, m, V(1, 0.98f, 1)); }
            else { Xf m = xfEuler(b.life * 700, b.life * 500, 0); float s = b.size * (b.kind == 2 ? tmin(1.0f, t * 2) : 1); m = scaled(m, s, s, s); m.t = b.p; inst(b.kind == 2 ? PR_SPHERE : PR_CUBE, m, b.col); } }
        layer = 0;
        drawMayor(); drawGoose();
        buildUI(f);
    }

    // ---------------- HUD
    float u = 1;
    void vtx(float x, float y, vec3 c, float a) { UiV v; v.x = x / W * 2 - 1; v.y = y / H * 2 - 1; v.r = c.x; v.g = c.y; v.b = c.z; v.a = a; F->ui.push_back(v); }
    void quad(float x0, float y0, float x1, float y1, vec3 c, float a) { vtx(x0, y0, c, a); vtx(x1, y0, c, a); vtx(x1, y1, c, a); vtx(x0, y0, c, a); vtx(x1, y1, c, a); vtx(x0, y1, c, a); }
    void disc(float cx, float cy, float rad, vec3 c, float a, float inner = 0, int N = 40) {
        for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N;
            if (inner <= 0) { vtx(cx, cy, c, a); vtx(cx + cosf(a0) * rad, cy + sinf(a0) * rad, c, a); vtx(cx + cosf(a1) * rad, cy + sinf(a1) * rad, c, a); }
            else { float x0 = cx + cosf(a0) * inner, y0 = cy + sinf(a0) * inner, x1 = cx + cosf(a1) * inner, y1 = cy + sinf(a1) * inner, X0 = cx + cosf(a0) * rad, Y0 = cy + sinf(a0) * rad, X1 = cx + cosf(a1) * rad, Y1 = cy + sinf(a1) * rad;
                vtx(x0, y0, c, a); vtx(X0, Y0, c, a); vtx(X1, Y1, c, a); vtx(x0, y0, c, a); vtx(X1, Y1, c, a); vtx(x1, y1, c, a); } }
    }
    void rrect(float x0, float y0, float x1, float y1, float rad, vec3 c, float a) {   // rounded rectangle
        rad = tmin(rad, tmin((x1 - x0), (y1 - y0)) * 0.5f);
        quad(x0 + rad, y0, x1 - rad, y1, c, a); quad(x0, y0 + rad, x0 + rad, y1 - rad, c, a); quad(x1 - rad, y0 + rad, x1, y1 - rad, c, a);
        float cx[4] = { x0 + rad, x1 - rad, x1 - rad, x0 + rad }, cy[4] = { y0 + rad, y0 + rad, y1 - rad, y1 - rad };
        for (int k = 0; k < 4; k++) for (int i = 0; i < 6; i++) { float a0 = (k * 0.5f + 1.0f + i / 12.0f) * PI, a1 = (k * 0.5f + 1.0f + (i + 1) / 12.0f) * PI; vtx(cx[k], cy[k], c, a); vtx(cx[k] + cosf(a0) * rad, cy[k] + sinf(a0) * rad, c, a); vtx(cx[k] + cosf(a1) * rad, cy[k] + sinf(a1) * rad, c, a); }
    }
    static float textW(const std::string& s, float px) { return s.empty() ? 0 : (s.size() * 6 - 1) * px; }
    // bubbly text: every font pixel is a fat dot, so the letters come out round. outline: a dark rim under each dot
    void text(const std::string& s, float x, float y, float px, vec3 c, float a = 1, float wob = 0, bool rainbow = false, bool outline = true) {
        int segs = px > 6 ? 10 : 7;
        for (int pass = outline ? 0 : 1; pass < 2; pass++) {
            float cx = x; for (size_t i = 0; i < s.size(); i++) {
                const char* g = glyphRows(s[i]); float oy = wob > 0 ? sinf(time * 6 + i * 0.7f) * wob * px : 0;
                vec3 col = rainbow ? rgb(PALETTE[(i * 5 + 2) % NPAL]) : c;
                if (g) { size_t Lg = strlen(g); for (int ry = 0; ry < 7; ry++) for (int rx = 0; rx < 5; rx++) { size_t k = ry * 5 + rx; if (k >= Lg || g[k] != '#') continue;
                    float X = cx + rx * px + px * 0.5f, Y = y + ry * px + oy + px * 0.5f;
                    if (px < 2.1f * u) {   // small text: round dots would not show, square pixels are much cheaper
                        if (pass == 0) quad(X - px * 0.5f, Y - px * 0.3f, X + px * 0.8f, Y + px * 0.8f, V(0.2f, 0.09f, 0.3f), a * 0.9f);
                        else quad(X - px * 0.5f, Y - px * 0.5f, X + px * 0.5f, Y + px * 0.5f, col, a);
                    }
                    else if (pass == 0) disc(X, Y + px * 0.28f, px * 0.98f, V(0.2f, 0.09f, 0.3f), a * 0.9f, 0, segs);
                    else { disc(X, Y, px * 0.66f, col, a, 0, segs); } } }
                cx += px * 6; }
        }
    }
    void textC(const std::string& s, float cx, float y, float px, vec3 c, float a = 1, float wob = 0, bool rb = false, bool ol = true) { text(s, cx - textW(s, px) * 0.5f, y, px, c, a, wob, rb, ol); }
    std::vector<std::string> wrap(const std::string& s, size_t w) { std::vector<std::string> out; std::string line, word; for (size_t i = 0; i <= s.size(); i++) { char ch = i < s.size() ? s[i] : ' '; if (ch == ' ') { if (line.size() + word.size() + (line.empty() ? 0 : 1) > w) { out.push_back(line); line = word; } else { if (!line.empty()) line += ' '; line += word; } word.clear(); } else word += ch; } if (!line.empty()) out.push_back(line); return out; }
    void vignette(float strength, vec3 c) {
        float cx = W * 0.5f, cy = H * 0.5f, rx = W * 0.62f, ry = H * 0.62f, R2 = (float)(W + H); const int N = 48;
        for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N;
            float x0 = cx + cosf(a0) * rx, y0 = cy + sinf(a0) * ry, x1 = cx + cosf(a1) * rx, y1 = cy + sinf(a1) * ry, X0 = cx + cosf(a0) * R2, Y0 = cy + sinf(a0) * R2, X1 = cx + cosf(a1) * R2, Y1 = cy + sinf(a1) * R2;
            vtx(x0, y0, c, 0); vtx(X0, Y0, c, strength); vtx(X1, Y1, c, strength); vtx(x0, y0, c, 0); vtx(X1, Y1, c, strength); vtx(x1, y1, c, 0); }
    }
    void speedLines(float k) {
        u32 s = (u32)(time * 30) * 2654435761u; float cx = W * 0.5f, cy = H * 0.5f, D = sqrtf((float)W * W + (float)H * H) * 0.5f;
        for (int i = 0; i < 28; i++) { float a = rnd01(s) * 2 * PI, r0 = D * (0.45f + rnd01(s) * 0.25f), r1 = D * 1.05f, wd = (2 + rnd01(s) * 4) * u; vec3 c = V(1, 1, 1);
            float ca = cosf(a), sa = sinf(a); vtx(cx + ca * r0, cy + sa * r0, c, 0); vtx(cx + ca * r1 - sa * wd, cy + sa * r1 + ca * wd, c, 0.5f * k); vtx(cx + ca * r1 + sa * wd, cy + sa * r1 - ca * wd, c, 0.5f * k); }
    }
    void sunburst(float cx, float cy, vec3 c1, vec3 c2, float a) {   // comic-book rays behind a slam card
        float D = (float)(W + H); const int N = 24; float sp = time * 0.4f;
        for (int i = 0; i < N; i++) { float a0 = sp + i * 2 * PI / N, a1 = sp + (i + 1) * 2 * PI / N; vec3 c = (i & 1) ? c1 : c2;
            vtx(cx, cy, c, a); vtx(cx + cosf(a0) * D, cy + sinf(a0) * D, c, a); vtx(cx + cosf(a1) * D, cy + sinf(a1) * D, c, a); }
    }
    void powWords() {   // DOKAN! SUGOI! and friends: slam in, wobble, float up and fade
        for (const Pow& p : pows) { float t = p.t, sl = 1 + 1.6f * expf(-t * 14), a = clampf(t * 10, 0, 1) * clampf((1.3f - t) * 3, 0, 1);
            textC(p.s, W * p.x, H * p.y - t * 30 * u, p.size * u * sl, p.c, a, 0.25f, p.rb); }
    }
    void rollCard() {   // READY? ... ROLL!! at the start of a level
        float t = rollCardT; if (t > 2.2f || level < 0) return; vec3 white = V(1, 1, 1);
        if (t < 0.95f) { float k = clampf(t * 6, 0, 1); textC("READY?", W * 0.5f, H * 0.36f, 10 * u * (1 + 0.6f * expf(-t * 10)), white, k, 0.3f); return; }
        float t2 = t - 0.95f, out = clampf((2.2f - t) * 4, 0, 1); sunburst(W * 0.5f, H * 0.42f, rgb(0xFFE14D), rgb(0xFF6FA8), 0.45f * out * clampf(t2 * 8, 0, 1));
        textC("ROLL!!", W * 0.5f, H * 0.34f, 16 * u * (1 + 2.0f * expf(-t2 * 12)), white, out, 0.4f, true);
        textC("and make it MAGNIFICENT", W * 0.5f, H * 0.34f + 130 * u, 4 * u, rgb(0xFFE14D), out, 0.3f);
    }
    void buildUI(FrameDesc& f) {
        (void)f; u = H / 720.0f;
        vec3 white = V(1, 1, 1), yel = rgb(0xFFE14D), pink = rgb(0xFF6FA8), ink = rgb(0x2A1A3A);
        vignette(0.22f, rgb(0x7A3AA0));
        if (boostT > 0) speedLines(clampf(boostT / 0.55f, 0, 1));
        // the Mayor's speech bubble
        if (duckShow > 0.01f && talkText.size()) {
            std::string shown = talkText.substr(0, talkShown); std::vector<std::string> lines = wrap(shown, 30); float px = 3.0f * u, lh = px * 9;
            bool g = talkWho == WHO_GOOSE; float show = g ? gooseShow : duckShow;
            float bw = 30 * 6 * px + 30 * u, bh = tmax(1, (int)wrap(talkText, 30).size()) * lh + 26 * u; float x1 = g ? W * 0.18f + bw : W * 0.82f, x0 = x1 - bw, y1 = H * 0.8f, y0 = y1 - bh; float a = smooth(0, 1, tmax(show, 0.3f));
            rrect(x0 - 3 * u, y0 + 3 * u, x1 + 3 * u, y1 + 6 * u, 18 * u, ink, 0.5f * a); rrect(x0, y0, x1, y1, 16 * u, white, 0.96f * a);
            if (g) { vtx(x0 + 40 * u, y1 - 2, white, 0.96f * a); vtx(x0 + 10 * u, y1 - 2, white, 0.96f * a); vtx(x0 - 10 * u, y1 + 26 * u, white, 0.96f * a); }
            else { vtx(x1 - 40 * u, y1 - 2, white, 0.96f * a); vtx(x1 - 10 * u, y1 - 2, white, 0.96f * a); vtx(x1 + 10 * u, y1 + 26 * u, white, 0.96f * a); }
            text(WHONAME[talkWho], x0 + 14 * u, y0 - 11 * u, 2.4f * u, g ? V(1, 1, 1) : yel, a);
            for (size_t i = 0; i < lines.size(); i++) text(lines[i], x0 + 15 * u, y0 + 14 * u + i * lh, px, ink, a, 0, false, false);
        }
        int totalStars = 0; for (int i = 0; i < NLEVELS; i++) totalStars += stars[i];
        if (mode == TITLE) {
            float s = 15 * u; textC("KARAMATI", W * 0.5f, H * 0.08f, s, white, 1, 0.6f, true);
            textC("roll up everything. win the election.", W * 0.5f, H * 0.08f + s * 8.6f, 4.0f * u, white, 1);
            static const char* OPT[4] = { "STORY", "ENDLESS", "DAILY", "QUIT" };
            rrect(W * 0.5f - 175 * u, H * 0.44f - 30 * u, W * 0.5f + 175 * u, H * 0.44f + 236 * u, 30 * u, rgb(0x3A2050), 0.55f);
            for (int i = 0; i < 4; i++) { bool sel = menuSel == i; float y = H * 0.44f + i * 56 * u, pop = sel ? 1 + 0.05f * sinf(time * 6) : 1;
                if (sel) rrect(W * 0.5f - 150 * u, y - 12 * u, W * 0.5f + 150 * u, y + 46 * u, 22 * u, pink, 0.85f);
                textC(OPT[i], W * 0.5f, y, 6 * u * pop, sel ? white : V(1, 0.9f, 1), sel ? 1 : 0.75f, sel ? 0.2f : 0); }
            if (menuSel == 2) { char d[96]; u32 td = today(); if (dailyDay == td && dailyBest > 0) snprintf(d, sizeof d, "today's world, 5 minutes. your best today: %s", fmtSize(dailyBest).c_str()); else snprintf(d, sizeof d, "today's world, the same for everyone. 5 minutes. how big?");
                textC(d, W * 0.5f, H * 0.44f + 4 * 56 * u - 6 * u, 2.2f * u, white, 0.85f); }
            char b[160]; int nf = 0; for (u8 x : found) nf += x;
            snprintf(b, sizeof b, "stars %d / %d     things discovered %d / %d     biggest endless ball %s", totalStars, NLEVELS * 3, nf, (int)g_types.size(), bestD > 0 ? fmtSize(bestD).c_str() : "-");
            textC(b, W * 0.5f, H * 0.84f, 2.6f * u, yel, 0.95f);
            textC("up / down: choose   enter: go   wasd / arrows: roll   space: zoom   m: music   esc: pause", W * 0.5f, H * 0.92f, 2.2f * u, white, 0.85f);
            return;
        }
        if (mode == SELECT) { levelSelect(); return; }
        if (mode == CUTSCENE) { cutsceneUI(); return; }
        double D = 2.0 * r;
        // size, top left
        rrect(14 * u, 14 * u, 400 * u, 128 * u, 22 * u, rgb(0x3A2050), 0.25f);
        text("DIAMETER", 30 * u, 26 * u, 2.6f * u, pink);
        { float pop = 1 + pulse * 0.08f; text(fmtSize(D), 30 * u, 46 * u - pulse * 3 * u, 6.2f * u * pop, white, 1, 0.08f); }
        text("THINGS " + fmtNum(things), 30 * u, 104 * u, 2.4f * u, white, 0.95f);
        if (combo >= 3) { float pop = 1 + 0.3f * expf(-comboT * 8); char b[32]; snprintf(b, sizeof b, "COMBO x%d", combo); text(b, 30 * u, 140 * u, 4.2f * u * pop, white, clampf(1.3f - comboT, 0, 1) + 0.3f, 0.3f, true); }
        // the goose ball: how big it is, and where, if it's off screen
        if (rv.on && mode == PLAY) { bool big = rv.r > r * 1.15f, small = r > rv.r * 1.15f; vec3 gc = big ? rgb(0xFF5A5A) : (small ? rgb(0x7CE06A) : white);
            text("GOOSE BALL " + fmtSize(2.0 * rv.r), 30 * u, 186 * u, 2.6f * u, gc, 0.95f); text(big ? "bigger than you: RUN!" : (small ? "smaller: roll it up!" : "same size: bonk!"), 30 * u, 210 * u, 2.0f * u, gc, 0.85f);
            vec3 rel = rv.pos + V(0, rv.r, 0) - camPos; float z = dot(rel, camF), sx = dot(rel, camR), sy = dot(rel, camU);
            bool onScreen = z > 0 && fabsf(sx / (z * tanX)) < 0.95f && fabsf(sy / (z * tanY)) < 0.9f;
            if (!onScreen) { float ex = sx, ey = -sy; if (z <= 0) { ey = fabsf(ey) + 1e-3f; } float m = tmax(fabsf(ex) / (W * 0.45f), fabsf(ey) / (H * 0.42f)); if (m < 1e-9f) m = 1;
                float px = W * 0.5f + ex / m, py = H * 0.5f + ey / m; disc(px, py, 16 * u, rgb(0x2A1A3A), 0.5f); disc(px, py, 13 * u, gc, 0.95f); textC("G", px, py - 9 * u, 2.6f * u, rgb(0x2A1A3A), 1, 0, false, false); } }
        // the goal ring, top right: your ball inside the next milestone's circle
        if (level >= 0) {   // story: the goal ring, the clock, and the star marks
            const LevelDef& L = levels()[level]; float cx = W - 105 * u, cy = 100 * u, R0 = 72 * u; int st = starsFor(D); double tgt = L.goalD * (st == 0 ? 1.0 : st == 1 ? 1.5 : 2.5);
            float fr = (float)clamp01(D / tgt);
            disc(cx, cy + 4 * u, R0 + 8 * u, V(0.2f, 0.1f, 0.3f), 0.4f); disc(cx, cy, R0 + 4 * u, white, 0.35f); disc(cx, cy, R0, goalHit ? yel : white, 0.95f, R0 - 5 * u);
            disc(cx, cy, R0 * fr, pink, 0.95f); disc(cx - R0 * fr * 0.3f, cy - R0 * fr * 0.3f, R0 * fr * 0.25f, V(1, 0.85f, 0.92f), 0.7f);
            for (int i = 0; i < 3; i++) star(cx - 36 * u + i * 36 * u, cy + R0 + 22 * u, 13 * u, i < st ? yel : V(0.3f, 0.2f, 0.4f), i < st ? 1 : 0.6f);
            textC(st >= 3 ? "MAXIMUM!" : (st == 0 ? "GOAL " : "NEXT STAR ") + fmtSize(tgt), cx, cy + R0 + 44 * u, 2.4f * u, white);
            int secs = (int)ceilf(levelT); char tb[32]; snprintf(tb, sizeof tb, "%d:%02d", secs / 60, secs % 60); bool hurry = levelT < 30;
            float tp = hurry ? 1 + 0.12f * fabsf(sinf(time * 8)) : 1;
            rrect(W * 0.5f - 90 * u, 10 * u, W * 0.5f + 90 * u, 78 * u, 20 * u, rgb(0x3A2050), 0.3f);
            textC(tb, W * 0.5f, 18 * u, 6.5f * u * tp, hurry ? rgb(0xFF6A6A) : white, 1, hurry ? 0.2f : 0);
            textC(L.name, W * 0.5f, 84 * u, 2.2f * u, yel, 0.9f);
            if (goalHit && goalT < 6 && fmodf(time, 0.8f) < 0.55f) textC("GOAL! keep going, or press ENTER to finish", W * 0.5f, H * 0.3f, 4 * u, yel, 1, 0.3f, true);
            else if (goalHit) textC("enter: finish", W * 0.5f, 102 * u, 2.2f * u, white, 0.8f);
        } else
        { float cx = W - 105 * u, cy = 100 * u, R0 = 72 * u; double nm = milestone(mileIdx), pm = mileIdx > 0 ? milestone(mileIdx - 1) : 0.0;
          float fr = (float)clamp01(D / nm); float pr = (float)clamp01((D - pm) / (nm - pm));
          disc(cx, cy + 4 * u, R0 + 8 * u, V(0.2f, 0.1f, 0.3f), 0.4f); disc(cx, cy, R0 + 4 * u, white, 0.35f); disc(cx, cy, R0, white, 0.95f, R0 - 5 * u);
          for (int i = 0; i < 12; i++) { float a = i * PI / 6 + time * 0.3f; disc(cx + cosf(a) * (R0 - 2.5f * u), cy + sinf(a) * (R0 - 2.5f * u), 3.5f * u, yel, 0.9f, 0, 8); }
          disc(cx, cy, R0 * fr, pink, 0.95f); disc(cx - R0 * fr * 0.3f, cy - R0 * fr * 0.3f, R0 * fr * 0.25f, V(1, 0.85f, 0.92f), 0.7f);
          textC("NEXT " + fmtSize(nm), cx, cy + R0 + 14 * u, 2.4f * u, white);
          rrect(cx - R0, cy + R0 + 34 * u, cx + R0, cy + R0 + 42 * u, 4 * u, V(0.2f, 0.1f, 0.3f), 0.6f); rrect(cx - R0, cy + R0 + 34 * u, cx - R0 + tmax(8 * u, 2 * R0 * pr), cy + R0 + 42 * u, 4 * u, yel, 1);
          if (daily) { int secs = (int)ceilf(dailyT); char tb[32]; snprintf(tb, sizeof tb, "%d:%02d", secs / 60, secs % 60); bool hurry = dailyT < 30; float tp = hurry ? 1 + 0.12f * fabsf(sinf(time * 8)) : 1;
            rrect(W * 0.5f - 90 * u, 10 * u, W * 0.5f + 90 * u, 78 * u, 20 * u, rgb(0x3A2050), 0.3f); textC(tb, W * 0.5f, 18 * u, 6.5f * u * tp, hurry ? rgb(0xFF6A6A) : white, 1, hurry ? 0.2f : 0);
            textC("DAILY  " + dayName(dailyDay), W * 0.5f, 84 * u, 2.2f * u, yel, 0.9f);
            if (dailyBest > 0) textC("today's best " + fmtSize(dailyBest), W * 0.5f, 102 * u, 2.2f * u, white, 0.8f); } }
        // the Mayor's order card
        if (req.on) { float x1 = W - 20 * u, x0 = x1 - 290 * u, y0 = 254 * u, y1 = y0 + 96 * u; float wob = sinf(time * 3) * 2 * u;
            rrect(x0, y0 + 4 * u, x1, y1 + 4 * u, 16 * u, ink, 0.4f); rrect(x0, y0, x1, y1, 16 * u, rgb(0xFFF6E0), 0.97f);
            text("MAYOR'S ORDER", x0 + 14 * u, y0 + 10 * u + wob, 2.2f * u, pink, 1, 0, false, false);
            vec3 cc = req.kind == 0 ? rgb(CSHOW[req.cls]) : rgb(0x5A7BFF); if (req.kind == 0) disc(x0 + 26 * u, y0 + 46 * u, 11 * u, cc, 1);
            char b[64]; snprintf(b, sizeof b, "%d/%d", req.got, req.need);
            text(req.what, x0 + (req.kind == 0 ? 44 : 14) * u, y0 + 36 * u, 3.0f * u, req.kind == 0 ? cc : ink, 1, 0, false, req.kind == 0);
            text(b, x1 - textW(b, 3.4f * u) - 14 * u, y0 + 60 * u, 3.4f * u, ink, 1, 0, false, false);
            float tp = clampf(req.left / req.total, 0, 1); rrect(x0 + 14 * u, y1 - 18 * u, x0 + 180 * u, y1 - 10 * u, 4 * u, V(0.85f, 0.8f, 0.9f), 1); rrect(x0 + 14 * u, y1 - 18 * u, x0 + 14 * u + tmax(8 * u, 166 * u * tp), y1 - 10 * u, 4 * u, tp < 0.25f && fmodf(time, 0.4f) < 0.2f ? rgb(0xFF3A3A) : rgb(0x5EE07A), 1); }
        // event banner
        if (ev.kind) { char b[96]; snprintf(b, sizeof b, "%s  %d", ev.name.c_str(), (int)ceilf(ev.left)); textC(b, W * 0.5f, (level >= 0 ? 122 : 24) * u, 4.4f * u, yel, 1, 0.3f, ev.kind == 4); }
        // pickups, bottom left
        for (size_t i = 0; i < pops.size(); i++) { const Popup& p = pops[pops.size() - 1 - i]; float a = clampf(3.5f - p.t, 0, 1) * (1 - i * 0.12f); float ys = H - 56 * u - i * 34 * u - (p.t < 0.15f ? (0.15f - p.t) * 120 * u : 0);
            float sc = p.big ? 3.8f : 3.2f; text((p.big ? "" : "+ ") + p.text, 26 * u, ys, sc * u, mix(p.col, V(1, 1, 1), 0.2f), a, p.big ? 0.15f : 0); }
        // boost meter
        { float w = 140 * u, x = W * 0.5f - w * 0.5f, y = H - 28 * u; float k = boostCd <= 0 ? 1 : clampf(1 - boostCd / 2.0f, 0, 1);
          rrect(x, y, x + w, y + 10 * u, 5 * u, V(0.2f, 0.1f, 0.3f), 0.5f); rrect(x, y, x + tmax(10 * u, w * k), y + 10 * u, 5 * u, k >= 1 ? yel : V(0.8f, 0.8f, 0.9f), 0.95f); if (k >= 1) textC("SPACE: ZOOM!", W * 0.5f, y - 20 * u, 2.2f * u, white, 0.85f); }
        // milestone banner
        if (bannerT > 0) { float t = bannerT, a = clampf(t * 4, 0, 1) * clampf((4 - t) * 2, 0, 1); float pop = 1 + 0.25f * expf(-t * 6) * sinf(t * 30);
            textC(banner, W * 0.5f, H * 0.2f, 7.5f * u * pop, yel, a, 0.35f, true); textC(banner2, W * 0.5f, H * 0.2f + 70 * u, 3.6f * u, white, a, 0.15f); }
        powWords(); if (mode == PLAY) rollCard();
        if (hintT < 9 && mode == PLAY && rollCardT > 2.2f) { float a = clampf(9 - hintT, 0, 1); textC("roll into things smaller than you to stick them on. bigger things bonk!", W * 0.5f, H * 0.86f, 2.6f * u, white, a); }
        if (mode == PAUSE) pauseScreen();
        if (mode == RESULTS) resultsScreen();
    }
    void star(float cx, float cy, float R, vec3 c, float a) {
        for (int i = 0; i < 5; i++) { float a0 = -PI * 0.5f + i * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5; float ri = R * 0.45f;
            vtx(cx, cy, c, a); vtx(cx + cosf(a0) * R, cy + sinf(a0) * R, c, a); vtx(cx + cosf(a1) * ri, cy + sinf(a1) * ri, c, a);
            vtx(cx, cy, c, a); vtx(cx + cosf(a2) * ri, cy + sinf(a2) * ri, c, a); vtx(cx + cosf(a0) * R, cy + sinf(a0) * R, c, a); }
    }
    void levelSelect() {
        vec3 white = V(1, 1, 1), yel = rgb(0xFFE14D), pink = rgb(0xFF6FA8), ink = rgb(0x2A1A3A);
        quad(0, 0, (float)W, (float)H, V(0.25f, 0.12f, 0.4f), 0.45f);
        textC("CAMPAIGN TRAIL", W * 0.5f, H * 0.04f, 7 * u, white, 1, 0.3f, true);
        float x0 = W * 0.05f, x1 = W * 0.47f, y0 = H * 0.15f, rh = H * 0.75f / NLEVELS;
        for (int i = 0; i < NLEVELS; i++) { const LevelDef& L = levels()[i]; bool sel = selLevel == i, un = unlocked(i); float y = y0 + i * rh;
            if (sel) rrect(x0 - 8 * u, y - 3 * u, x1, y + rh - 3 * u, 10 * u, pink, 0.85f);
            char b[64]; snprintf(b, sizeof b, "%2d  %s", i + 1, un ? L.name : "? ? ?"); text(b, x0, y + rh * 0.2f, tmin(2.6f * u, rh / 12), un ? white : V(0.7f, 0.6f, 0.8f), un ? 1 : 0.6f, 0, false, true);
            for (int k = 0; k < 3; k++) star(x1 - 70 * u + k * 22 * u, y + rh * 0.45f, rh * 0.32f, k < stars[i] ? yel : V(0.3f, 0.2f, 0.4f), k < stars[i] ? 1 : 0.5f); }
        const LevelDef& L = levels()[selLevel]; bool un = unlocked(selLevel); float px0 = W * 0.52f, px1 = W * 0.95f, py0 = H * 0.15f, py1 = H * 0.86f;
        rrect(px0, py0 + 5 * u, px1, py1 + 5 * u, 24 * u, ink, 0.4f); rrect(px0, py0, px1, py1, 24 * u, rgb(0xFFF6E8), 0.97f);
        float cx = (px0 + px1) * 0.5f, ty = py0 + 26 * u;
        if (!un) { textC("LOCKED", cx, ty + 60 * u, 7 * u, pink, 1, 0.2f); textC("get a star on the level before this one!", cx, ty + 150 * u, 2.6f * u, ink, 1, 0, false, false); }
        else {
            textC(L.name, cx, ty, tmin(4.6f * u, (px1 - px0 - 30 * u) / (strlen(L.name) * 6.0f)), pink, 1, 0.1f);
            textC(L.tag, cx, ty + 46 * u, tmin(2.4f * u, (px1 - px0 - 30 * u) / (strlen(L.tag) * 6.0f)), ink, 1, 0, false, false);
            char b[96]; snprintf(b, sizeof b, "start %s", fmtSize(L.startD).c_str()); textC(b, cx, ty + 96 * u, 3 * u, ink, 1, 0, false, false);
            snprintf(b, sizeof b, "goal %s", fmtSize(L.goalD).c_str()); textC(b, cx, ty + 134 * u, 4 * u, rgb(0x3A8A4A), 1, 0, false, false);
            snprintf(b, sizeof b, "time %d minutes", (int)L.minutes); textC(b, cx, ty + 180 * u, 3 * u, ink, 1, 0, false, false);
            for (int k = 0; k < 3; k++) { float sx = cx - 120 * u + k * 120 * u; star(sx, ty + 250 * u, 24 * u, k < stars[selLevel] ? yel : V(0.75f, 0.7f, 0.8f), 1);
                textC(fmtSize(L.goalD * (k == 0 ? 1.0 : k == 1 ? 1.5 : 2.5)), sx, ty + 282 * u, 2.0f * u, ink, 1, 0, false, false); }
            if (levelBest[selLevel] > 0) { snprintf(b, sizeof b, "your best: %s", fmtSize(levelBest[selLevel]).c_str()); textC(b, cx, ty + 320 * u, 2.6f * u, pink, 1, 0, false, false); }
            if (fmodf(time, 1.0f) < 0.7f) textC("press enter to roll!", cx, py1 - 50 * u, 4 * u, pink, 1, 0.2f);
        }
        textC("up / down: choose   enter: play   esc: back", W * 0.5f, H * 0.93f, 2.4f * u, white, 0.9f);
    }
    void cutsceneUI() {
        vec3 white = V(1, 1, 1), yel = rgb(0xFFE14D), ink = rgb(0x2A1A3A);
        if (script.empty()) return; const Line& l = script[lineIdx];
        if (special >= 0) {   // the special's title: a big slam card for the first moments, then a small heading
            const SpecialDef& S = specials()[special]; float k = clampf(modeT * 3, 0, 1);
            if (modeT < 2.6f) { float out = clampf((2.6f - modeT) * 3, 0, 1); quad(0, 0, (float)W, (float)H, rgb(0x2A1040), 0.55f * out);
                float sl = 1 + 1.5f * expf(-modeT * 8); textC("~ SPECIAL ~", W * 0.5f, H * 0.3f, 3.4f * u, yel, k * out, 0.2f);
                textC(S.title, W * 0.5f, H * 0.36f, tmin(9 * u, W * 0.9f / (strlen(S.title) * 6.0f)) * sl, white, k * out, 0.3f, true); textC(S.sub, W * 0.5f, H * 0.36f + 86 * u, 3.4f * u, white, k * out, 0.1f); return; }
            textC(S.title, W * 0.5f, H * 0.04f, 4 * u, white, 0.9f, 0.2f, true);
        }
        if (level >= 0 && afterScene == 0) { const LevelDef& L = levels()[level]; float a = clampf(modeT * 2, 0, 1);
            char b[64]; snprintf(b, sizeof b, "LEVEL %d", level + 1); textC(b, W * 0.5f, H * 0.05f, 3 * u, yel, a);
            textC(L.name, W * 0.5f, H * 0.05f + 34 * u, 7 * u, white, a, 0.3f, true); textC(L.tag, W * 0.5f, H * 0.05f + 104 * u, 3 * u, white, a); }
        float x0 = W * 0.2f, x1 = W * 0.8f, y1 = H * 0.95f; float px = 3.2f * u; size_t wc = (size_t)((x1 - x0 - 40 * u) / (px * 6)); std::vector<std::string> all = wrap(l.text, wc);
        float y0 = y1 - (all.size() * px * 10 + 50 * u);
        vec3 nc = l.who == WHO_DUCK ? yel : l.who == WHO_GOOSE ? V(1, 1, 1) : l.who == WHO_PIP ? rgb(0x7CE06A) : white;
        rrect(x0 - 4 * u, y0 + 6 * u, x1 + 4 * u, y1 + 6 * u, 22 * u, ink, 0.5f); rrect(x0, y0, x1, y1, 20 * u, l.who == WHO_SIGN ? rgb(0x3A2A5A) : white, 0.96f);
        if (l.who != WHO_SIGN) { float nw = textW(WHONAME[l.who], 3 * u) + 30 * u; rrect(x0 + 20 * u, y0 - 22 * u, x0 + 20 * u + nw, y0 + 14 * u, 14 * u, l.who == WHO_GOOSE ? rgb(0xC02040) : l.who == WHO_PIP ? rgb(0x3A9A4A) : rgb(0xFF6FA8), 1);
            text(WHONAME[l.who], x0 + 35 * u, y0 - 12 * u, 3 * u, nc, 1); }
        std::string shown = std::string(l.text).substr(0, lineShown); std::vector<std::string> lines = wrap(shown, wc);
        for (size_t i = 0; i < lines.size(); i++) text(lines[i], x0 + 22 * u, y0 + 26 * u + i * px * 10, px, l.who == WHO_SIGN ? yel : ink, 1, 0, false, l.who == WHO_SIGN);
        if (lineShown >= (int)strlen(l.text) && fmodf(time, 0.8f) < 0.5f) text("enter >", x1 - textW("enter >", 2.4f * u) - 20 * u, y1 - 24 * u, 2.4f * u, rgb(0xFF6FA8), 1, 0, false, false);
        text("esc: skip", 16 * u, H - 26 * u, 2.0f * u, white, 0.7f);
    }
    void resultsScreen() {
        vec3 white = V(1, 1, 1), yel = rgb(0xFFE14D), pink = rgb(0xFF6FA8), ink = rgb(0x2A1A3A);
        bool dly = level < 0; const LevelDef* L = dly ? 0 : &levels()[level]; bool cheer = lastStars > 0 || (dly && dailyNewBest);
        if (modeT < 1.5f) {   // the finish card: a slam of text over a sunburst
            float k = clampf(modeT * 5, 0, 1), out = clampf((1.5f - modeT) * 4, 0, 1); sunburst(W * 0.5f, H * 0.45f, rgb(0xFFE14D), rgb(0xFF6FA8), 0.55f * k * out);
            float sl = 1 + 2.5f * expf(-modeT * 9); textC(dly || goalHit ? "FINISH!!" : "TIME UP!", W * 0.5f, H * 0.38f, 14 * u * sl, white, k * out, 0.3f, true);
            if (modeT < 1.3f) return; }
        float a = clampf((modeT - 1.3f) * 3, 0, 1);
        quad(W * 0.5f, 0, (float)W, (float)H, V(0.2f, 0.1f, 0.35f), 0.35f * a);
        // the turntable: label the best things on the ball as they swing into view
        if (modeT > 2.0f) { float la = a * clampf((modeT - 2.0f) * 2, 0, 1);
            vec3 bc = pos - camPos; float bz = dot(bc, camF); float bsx = bz > 0 ? W * 0.5f * (1 + dot(bc, camR) / (bz * tanX)) : W * 0.25f;
            for (size_t k = 0; k < trophies.size(); k++) { const Trophy& t = trophies[k]; if (t.idx < 0 || t.idx >= (int)stuck.size()) continue; const Stuck& st = stuck[t.idx];
                vec3 p = pos + rot(R, st.local.t); vec3 out = p - pos; float facing = dot(norm(out), norm(camPos - pos)); if (facing < 0.05f) continue;
                vec3 rel = p - camPos; float z = dot(rel, camF); if (z <= 0) continue; float sx = W * 0.5f * (1 + dot(rel, camR) / (z * tanX)), sy = H * 0.5f * (1 - dot(rel, camU) / (z * tanY));
                float fa = la * clampf((facing - 0.05f) * 4, 0, 1); float px = 2.2f * u, tw = textW(t.label, px); bool left = sx < bsx; float lx = left ? sx - 70 * u - tw : sx + 70 * u; float ly = sy - 40 * u + (float)k * 6 * u;
                if (!left && lx + tw > W * 0.48f) { lx = W * 0.48f - tw; }
                if (lx < 10 * u) lx = 10 * u;
                for (int q = 1; q <= 8; q++) { float f = q / 9.0f; float qx = sx + ((left ? lx + tw : lx) - sx) * f, qy = sy + (ly + 10 * u - sy) * f; disc(qx, qy, 1.8f * u, white, fa * 0.8f, 0, 6); }
                disc(sx, sy, 6 * u, ink, fa * 0.6f); disc(sx, sy, 4.5f * u, t.col, fa);
                rrect(lx - 8 * u, ly - 4 * u, lx + tw + 8 * u, ly + 22 * u, 10 * u, ink, 0.7f * fa); text(t.label, lx, ly, px, t.col, fa, 0, false, false); } }
        float x0 = W * 0.53f, x1 = W * 0.95f, y0 = H * 0.1f, y1 = H * 0.9f, cx = (x0 + x1) * 0.5f;
        rrect(x0, y0 + 6 * u, x1, y1 + 6 * u, 26 * u, ink, 0.5f * a); rrect(x0, y0, x1, y1, 26 * u, rgb(0xFFF6E8), 0.97f * a);
        char b[128];
        if (dly) {
            textC(dailyNewBest ? "NEW BEST!" : "DAILY DONE!", cx, y0 + 24 * u, 7 * u, dailyNewBest ? pink : rgb(0x8A6AC8), a, 0.3f, dailyNewBest);
            textC("daily ball for " + dayName(dailyDay), cx, y0 + 100 * u, 3 * u, ink, a, 0, false, false);
            snprintf(b, sizeof b, "your ball: %s", fmtSize(2.0 * r).c_str()); textC(b, cx, y0 + 170 * u, 4 * u, ink, a, 0, false, false);
            snprintf(b, sizeof b, "today's best: %s", fmtSize(dailyBest).c_str()); textC(b, cx, y0 + 220 * u, 3 * u, ink, a, 0, false, false);
            textC("come back tomorrow for a new world", cx, y0 + 260 * u, 2.4f * u, ink, a, 0, false, false);
        } else {
            textC(lastStars ? "HOORAY!" : "TIME'S UP!", cx, y0 + 24 * u, 8 * u, lastStars ? pink : rgb(0x8A6AC8), a, 0.3f, lastStars > 0);
            textC(L->name, cx, y0 + 100 * u, 3 * u, ink, a, 0, false, false);
            for (int k = 0; k < 3; k++) { float t = modeT - 1.8f - k * 0.45f; float sc = k < lastStars ? clampf(t * 4, 0, 1) * (1 + 0.3f * expf(-t * 6) * sinf(t * 25)) : 1;
                star(cx - 100 * u + k * 100 * u, y0 + 180 * u, 38 * u * (k < lastStars ? sc : 1), k < lastStars ? yel : V(0.8f, 0.75f, 0.85f), a); }
            snprintf(b, sizeof b, "your ball: %s", fmtSize(2.0 * r).c_str()); textC(b, cx, y0 + 240 * u, 4 * u, ink, a, 0, false, false);
            snprintf(b, sizeof b, "goal: %s", fmtSize(L->goalD).c_str()); textC(b, cx, y0 + 286 * u, 3 * u, ink, a, 0, false, false);
        }
        snprintf(b, sizeof b, "things rolled up: %s", fmtNum(things).c_str()); textC(b, cx, y0 + 326 * u, 2.4f * u, ink, a, 0, false, false);
        snprintf(b, sizeof b, "new to the thingopedia: %d     best combo: %d", newFound, bestCombo); textC(b, cx, y0 + 354 * u, 2.4f * u, ink, a, 0, false, false);
        snprintf(b, sizeof b, "golden things: %d     goose balls rolled up: %d", goldens, rv.eaten); textC(b, cx, y0 + 382 * u, 2.4f * u, ink, a, 0, false, false);
        (void)cheer;
        if (modeT > 2.6f && fmodf(time, 1.0f) < 0.7f) textC("press enter", cx, y1 - 50 * u, 4 * u, pink, a, 0.2f);
    }
    void pauseScreen() {
        quad(0, 0, (float)W, (float)H, V(0.2f, 0.1f, 0.35f), 0.6f);
        textC("PAUSED", W * 0.5f, H * 0.06f, 9 * u, V(1, 1, 1), 1, 0.4f, true);
        int nf = 0; for (u8 b : found) nf += b;
        char b[128]; snprintf(b, sizeof b, "THINGOPEDIA  %d / %d     GOLDEN THINGS %d     BEST COMBO %d", nf, (int)g_types.size(), goldens, bestCombo);
        textC(b, W * 0.5f, H * 0.06f + 76 * u, 2.6f * u, rgb(0xFFE14D));
        // thousands of things: show how far along each kind and each place is, plus the newest finds
        int tf[8] = {}, tt[8] = {}, pf[16] = {}, pt[16] = {};
        for (size_t i = 0; i < g_types.size(); i++) { const ObjType& T = g_types[i]; bool fd = found[i] != 0;
            for (int b = 0; b < 8; b++) if (T.tags & (1 << b)) { tt[b]++; tf[b] += fd; }
            for (int b = 0; b < 15; b++) if (T.th & (1u << b)) { pt[b]++; pf[b] += fd; } }
        float y0 = H * 0.06f + 112 * u, lh = 26 * u, cx0 = W * 0.06f, cx1 = W * 0.37f, cx2 = W * 0.66f; vec3 white = V(1, 1, 1), yel = rgb(0xFFE14D);
        text("BY KIND", cx0, y0, 3 * u, yel);
        for (int b = 0; b < 8; b++) { char s[64]; snprintf(s, sizeof s, "%-17s %4d/%d", TAGNAME[b], tf[b], tt[b]); float y = y0 + 34 * u + b * lh; text(s, cx0, y, 2.2f * u, white, 1);
            rrect(cx0, y + 17 * u, cx0 + 260 * u, y + 21 * u, 2 * u, V(0.3f, 0.2f, 0.4f), 0.8f); rrect(cx0, y + 17 * u, cx0 + 260 * u * (tt[b] ? tf[b] / (float)tt[b] : 0) + 2 * u, y + 21 * u, 2 * u, rgb(PALETTE[b % NPAL]), 1); }
        text("BY PLACE", cx1, y0, 3 * u, yel);
        for (int b = 0; b < 15; b++) { char s[80]; snprintf(s, sizeof s, "%-24s %4d/%d", unlocked(b) || stars[b] ? levels()[b].name : "? ? ?", pf[b], pt[b]); text(s, cx1, y0 + 34 * u + b * lh * 0.82f, 1.9f * u, unlocked(b) ? white : V(0.7f, 0.6f, 0.8f), 1); }
        text("NEWEST FINDS", cx2, y0, 3 * u, yel);
        for (int k = 0; k < (int)recent.size() && k < 18; k++) { int id = recent[recent.size() - 1 - k]; text(g_types[id].name, cx2, y0 + 34 * u + k * lh * 0.82f, 2.0f * u, rgb(PALETTE[id % NPAL]), 1 - k * 0.03f); }
        textC(level >= 0 ? "esc: keep rolling     q: give up (back to level select)     m: music" : "esc: keep rolling     q: back to title     m: music", W * 0.5f, H * 0.93f, 3.0f * u, V(1, 1, 1));
    }
    static double clamp01(double x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
};
#include "layouts.h"
#include "specials.h"
