// physics.h - a hole is a grid of 1 m tiles (turf, sand, ice, water, boost pads, blocks, chasms) with a height per
// corner, so ramps and kickers are just tiles. The ball runs at a fixed 480 steps a second and is fully deterministic:
// the build-time solver and the game run exactly this code, so "every hole can be made at par" is a fact, not a hope.
#pragma once
#include "base.h"

static const float LEVEL = 0.25f;        // one height step in the maps
static const float BALL_R = 0.1f, CUP_R = 0.2f, CUP_D = 0.32f, RAIL_H = 0.2f, GRAV = 9.8f, STEP = 1.0f / 480.0f;
static const float GROUND_Y = -0.75f;    // the lawn / sea / plaza the course stands on
static const float WATER_DROP = 0.12f;   // water surface below its tile level
static const float MAX_PUTT = 10.0f;

enum Surf : u8 { SU_VOID, SU_CHASM, SU_TURF, SU_TEE, SU_CUP, SU_SAND, SU_ICE, SU_WATER, SU_BLOCK, SU_TALL, SU_BOOST };
static inline bool isFloor(int s) { return s >= SU_TURF; }
static inline bool isSolidFloor(int s) { return s >= SU_TURF && s != SU_WATER; }

struct Tile { u8 s, ramp, boost; i8 lvl; float h[4]; };   // h: corner heights NW NE SE SW; ramp 0 none, 1 N, 2 E, 3 S, 4 W (the side it rises towards)
struct Seg { float ax, az, bx, bz, ta, tb; u8 kind; u8 step; float nx, nz, fa0, fa1, fb0, fb1; };    // kind 0 rail, 1 step / wall
// step: a seam between two floors. n points into floor A; fa0/fa1 and fb0/fb1 are the floor heights on the A and B sides at the
// segment's two ends. A ball on the higher side is never stopped by it: it rolls (or flies) off the edge.
enum ObjT : u8 { O_BUMPER, O_POST, O_SPINNER, O_WINDMILL, O_SLIDER, O_TELE, O_CAT };
struct Obj { u8 t; float x, z, x1, z1, r, len, speed, phase, hx, hz, period, base, top; int face; float flash; };
struct Deco { int kind; float x, z, yaw, s; };

enum EvT : u8 { E_WALL, E_BUMP, E_LAND, E_SPLASH, E_OOB, E_CUP, E_RIM, E_TELE, E_BOOST, E_SAND, E_HIT, E_BALL, E_CAT, E_SWAT };
struct Ev { u8 t; float x, y, z, k; };

struct Ball {
    float x, y, z, vx, vy, vz;   // y is the bottom of the ball
    bool air, moving, wasCup; float restT, moveT, teleCd; int result;   // result 0 playing, 1 holed, 2 water, 3 out of bounds
};

static const float BOOST_DX[10] = { 0, -.7071f, 0, .7071f, -1, 0, 1, -.7071f, 0, .7071f };
static const float BOOST_DZ[10] = { 0, .7071f, 1, .7071f, 0, 0, 0, -.7071f, -1, -.7071f };

struct Hole {
    int W = 0, H = 0; std::vector<Tile> t; std::vector<Seg> segs; std::vector<std::vector<int>> cell; std::vector<Obj> obj; std::vector<Deco> deco;
    float teeX = 0, teeZ = 0, cupX = 0, cupZ = 0, cupY = 0; int cupI = -1, cupJ = -1; float minY = 0, maxY = 0;
    std::vector<Ev>* ev = 0;
    Tile voidT;

    const Tile& at(int i, int j) const { return (i < 0 || j < 0 || i >= W || j >= H) ? voidT : t[j * W + i]; }
    Tile& atm(int i, int j) { return t[j * W + i]; }
    static float tileH(const Tile& T, float fx, float fz) { return lerpf(lerpf(T.h[0], T.h[1], fx), lerpf(T.h[3], T.h[2], fx), fz); }
    static void tileGrad(const Tile& T, float fx, float fz, float& gx, float& gz) { gx = lerpf(T.h[1] - T.h[0], T.h[2] - T.h[3], fz); gz = lerpf(T.h[3] - T.h[0], T.h[2] - T.h[1], fx); }
    float waterY(const Tile& T) const { return T.lvl * LEVEL - WATER_DROP; }
    // the height under a point (the cup is a real hole the ball can drop into or skip across)
    float floorH(float x, float z) const {
        int i = (int)floorf(x), j = (int)floorf(z); const Tile& T = at(i, j); if (!isFloor(T.s)) return GROUND_Y;
        if (T.s == SU_CUP) { float dx = x - cupX, dz = z - cupZ; if (dx * dx + dz * dz < CUP_R * CUP_R) return cupY - CUP_D; }
        return tileH(T, x - i, z - j);
    }
    float surfaceH(float x, float z) const {   // floor height ignoring the cup and showing water at its surface (for the camera and markers)
        int i = (int)floorf(x), j = (int)floorf(z); const Tile& T = at(i, j); if (!isFloor(T.s)) return GROUND_Y; if (T.s == SU_WATER) return waterY(T); return tileH(T, x - i, z - j);
    }
    void emit(u8 type, const Ball& b, float k) { if (ev && ev->size() < 256) { Ev e = { type, b.x, b.y, b.z, k }; ev->push_back(e); } }

    // ---------------------------------------------------------------- building a hole from its maps
    // tiles: . void (railed edge)  _ chasm (open edge, fall = out of bounds)  o turf  T tee  H cup  s sand  i ice  w water
    //        x block (0.5 m)  X tall block (1 m)  1-9 boost pad pushing that way on a numeric keypad (8 north, 6 east ...)
    // heights: 0-9 level (x 0.25 m), . = 0, ^ > v < ramp rising north / east / south / west (a run of ramps shares the climb)
    static std::vector<std::string> lines(const char* s) {
        std::vector<std::string> out; std::string cur; for (const char* p = s; ; p++) { if (*p == '\n' || !*p) { while (!cur.empty() && (cur.back() == '\r' || cur.back() == ' ')) cur.pop_back(); if (!cur.empty()) out.push_back(cur); cur.clear(); if (!*p) break; } else cur += *p; } return out;
    }
    void load(const char* tiles, const char* heights, const char* feats) {
        std::vector<std::string> T = lines(tiles), Hh = lines(heights ? heights : "");
        H = (int)T.size(); W = 0; for (auto& l : T) W = tmax(W, (int)l.size());
        memset(&voidT, 0, sizeof voidT); voidT.s = SU_VOID; for (int k = 0; k < 4; k++) voidT.h[k] = GROUND_Y;
        t.assign(W * H, voidT); cupI = -1;
        auto hc = [&](int i, int j) -> char { if (j < 0 || j >= (int)Hh.size() || i < 0 || i >= (int)Hh[j].size()) return '.'; return Hh[j][i]; };
        auto digit = [&](int i, int j) -> int { char c = hc(i, j); return (c >= '0' && c <= '9') ? c - '0' : (c == '.' || c == ' ') ? 0 : -1; };
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            char c = i < (int)T[j].size() ? T[j][i] : '.'; Tile& q = atm(i, j); q.boost = 0; q.ramp = 0; q.lvl = 0;
            switch (c) {
            case '_': q.s = SU_CHASM; break; case 'o': q.s = SU_TURF; break; case 'T': q.s = SU_TEE; break; case 'H': q.s = SU_CUP; break;
            case 's': q.s = SU_SAND; break; case 'i': q.s = SU_ICE; break; case 'w': q.s = SU_WATER; break; case 'x': q.s = SU_BLOCK; break; case 'X': q.s = SU_TALL; break;
            default: if (c >= '1' && c <= '9' && c != '5') { q.s = SU_BOOST; q.boost = (u8)(c - '0'); } else q.s = SU_VOID; break;
            }
            char hcj = hc(i, j); q.ramp = hcj == '^' ? 1 : hcj == '>' ? 2 : hcj == 'v' ? 3 : hcj == '<' ? 4 : 0; int d = digit(i, j); q.lvl = (i8)(d < 0 ? 0 : d);
        }
        static const int DI[5] = { 0, 0, 1, 0, -1 }, DJ[5] = { 0, -1, 0, 1, 0 };
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            Tile& q = atm(i, j); float b = q.lvl * LEVEL;
            if (q.ramp && isFloor(q.s)) {
                int r = q.ramp, n = 1, k = 0; int ii = i, jj = j;
                while (true) { ii -= DI[r]; jj -= DJ[r]; if (hc(ii, jj) == hc(i, j) && isFloor(at(ii, jj).s)) { k++; n++; } else break; }   // tiles of the run below this one
                int lo = digit(ii, jj); if (lo < 0) lo = 0;
                ii = i; jj = j; while (true) { ii += DI[r]; jj += DJ[r]; if (hc(ii, jj) == hc(i, j) && isFloor(at(ii, jj).s)) n++; else break; }
                int hiD = digit(ii, jj); const Tile& hn = at(ii, jj); float hi;
                if (isSolidFloor(hn.s) && hiD >= 0) hi = hiD * LEVEL; else if (hiD > lo) hi = hiD * LEVEL; else hi = (lo + 2) * LEVEL;
                float a = lerpf(lo * LEVEL, hi, (float)k / n), c2 = lerpf(lo * LEVEL, hi, (float)(k + 1) / n);
                // corners NW NE SE SW
                if (r == 1) { q.h[0] = q.h[1] = c2; q.h[2] = q.h[3] = a; }
                if (r == 3) { q.h[0] = q.h[1] = a; q.h[2] = q.h[3] = c2; }
                if (r == 2) { q.h[1] = q.h[2] = c2; q.h[0] = q.h[3] = a; }
                if (r == 4) { q.h[0] = q.h[3] = c2; q.h[1] = q.h[2] = a; }
            } else {
                float y = b; if (q.s == SU_BLOCK) y = b + 0.5f; else if (q.s == SU_TALL) y = b + 1.0f; else if (q.s == SU_WATER) y = b - WATER_DROP - 0.4f; else if (!isFloor(q.s)) y = GROUND_Y;
                for (int k = 0; k < 4; k++) q.h[k] = y;
            }
            if (q.s == SU_TEE) { teeX = i + .5f; teeZ = j + .5f; }
            if (q.s == SU_CUP) { cupX = i + .5f; cupZ = j + .5f; cupI = i; cupJ = j; }
        }
        if (cupI >= 0) { const Tile& c = at(cupI, cupJ); cupY = tileH(c, .5f, .5f); }
        minY = 1e9f; maxY = -1e9f; for (auto& q : t) if (isFloor(q.s)) for (int k = 0; k < 4; k++) { minY = tmin(minY, q.h[k]); maxY = tmax(maxY, q.h[k]); }
        buildSegs(); parseFeats(feats ? feats : "");
    }
    void edgeH(const Tile& q, int dir, float& a, float& b) const {   // a tile's height along one edge, from the lower x / z end
        float o = q.s == SU_WATER ? (q.lvl * LEVEL - WATER_DROP) : 0;
        if (q.s == SU_WATER) { a = b = o; return; }
        if (dir == 1) { a = q.h[0]; b = q.h[1]; } if (dir == 3) { a = q.h[3]; b = q.h[2]; } if (dir == 4) { a = q.h[0]; b = q.h[3]; } if (dir == 2) { a = q.h[1]; b = q.h[2]; }
    }
    void buildSegs() {
        segs.clear();
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            const Tile& A = at(i, j); if (!isFloor(A.s)) continue;
            for (int dir = 1; dir <= 4; dir++) {
                int ni = i + (dir == 2) - (dir == 4), nj = j + (dir == 3) - (dir == 1); const Tile& B = at(ni, nj);
                float ax, az, bx, bz; if (dir == 1) { ax = (float)i; az = (float)j; bx = i + 1.f; bz = (float)j; } else if (dir == 3) { ax = (float)i; az = j + 1.f; bx = i + 1.f; bz = j + 1.f; }
                else if (dir == 4) { ax = (float)i; az = (float)j; bx = (float)i; bz = j + 1.f; } else { ax = i + 1.f; az = (float)j; bx = i + 1.f; bz = j + 1.f; }
                float ha, hb; edgeH(A, dir, ha, hb);
                if (B.s == SU_VOID) { Seg s = {}; s.ax = ax; s.az = az; s.bx = bx; s.bz = bz; s.ta = ha + RAIL_H; s.tb = hb + RAIL_H; if (A.s == SU_TALL || A.s == SU_BLOCK) s.kind = 1; segs.push_back(s); continue; }
                if (B.s == SU_CHASM) continue;                if (dir == 1 || dir == 4) continue;   // shared floor edges once, from the west / north tile
                int od = dir == 2 ? 4 : 1; float ga, gb; edgeH(B, od, ga, gb);
                if (A.s == SU_WATER) { ha = hb = A.h[0]; } if (B.s == SU_WATER) { ga = gb = B.h[0]; }
                if (fabsf(ha - ga) < 0.02f && fabsf(hb - gb) < 0.02f) continue;
                Seg s = {}; s.ax = ax; s.az = az; s.bx = bx; s.bz = bz; s.ta = tmax(ha, ga); s.tb = tmax(hb, gb); s.kind = 1; s.step = 1;
                s.nx = dir == 2 ? -1.f : 0.f; s.nz = dir == 3 ? -1.f : 0.f; s.fa0 = ha; s.fa1 = hb; s.fb0 = ga; s.fb1 = gb; segs.push_back(s);
            }
        }
        cell.assign(W * H, std::vector<int>());
        for (int k = 0; k < (int)segs.size(); k++) { const Seg& s = segs[k];
            int i0 = (int)floorf(tmin(s.ax, s.bx) - 0.6f), i1 = (int)floorf(tmax(s.ax, s.bx) + 0.6f), j0 = (int)floorf(tmin(s.az, s.bz) - 0.6f), j1 = (int)floorf(tmax(s.az, s.bz) + 0.6f);
            for (int j = tmax(j0, 0); j <= tmin(j1, H - 1); j++) for (int i = tmax(i0, 0); i <= tmin(i1, W - 1); i++) cell[j * W + i].push_back(k); }
    }
    void parseFeats(const char* f) {
        obj.clear(); deco.clear(); const char* p = f;
        while (*p) {
            while (*p == ' ' || *p == ';' || *p == '\n' || *p == '\r' || *p == '\t') p++; if (!*p) break;
            char c = *p++; float a[10] = { 0 }; int n = 0; char face = 'S';
            while (*p && *p != ';' && *p != '\n') { while (*p == ' ' || *p == '\t') p++; if (!*p || *p == ';' || *p == '\n') break;
                if ((*p >= 'A' && *p <= 'Z')) { face = *p++; continue; } char* e; float v = strtof(p, &e); if (e == p) { p++; continue; } if (n < 10) a[n++] = v; p = e; }
            Obj o; memset(&o, 0, sizeof o);
            switch (c) {
            case 'b': o.t = O_BUMPER; o.x = a[0]; o.z = a[1]; o.r = n > 2 ? a[2] : 0.28f; break;
            case 'p': o.t = O_POST; o.x = a[0]; o.z = a[1]; o.r = n > 2 ? a[2] : 0.18f; break;
            case 'r': o.t = O_SPINNER; o.x = a[0]; o.z = a[1]; o.len = a[2]; o.speed = a[3]; o.phase = a[4]; break;
            case 'm': o.t = O_WINDMILL; o.x = a[0]; o.z = a[1]; o.speed = n > 2 ? a[2] : 1.5f; o.face = face == 'N' ? 1 : face == 'E' ? 2 : face == 'W' ? 4 : 3; break;
            case 'l': o.t = O_SLIDER; o.x = a[0]; o.z = a[1]; o.x1 = a[2]; o.z1 = a[3]; o.hx = a[4]; o.hz = a[5]; o.period = a[6]; o.phase = a[7]; break;
            case 'c': o.t = O_CAT; o.x = a[0]; o.z = a[1]; o.x1 = a[2]; o.z1 = a[3]; o.period = n > 4 ? a[4] : 16; o.phase = a[5]; break;
            case 't': o.t = O_TELE; o.x = a[0]; o.z = a[1]; o.x1 = a[2]; o.z1 = a[3]; o.phase = a[4] * PI / 180; break;
            case 'k': case 'g': case 'f': case 'u': case 'q': { Deco d = { c, a[0], a[1], a[2] * PI / 180, n > 3 ? a[3] : 1.0f }; deco.push_back(d); continue; }
            default: continue;
            }
            o.base = tileH(at((int)floorf(o.x), (int)floorf(o.z)), o.x - floorf(o.x), o.z - floorf(o.z)); if (!isFloor(at((int)floorf(o.x), (int)floorf(o.z)).s)) o.base = 0;
            o.top = o.base + (o.t == O_BUMPER ? 0.3f : o.t == O_POST ? 0.6f : o.t == O_SLIDER ? 0.4f : o.t == O_CAT ? 0.45f : 0.35f);
            obj.push_back(o);
        }
    }

    // ---------------------------------------------------------------- moving parts at time t
    void sliderAt(const Obj& o, float t, float& cx, float& cz, float& vx, float& vz) const {
        float w = 2 * PI / o.period, a = w * t + o.phase * 2 * PI, s = 0.5f - 0.5f * cosf(a), ds = 0.5f * sinf(a) * w;
        cx = lerpf(o.x, o.x1, s); cz = lerpf(o.z, o.z1, s); vx = (o.x1 - o.x) * ds; vz = (o.z1 - o.z) * ds;
    }
    // Claudette on patrol: she strolls from (x z) to (x1 z1), naps there, strolls back and naps again, all as a function of
    // the clock, so the solver and the game agree on where she is. Walking she is a soft furry post; napping she is a bit
    // bigger, and she swats any ball that comes to rest (or crawls) within reach of her paws.
    static constexpr float CAT_R = 0.2f, CAT_NAP_R = 0.26f, CAT_REACH = 0.58f;
    void catAt(const Obj& o, float t, float& cx, float& cz, float& vx, float& vz, bool& napping, float& heading) const {
        float c = t / o.period + o.phase, u = c - floorf(c), s, ds = 0;
        if (u < .35f) { float k = u / .35f; s = k * k * (3 - 2 * k); ds = 6 * k * (1 - k) / .35f; }
        else if (u < .5f) s = 1;
        else if (u < .85f) { float k = (u - .5f) / .35f; s = 1 - k * k * (3 - 2 * k); ds = -6 * k * (1 - k) / .35f; }
        else s = 0;
        cx = lerpf(o.x, o.x1, s); cz = lerpf(o.z, o.z1, s); vx = (o.x1 - o.x) * ds / o.period; vz = (o.z1 - o.z) * ds / o.period;
        napping = (u >= .35f && u < .5f) || u >= .85f; heading = yawOf(V(o.x1 - o.x, 0, o.z1 - o.z)) + (u >= .35f && u < .85f ? PI : 0);
    }
    float spinAngle(const Obj& o, float t) const { return o.phase + o.speed * t; }
    void faceDir(int face, float& fx, float& fz) const { fx = face == 2 ? 1.f : face == 4 ? -1.f : 0.f; fz = face == 3 ? 1.f : face == 1 ? -1.f : 0.f; }
    static const int BLADES = 4; static constexpr float HUB = 1.25f, BLADE_W = 0.34f;
    // where windmill blade k cuts the plane at ball height: returns false if it doesn't reach down that far
    bool bladeCut(const Obj& o, int k, float t, float yb, float& d, float& dd, float& halfw) const {
        float psi = wrapAngle(o.speed * t + k * (2 * PI / BLADES)); float h = HUB - (yb - o.base) - BALL_R; if (h <= 0) return false;
        float c = cosf(psi); if (c < 0.2f || 1.25f * c < h) return false;
        float tn = tanf(psi); d = h * tn; dd = h * (1 + tn * tn) * o.speed; halfw = 0.5f * BLADE_W / c; return true;
    }

    // ---------------------------------------------------------------- collisions
    static void respond(Ball& b, float nx, float nz, float ux, float uz, float e, float fr) {
        float rx = b.vx - ux, rz = b.vz - uz, vn = rx * nx + rz * nz; if (vn >= 0) return;
        float tx = rx - vn * nx, tz = rz - vn * nz; rx = tx * fr - vn * e * nx; rz = tz * fr - vn * e * nz; b.vx = rx + ux; b.vz = rz + uz;
    }
    bool capsule(Ball& b, float ax, float az, float bx, float bz, float th, float ux, float uz, float e, float px, float pz) {
        float ex = bx - ax, ez = bz - az, L2 = ex * ex + ez * ez; float u = L2 > 1e-9f ? clampf(((b.x - ax) * ex + (b.z - az) * ez) / L2, 0, 1) : 0;
        float qx = ax + ex * u, qz = az + ez * u, dx = b.x - qx, dz = b.z - qz, d2 = dx * dx + dz * dz, R = BALL_R + th; if (d2 >= R * R) return false;
        float d = sqrtf(d2), nx, nz; if (d > 1e-6f) { nx = dx / d; nz = dz / d; } else { float l = sqrtf(L2) + 1e-9f; nx = -ez / l; nz = ex / l; if ((px - qx) * nx + (pz - qz) * nz < 0) { nx = -nx; nz = -nz; } }
        b.x = qx + nx * R; b.z = qz + nz * R; float vn = (b.vx - ux) * nx + (b.vz - uz) * nz; respond(b, nx, nz, ux, uz, e, 0.97f);
        if (vn < -0.3f) emit(E_HIT, b, -vn); return true;
    }
    bool objects(Ball& b, float t, float px, float pz) {
        bool hit = false;
        for (auto& o : obj) {
            if (b.y > o.top - 0.03f) continue;
            if (o.t == O_BUMPER || o.t == O_POST) {
                float dx = b.x - o.x, dz = b.z - o.z, d2 = dx * dx + dz * dz, R = BALL_R + o.r; if (d2 >= R * R) continue;
                float d = sqrtf(d2); float nx = d > 1e-6f ? dx / d : 1, nz = d > 1e-6f ? dz / d : 0; b.x = o.x + nx * R; b.z = o.z + nz * R;
                float vn = b.vx * nx + b.vz * nz; hit = true;
                if (o.t == O_BUMPER) { if (vn < 0) { b.vx -= vn * nx; b.vz -= vn * nz; } float out = tmax(-vn * 1.1f, 3.2f); b.vx += nx * out; b.vz += nz * out; o.flash = 1; emit(E_BUMP, b, out); }
                else { respond(b, nx, nz, 0, 0, 0.55f, 0.95f); if (vn < -0.3f) emit(E_WALL, b, -vn); }
            } else if (o.t == O_SPINNER) {
                float a = spinAngle(o, t), cx = cosf(a) * o.len, sz = sinf(a) * o.len;
                // the closest point decides the velocity of the bar there
                float ex = 2 * cx, ez = 2 * sz, ax = o.x - cx, az = o.z - sz, L2 = ex * ex + ez * ez, u = clampf(((b.x - ax) * ex + (b.z - az) * ez) / L2, 0, 1), qx = ax + ex * u, qz = az + ez * u;
                float ux = -o.speed * (qz - o.z), uz = o.speed * (qx - o.x);
                if (capsule(b, ax, az, o.x + cx, o.z + sz, 0.07f, ux, uz, 0.6f, px, pz)) hit = true;
                float dx = b.x - o.x, dz = b.z - o.z, d2 = dx * dx + dz * dz, R = BALL_R + 0.13f; if (d2 < R * R) { float d = sqrtf(d2) + 1e-6f; b.x = o.x + dx / d * R; b.z = o.z + dz / d * R; respond(b, dx / d, dz / d, 0, 0, 0.5f, 0.95f); hit = true; }
            } else if (o.t == O_WINDMILL) {
                float fx, fz; faceDir(o.face, fx, fz); float lx = -fz, lz = fx; float mx = o.x + fx * 0.62f, mz = o.z + fz * 0.62f;
                for (int k = 0; k < BLADES; k++) { float d, dd, hw; if (!bladeCut(o, k, t, b.y, d, dd, hw)) continue;
                    float cx = mx + lx * d, cz = mz + lz * d; if (capsule(b, cx - lx * hw, cz - lz * hw, cx + lx * hw, cz + lz * hw, 0.04f, lx * dd, lz * dd, 0.55f, px, pz)) { hit = true; emit(E_HIT, b, 1); } }
            } else if (o.t == O_SLIDER) {
                float cx, cz, ux, uz; sliderAt(o, t, cx, cz, ux, uz);
                float qx = clampf(b.x, cx - o.hx, cx + o.hx), qz = clampf(b.z, cz - o.hz, cz + o.hz), dx = b.x - qx, dz = b.z - qz, d2 = dx * dx + dz * dz;
                if (d2 >= BALL_R * BALL_R) continue; float nx, nz, pen;
                if (d2 > 1e-10f) { float d = sqrtf(d2); nx = dx / d; nz = dz / d; pen = BALL_R - d; }
                else { float ox = o.hx - fabsf(b.x - cx), oz = o.hz - fabsf(b.z - cz); if (ox < oz) { nx = b.x > cx ? 1.f : -1.f; nz = 0; pen = ox + BALL_R; } else { nz = b.z > cz ? 1.f : -1.f; nx = 0; pen = oz + BALL_R; } }
                b.x += nx * pen; b.z += nz * pen; float vn = (b.vx - ux) * nx + (b.vz - uz) * nz; respond(b, nx, nz, ux, uz, 0.5f, 0.96f); if (vn < -0.3f) emit(E_WALL, b, -vn); hit = true;
            } else if (o.t == O_CAT) {
                float cx, cz, ux, uz, hd; bool nap; catAt(o, t, cx, cz, ux, uz, nap, hd);
                float dx = b.x - cx, dz = b.z - cz, d2 = dx * dx + dz * dz;
                if (nap && d2 < CAT_REACH * CAT_REACH && d2 > 1e-8f && b.vx * b.vx + b.vz * b.vz < 1.0f && !b.air) {   // a swipe of the paw
                    float d = sqrtf(d2), nx = dx / d, nz = dz / d, c = t / o.period + o.phase; float a = (hashf((int)floorf(c * 2), 3, 41) - 0.5f) * 1.2f, ca = cosf(a), sa = sinf(a);
                    b.vx = (nx * ca - nz * sa) * 2.4f; b.vz = (nx * sa + nz * ca) * 2.4f; o.flash = 1; hit = true; emit(E_SWAT, b, 1); continue; }
                float R = BALL_R + (nap ? CAT_NAP_R : CAT_R); if (d2 >= R * R) continue;
                float d = sqrtf(d2); float nx = d > 1e-6f ? dx / d : 1, nz = d > 1e-6f ? dz / d : 0; b.x = cx + nx * R; b.z = cz + nz * R;
                float vn = (b.vx - ux) * nx + (b.vz - uz) * nz; respond(b, nx, nz, ux, uz, 0.3f, 0.9f); if (vn < -0.4f) emit(E_CAT, b, -vn); hit = true;
            }
        }
        return hit;
    }
    // two balls touching: an equal-mass knock along the line between their centres (either one may have been resting)
    static bool knock(Ball& a, Ball& b, std::vector<Ev>* ev = 0) {
        if (a.result || b.result || fabsf(a.y - b.y) > BALL_R * 1.5f) return false;
        float dx = b.x - a.x, dz = b.z - a.z, d2 = dx * dx + dz * dz, R = 2 * BALL_R; if (d2 >= R * R) return false;
        float d = sqrtf(d2), nx = d > 1e-6f ? dx / d : 1.f, nz = d > 1e-6f ? dz / d : 0.f;
        float vn = (a.vx - b.vx) * nx + (a.vz - b.vz) * nz; if (vn <= 0) return false;   // already parting
        float pen = (R - d) * 0.5f; a.x -= nx * pen; a.z -= nz * pen; b.x += nx * pen; b.z += nz * pen;
        float j = vn * (1 + 0.9f) * 0.5f; a.vx -= j * nx; a.vz -= j * nz; b.vx += j * nx; b.vz += j * nz;
        for (Ball* q : { &a, &b }) if (!q->moving) { q->moving = true; q->moveT = 0; } a.restT = b.restT = 0;
        if (ev && ev->size() < 256) { Ev e = { E_BALL, (a.x + b.x) * .5f, a.y, (a.z + b.z) * .5f, vn }; ev->push_back(e); }
        return true;
    }
    void collide(Ball& b, float t, float px, float pz) {
        int i = (int)floorf(b.x), j = (int)floorf(b.z);
        if (i >= 0 && j >= 0 && i < W && j < H) for (int k : cell[j * W + i]) {
            const Seg& s = segs[k]; float ex = s.bx - s.ax, ez = s.bz - s.az, L2 = ex * ex + ez * ez, u = clampf(((b.x - s.ax) * ex + (b.z - s.az) * ez) / L2, 0, 1);
            float qx = s.ax + ex * u, qz = s.az + ez * u, dx = b.x - qx, dz = b.z - qz, d2 = dx * dx + dz * dz; if (d2 >= BALL_R * BALL_R) continue;
            float top = lerpf(s.ta, s.tb, u); if (b.y > top - 0.03f) continue;
            if (s.step) {   // a step between floors only stops a ball on its low side: from the high side (the lip of a ramp) the ball goes over the edge
                float side = (px - qx) * s.nx + (pz - qz) * s.nz; if (fabsf(side) < 1e-6f) side = dx * s.nx + dz * s.nz;
                float mine = side >= 0 ? lerpf(s.fa0, s.fa1, u) : lerpf(s.fb0, s.fb1, u); if (mine > top - 0.04f) continue; }
            float d = sqrtf(d2), nx, nz; if (d > 1e-6f) { nx = dx / d; nz = dz / d; } else { float l = sqrtf(L2); nx = -ez / l; nz = ex / l; if ((px - qx) * nx + (pz - qz) * nz < 0) { nx = -nx; nz = -nz; } }
            b.x = qx + nx * BALL_R; b.z = qz + nz * BALL_R; float vn = b.vx * nx + b.vz * nz; respond(b, nx, nz, 0, 0, s.kind == 0 ? 0.72f : 0.55f, 0.97f); if (vn < -0.25f) emit(E_WALL, b, -vn);
        }
        objects(b, t, px, pz);
        // the cup's wall: once the ball has dropped below the rim it can't roll back out
        if (cupI >= 0) { float dx = b.x - cupX, dz = b.z - cupZ, d2 = dx * dx + dz * dz; float lim = CUP_R - BALL_R;
            if (d2 < CUP_R * CUP_R && b.y < cupY - 0.02f && d2 > lim * lim) { float d = sqrtf(d2), nx = dx / d, nz = dz / d; b.x = cupX + nx * lim; b.z = cupZ + nz * lim; float vr = b.vx * nx + b.vz * nz; if (vr > 0) { b.vx -= nx * vr * 1.4f; b.vz -= nz * vr * 1.4f; emit(E_RIM, b, vr); } } }
    }

    struct SurfP { float mu, drag; };
    static SurfP surfP(int s) {
        switch (s) { case SU_SAND: return { 5.0f, 1.8f }; case SU_ICE: return { 0.16f, 0.02f }; case SU_BOOST: return { 0.6f, 0.1f }; case SU_BLOCK: case SU_TALL: return { 3.0f, 0.6f }; default: return { 1.2f, 0.2f }; }
    }

    // ---------------------------------------------------------------- one step of the ball
    void step(Ball& b, float t) {
        if (b.result) return;
        if (!b.moving) { Ball c = b; if (!objects(c, t, b.x, b.z)) return; float s2 = c.vx * c.vx + c.vz * c.vz; b = c; if (s2 < 1e-6f) return; b.moving = true; b.restT = 0; }
        b.moveT += STEP; if (b.teleCd > 0) b.teleCd -= STEP;
        float px = b.x, pz = b.z;
        int i = (int)floorf(b.x), j = (int)floorf(b.z); const Tile& T = at(i, j);
        float gx = 0, gz = 0; if (isFloor(T.s)) tileGrad(T, b.x - i, b.z - j, gx, gz);
        const float K = GRAV * 5.0f / 7.0f; SurfP sp = surfP(T.s);
        if (!b.air) {
            b.vx -= K * gx * STEP; b.vz -= K * gz * STEP;
            if (T.s == SU_BOOST) { float dx = BOOST_DX[T.boost], dz = BOOST_DZ[T.boost], along = b.vx * dx + b.vz * dz;
                if (along < 9.5f) { b.vx += dx * 30 * STEP; b.vz += dz * 30 * STEP; } float lx = b.vx - along * dx, lz = b.vz - along * dz; b.vx -= lx * 4 * STEP; b.vz -= lz * 4 * STEP;
                if (along < 2 && b.moveT > 0.01f && ((int)(b.moveT / STEP)) % 96 == 0) emit(E_BOOST, b, 1); }
            if (cupI >= 0) { float dx = cupX - b.x, dz = cupZ - b.z, d2 = dx * dx + dz * dz; if (d2 < (CUP_R + 0.1f) * (CUP_R + 0.1f) && d2 > 1e-6f) { float d = sqrtf(d2); b.vx += dx / d * 1.0f * STEP; b.vz += dz / d * 1.0f * STEP; } }
            float s = sqrtf(b.vx * b.vx + b.vz * b.vz), dec = (sp.mu + sp.drag * s) * STEP;
            if (s > dec) { b.vx *= (s - dec) / s; b.vz *= (s - dec) / s; } else { b.vx = b.vz = 0; }
        } else b.vy -= GRAV * STEP;
        { float s = sqrtf(b.vx * b.vx + b.vz * b.vz); if (s > 14) { b.vx *= 14 / s; b.vz *= 14 / s; } }
        b.x += b.vx * STEP; b.z += b.vz * STEP; if (b.air) b.y += b.vy * STEP;
        collide(b, t, px, pz);
        // the ground under the new spot
        float hn = floorH(b.x, b.z);
        int ni = (int)floorf(b.x), nj = (int)floorf(b.z); const Tile& N = at(ni, nj);
        bool inCup = cupI >= 0 && ((b.x - cupX) * (b.x - cupX) + (b.z - cupZ) * (b.z - cupZ) < CUP_R * CUP_R);
        if (!b.air) {
            float yfree = b.y + (b.vy - GRAV * STEP) * STEP;
            if (hn < b.y - 1e-5f && hn < yfree - 1e-4f) { b.air = true; b.vy -= GRAV * STEP; b.y = yfree; }
            else { b.vy = clampf((hn - b.y) / STEP, -15, 15); b.y = hn; }
        } else if (b.y <= hn) {
            float ngx = 0, ngz = 0; if (isFloor(N.s) && !inCup) tileGrad(N, b.x - ni, b.z - nj, ngx, ngz);
            float vg = ngx * b.vx + ngz * b.vz, vrel = b.vy - vg;
            if (b.wasCup && !inCup && hn - b.y > 0.003f) {   // clipped the far lip: it hops out, slower and knocked off line
                float dep = clampf((hn - b.y) / 0.02f, 0, 1), a = (hashf((int)(b.x * 997), (int)(b.z * 991), 7) - 0.5f) * 0.6f * dep, c = cosf(a), s = sinf(a), k = 1 - 0.35f * dep;
                float vx = (b.vx * c - b.vz * s) * k, vz = (b.vx * s + b.vz * c) * k; b.vx = vx; b.vz = vz; emit(E_RIM, b, dep);
            }
            if (vrel < -1.5f) { b.vy = vg - vrel * 0.35f; b.vx *= 0.9f; b.vz *= 0.9f; emit(E_LAND, b, -vrel); if (N.s == SU_SAND) { b.vy = vg; b.air = false; b.vx *= 0.5f; b.vz *= 0.5f; emit(E_SAND, b, -vrel); } }
            else { b.air = false; b.vy = vg; if (vrel < -0.6f) emit(N.s == SU_SAND ? E_SAND : E_LAND, b, -vrel); }
            b.y = hn;
        }
        b.wasCup = inCup;
        // teleport pads
        if (!b.air && b.teleCd <= 0) for (auto& o : obj) if (o.t == O_TELE) { float dx = b.x - o.x, dz = b.z - o.z; if (dx * dx + dz * dz < 0.3f * 0.3f) {
            float s = tmax(1.5f, sqrtf(b.vx * b.vx + b.vz * b.vz)); emit(E_TELE, b, 0); b.x = o.x1 + dx * 0.8f; b.z = o.z1 + dz * 0.8f; /* where it went in on the pad is where it comes out */ b.y = floorH(b.x, b.z); b.vx = sinf(o.phase) * s; b.vz = -cosf(o.phase) * s; b.vy = 0; b.teleCd = 0.6f; emit(E_TELE, b, 1); break; } }
        // hazards and the cup
        const Tile& U = at((int)floorf(b.x), (int)floorf(b.z));
        if (U.s == SU_WATER && b.y < waterY(U) - 0.01f) { b.result = 2; b.moving = false; emit(E_SPLASH, b, 1); return; }
        if (b.y < GROUND_Y + 0.3f || b.x < -6 || b.z < -6 || b.x > W + 6 || b.z > H + 6) { b.result = 3; b.moving = false; emit(E_OOB, b, 1); return; }
        if (inCup && b.y < cupY - 0.12f) { b.result = 1; b.moving = false; emit(E_CUP, b, 1); return; }
        // coming to rest
        if (!b.air) {
            float s = sqrtf(b.vx * b.vx + b.vz * b.vz); float gx2 = 0, gz2 = 0; if (isFloor(U.s)) tileGrad(U, b.x - floorf(b.x), b.z - floorf(b.z), gx2, gz2);
            float slopeA = K * sqrtf(gx2 * gx2 + gz2 * gz2); SurfP up = surfP(U.s);
            float moved = sqrtf((b.x - px) * (b.x - px) + (b.z - pz) * (b.z - pz)) / STEP;   // wedged against a wall on a slope: going nowhere
            bool still = s < 0.05f && slopeA < up.mu * 0.9f, wedged = moved < 0.02f && s < 0.3f;
            if (((still && U.s != SU_BOOST) || wedged) && !inCup) { b.restT += STEP; if (b.restT > (still ? 0.12f : 0.4f)) { b.moving = false; b.vx = b.vz = b.vy = 0; } } else b.restT = 0;
        }
        if (b.moveT > 40) { b.moving = false; b.vx = b.vz = b.vy = 0; if (b.air || !isFloor(U.s)) { b.result = 3; } }
    }
    void place(Ball& b, float x, float z) const { memset(&b, 0, sizeof b); b.x = x; b.z = z; b.y = floorH(x, z); }
    static float puttSpeed(float p) { p = clampf(p, 0, 1); return tmax(0.25f, MAX_PUTT * powf(p, 1.35f)); }
    static void hit(Ball& b, float yaw, float speed) { b.vx = sinf(yaw) * speed; b.vz = -cosf(yaw) * speed; b.vy = 0; b.moving = true; b.restT = 0; b.moveT = 0; b.result = 0; }
};
