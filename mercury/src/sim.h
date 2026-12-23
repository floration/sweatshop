// sim.h - the mercury and the board. Everything happens in the board's own space: tilting the board turns gravity instead.
// Liquid is a particle fluid (double density relaxation, which gives surface tension for free) with a gentle pull toward each
// blob's middle. Ice is the same particles held in shape by shape matching. Blobs are connected groups, found every step.
#pragma once
#include "levels.h"
#undef E_FAIL   // windows.h has its own

enum TileType { T_VOID, T_FLOOR, T_WALL, T_POST, T_GRATE, T_COMB, T_DYE, T_WASH, T_COLD, T_HEAT, T_PAD, T_DOOR, T_GATE, T_BELT, T_GOAL, T_RAMP, T_PORTAL, T_MAGNET, T_CRUMBLE, T_SPRING };
enum EvType { E_SPLIT, E_JOIN, E_MIX, E_DYE, E_WASH, E_FREEZE, E_THAW, E_DOOR, E_PAD, E_GOAL, E_LOST, E_WIN, E_FAIL, E_TICK, E_WARP, E_CRUMBLE, E_SPRING, E_LAND };
struct Tile { u8 type, mask, id, dir; float base, h, gx, gz, st; int goal; };
struct Particle { vec3 p, q, v, col, tint; int mask, grp, comp, state, basin; float delay, cap, boost; bool touch, wet; };   // state: 0 gone, 1 live, 2 taken by a goal
struct Comp { vec3 c, v; int n, mask, grp; bool solid; };
struct Ice { std::vector<int> id; std::vector<vec3> rest; float q[4]; };
struct Goal { int mask; vec3 c; float cx, cz; int have, need, tiles; float t; bool done; };
struct Portal { int pair, twin, tiles; float cx, cz, h, hold; bool armed; };   // a blob that is mostly over one comes out of its twin
struct Magnet { float x, z, h; bool push; };
struct Event { int type; vec3 p; int a; };

static inline vec3 maskColor(int m) {   // linear light
    static const vec3 C[8] = { {.90f,.92f,.95f}, {1,.05f,.035f}, {.05f,.85f,.13f}, {1,.62f,.02f}, {.035f,.18f,1}, {1,.06f,.62f}, {.03f,.80f,.95f}, {1,1,1} }; return C[m & 7];
}
static inline const char* maskName(int m) { static const char* N[8] = { "silver", "red", "green", "yellow", "blue", "magenta", "cyan", "white" }; return N[m & 7]; }

struct Sim {
    static constexpr float SP = 0.16f, HR = 0.32f, R = 0.08f, STEP = 0.32f, WALL = 0.6f, GRAV = 15.0f, MAXTILT = 0.31f, DT = 1.0f / 120, BEAT = 2.0f, MAGR = 2.4f, CRUMB = 1.6f;   // BEAT: how long a shutter stays open, then shut. CRUMB: seconds from first touch to falling
    static const int GX = 68, GY = 28, GZ = 68;
    const LevelDef* def = 0; int W = 0, D = 0; std::vector<Tile> t; std::vector<Particle> p; std::vector<Comp> comps; std::vector<Ice> ice; std::vector<Goal> goals; std::vector<Event> ev;
    vec3 start = {}; float tx = 0, tz = 0, wantX = 0, wantZ = 0, time = 0, roll = 0; int total = 0, live = 0, lost = 0, taken = 0, bigN = 1; float doorT[5] = {}, clk = 0; bool shutters = false, hasSpring = false; std::vector<Portal> ports; std::vector<Magnet> mags; bool latch = false, won = false, failed = false; float endT = 0, joinQuiet = 0;
    float fallV = 0; vec3 fallP = {};   // the fastest falling blob last step, to notice a landing
    std::vector<int> head, nxt; struct Pair { int a, b; float d; vec3 n; }; std::vector<Pair> pairs; std::vector<float> rho, rhoN;

    Tile& at(int x, int z) { return t[(size_t)z * W + x]; }
    bool in(int x, int z) const { return x >= 0 && z >= 0 && x < W && z < D; }
    float shutLeft(int id) const { float ph = fmodf(clk, BEAT * 2); return id == 3 ? BEAT - ph : ph >= BEAT ? BEAT * 2 - ph : -1; }   // seconds this shutter (3 or 4) stays open; below 0 it is shut
    mat3 rot() const { return rotX(tz * MAXTILT) * rotZ(-tx * MAXTILT); }

    void load(const LevelDef& d, int count = 0) {
        def = &d; D = (int)d.map.size(); W = 0; for (auto s : d.map) W = tmax(W, (int)strlen(s)); t.assign((size_t)W * D, Tile()); goals.clear(); comps.clear(); ice.clear(); ev.clear(); p.clear(); tx = tz = wantX = wantZ = time = roll = endT = joinQuiet = 0; memset(doorT, 0, sizeof doorT); doorT[3] = 1; clk = 0; shutters = hasSpring = false; ports.clear(); mags.clear(); latch = won = failed = false; lost = taken = 0; bigN = 1; fallV = 0;
        for (int z = 0; z < D; z++) for (int x = 0; x < W; x++) {
            Tile& c = at(x, z); memset(&c, 0, sizeof c); c.goal = -1; int row = (int)strlen(d.map[z]); char k = x < row ? d.map[z][x] : ' '; int hd = z < (int)d.hgt.size() && x < (int)strlen(d.hgt[z]) ? d.hgt[z][x] - '0' : 0; c.base = hd * STEP; c.type = T_FLOOR;
            switch (k) {
            case ' ': c.type = T_VOID; break; case '#': c.type = T_WALL; break; case '.': break; case 'S': start = V(x + 0.5f, c.base, z + 0.5f); break; case '^': c.type = T_POST; break;
            case 'r': c.type = T_DYE; c.mask = 1; break; case 'g': c.type = T_DYE; c.mask = 2; break; case 'b': c.type = T_DYE; c.mask = 4; break; case 'w': c.type = T_WASH; break; case 'f': c.type = T_COLD; break; case 'h': c.type = T_HEAT; break; case 'x': c.type = T_GRATE; break; case 'm': c.type = T_COMB; break;
            case 'a': c.type = T_PAD; c.id = 0; break; case 'c': c.type = T_PAD; c.id = 1; break; case 'k': c.type = T_PAD; c.id = 2; break; case 'A': c.type = T_DOOR; c.id = 0; break; case 'C': c.type = T_DOOR; c.id = 1; break; case 'K': c.type = T_DOOR; c.id = 2; break;
            case 'R': c.type = T_GATE; c.mask = 1; break; case 'G': c.type = T_GATE; c.mask = 2; break; case 'B': c.type = T_GATE; c.mask = 4; break; case 'Y': c.type = T_GATE; c.mask = 3; break; case 'P': c.type = T_GATE; c.mask = 5; break; case 'T': c.type = T_GATE; c.mask = 6; break; case 'W': c.type = T_GATE; c.mask = 7; break;
            case 'n': c.type = T_BELT; c.dir = 0; break; case '>': c.type = T_BELT; c.dir = 1; break; case 'v': c.type = T_BELT; c.dir = 2; break; case '<': c.type = T_BELT; c.dir = 3; break;
            case 'u': c.type = T_RAMP; c.gz = -STEP; break; case 'U': c.type = T_RAMP; c.gz = STEP; break; case 'l': c.type = T_RAMP; c.gx = -STEP; break; case 'L': c.type = T_RAMP; c.gx = STEP; break;
            case 'o': c.type = T_PORTAL; c.id = 0; break; case 'q': c.type = T_PORTAL; c.id = 1; break; case 'e': c.type = T_MAGNET; c.dir = 0; break; case 'i': c.type = T_MAGNET; c.dir = 1; break; case 'z': c.type = T_CRUMBLE; break; case 'j': c.type = T_SPRING; break; case 'D': c.type = T_DOOR; c.id = 3; shutters = true; break; case 'F': c.type = T_DOOR; c.id = 4; shutters = true; break;
            default: if (k >= '0' && k <= '7') { c.type = T_GOAL; c.mask = k - '0'; }
            }
            c.h = c.base; if (c.type == T_WALL) c.h += WALL; if (c.type == T_GOAL) c.h -= 0.2f; if (c.type == T_PAD) c.h -= 0.08f; if (c.type == T_RAMP) c.h += STEP * 0.5f; if (c.type == T_DOOR) c.h += WALL;
        }
        for (int z = 0; z < D; z++) for (int x = 0; x < W; x++) { Tile& c = at(x, z); static const int DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 };
            if (c.type == T_POST) { c.dir = 2; const int o[4] = { 2, 0, 1, 3 }; for (int k : o) if (in(x + DX[k], z + DZ[k]) && at(x + DX[k], z + DZ[k]).type == T_WALL) { c.dir = k; break; } }
            if (c.type == T_SPRING) hasSpring = true;
            if (c.type == T_MAGNET) { Magnet m = { x + 0.5f, z + 0.5f, c.h, c.dir == 1 }; mags.push_back(m); }
            if (c.type == T_PORTAL && c.goal < 0) { Portal g = {}; g.pair = c.id; g.twin = -1; g.armed = true; g.h = c.h; std::vector<int> st = { z * W + x }; c.goal = (int)ports.size(); while (!st.empty()) { int i = st.back(); st.pop_back(); int cx = i % W, cz = i / W; g.cx += cx + 0.5f; g.cz += cz + 0.5f; g.tiles++; for (int k = 0; k < 4; k++) { int nx = cx + DX[k], nz = cz + DZ[k]; if (in(nx, nz) && at(nx, nz).type == T_PORTAL && at(nx, nz).goal < 0 && at(nx, nz).id == c.id) { at(nx, nz).goal = c.goal; st.push_back(nz * W + nx); } } } g.cx /= g.tiles; g.cz /= g.tiles; for (size_t i = 0; i < ports.size(); i++) if (ports[i].pair == g.pair) { ports[i].twin = (int)ports.size(); g.twin = (int)i; } ports.push_back(g); }
            if (c.type == T_GOAL && c.goal < 0) { Goal g = {}; g.mask = c.mask; std::vector<int> st = { z * W + x }; c.goal = (int)goals.size(); while (!st.empty()) { int i = st.back(); st.pop_back(); int cx = i % W, cz = i / W; g.cx += cx + 0.5f; g.cz += cz + 0.5f; g.tiles++; for (int k = 0; k < 4; k++) { int nx = cx + DX[k], nz = cz + DZ[k]; if (in(nx, nz) && at(nx, nz).type == T_GOAL && at(nx, nz).goal < 0 && at(nx, nz).mask == c.mask) { at(nx, nz).goal = c.goal; st.push_back(nz * W + nx); } } } g.cx /= g.tiles; g.cz /= g.tiles; g.c = V(g.cx, c.h, g.cz); goals.push_back(g); } }
        // the mercury: a ball of particles on a loose lattice, resting on the floor
        total = count ? count : d.count; for (Goal& g : goals) g.need = (int)(total * d.need); float rad = SP * powf(total * 0.75f / PI, 1 / 3.0f) * 1.02f; std::vector<vec3> c; int k = (int)(rad / SP) + 2; for (int y = -k; y <= k; y++) for (int z = -k; z <= k; z++) for (int x = -k; x <= k; x++) c.push_back(V(x + 0.01f * y, (float)y, z + 0.013f * x) * SP); std::stable_sort(c.begin(), c.end(), [](vec3 a, vec3 b) { return dot(a, a) < dot(b, b); });
        for (int i = 0; i < total; i++) { Particle q = {}; q.p = q.q = start + V(0, rad + R + 0.02f, 0) + c[i]; q.col = q.tint = maskColor(0); q.grp = -1; q.state = 1; q.boost = 1; p.push_back(q); }
        live = total; rho.resize(total); rhoN.resize(total); nxt.resize(total); findComps(true); ev.clear();
    }

    // ---- the board, as each particle sees it
    float doorOpen(const Tile& c) const { return doorT[c.id]; }
    float topFor(const Tile& c, const Particle& a) const {
        switch (c.type) {
        case T_VOID: return -99; case T_WALL: return c.base + 3; case T_GRATE: return a.grp >= 0 ? c.base : -99; case T_COMB: return a.grp >= 0 ? c.base + 3 : c.base; case T_DOOR: return doorT[c.id] > 0.75f ? c.base : c.base + 3; case T_GATE: return a.mask == c.mask ? c.base : c.base + 3;
        } return c.h;
    }
    void collide(Particle& a) {
        vec3& x = a.p; int cx = ifloor(x.x), cz = ifloor(x.z); a.touch = false;
        if (in(cx, cz)) {
            const Tile& c = at(cx, cz); float top = topFor(c, a);
            if (top > c.base + 2) { // inside something solid: leave by the nearest open side
                float best = 9; int bk = -1; float e[4] = { x.z - cz, cx + 1 - x.x, cz + 1 - x.z, x.x - cx }; static const int DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 };
                for (int k = 0; k < 4; k++) { int nx = cx + DX[k], nz = cz + DZ[k]; if (in(nx, nz) && topFor(at(nx, nz), a) > at(nx, nz).base + 2) continue; if (e[k] < best) { best = e[k]; bk = k; } }
                if (bk >= 0) { x.x += DX[bk] * (best + R); x.z += DZ[bk] * (best + R); if (best > 0.12f) { if (DX[bk]) a.q.x = x.x; else a.q.z = x.z; } }   // a door that shuts on the metal moves it aside, it doesn't fire it across the board
            } else if (top > -50) { float g = top + c.gx * (x.x - cx - 0.5f) + c.gz * (x.z - cz - 0.5f); if (x.y < g + R && x.y > g - 0.45f) { x.y = g + R; a.touch = true; } }
        }
        cx = ifloor(x.x); cz = ifloor(x.z);
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
            int nx = cx + dx, nz = cz + dz; if ((!dx && !dz) || !in(nx, nz)) continue; const Tile& c = at(nx, nz); float top = topFor(c, a); if (top < -50) continue;
            float ax = clampf(x.x, (float)nx, nx + 1.0f), az = clampf(x.z, (float)nz, nz + 1.0f), ex = x.x - ax, ez = x.z - az, d2 = ex * ex + ez * ez; if (d2 >= R * R) continue; float g = top + c.gx * (ax - nx - 0.5f) + c.gz * (az - nz - 0.5f);
            if (x.y < g - 0.01f) { if (x.y < c.base - 0.35f) continue; float d = sqrtf(d2); if (d > 1e-5f) { x.x += ex / d * (R - d); x.z += ez / d * (R - d); } }
            else { float ey = x.y - g, l = sqrtf(d2 + ey * ey); if (l < R && l > 1e-5f) { float k = (R - l) / l; x.x += ex * k; x.y += ey * k; x.z += ez * k; a.touch = true; } }
        }
        // the splitter's wedge
        cx = ifloor(x.x); cz = ifloor(x.z); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { int nx = cx + dx, nz = cz + dz; if (!in(nx, nz) || at(nx, nz).type != T_POST) continue; const Tile& c = at(nx, nz); if (x.y < c.base - 0.35f) continue;
            float lx = x.x - nx - 0.5f, lz = x.z - nz - 0.5f, s, l; if (c.dir == 2) { s = lz; l = lx; } else if (c.dir == 0) { s = -lz; l = lx; } else if (c.dir == 1) { s = lx; l = lz; } else { s = -lx; l = lz; }
            if (s < -0.62f || s > 0.52f) continue; float sg = l >= 0 ? 1.0f : -1.0f, d = (fabsf(l) - (s + 0.5f) * 0.5f) / 1.118f; if (d >= R) continue; float m = R - d, pl = sg * m / 1.118f, ps = -0.5f * m / 1.118f; if (c.dir == 2) { x.x += pl; x.z += ps; } else if (c.dir == 0) { x.x += pl; x.z -= ps; } else if (c.dir == 1) { x.z += pl; x.x += ps; } else { x.z += pl; x.x -= ps; } }
    }

    // ---- particle neighbors
    int cell(vec3 a) const { int x = clampi(ifloor((a.x + 1) / HR), 0, GX - 1), y = clampi(ifloor((a.y + 3.2f) / HR), 0, GY - 1), z = clampi(ifloor((a.z + 1) / HR), 0, GZ - 1); return (y * GZ + z) * GX + x; }
    void findPairs() {
        head.assign((size_t)GX * GY * GZ, -1); pairs.clear(); int n = (int)p.size();
        for (int i = 0; i < n; i++) { if (p[i].state != 1) continue; vec3 a = p[i].p; int cx = clampi(ifloor((a.x + 1) / HR), 0, GX - 1), cy = clampi(ifloor((a.y + 3.2f) / HR), 0, GY - 1), cz = clampi(ifloor((a.z + 1) / HR), 0, GZ - 1);
            for (int y = tmax(0, cy - 1); y <= tmin(GY - 1, cy + 1); y++) for (int z = tmax(0, cz - 1); z <= tmin(GZ - 1, cz + 1); z++) for (int x = tmax(0, cx - 1); x <= tmin(GX - 1, cx + 1); x++)
                for (int j = head[(y * GZ + z) * GX + x]; j >= 0; j = nxt[j]) { if (p[i].grp >= 0 && p[i].grp == p[j].grp) continue; vec3 d = p[j].p - a; float l = dot(d, d); if (l >= HR * HR) continue; l = sqrtf(l); Pair q = { i, j, l, l > 1e-5f ? d * (1 / l) : V(0, 1, 0) }; pairs.push_back(q); }
            int c = (cy * GZ + cz) * GX + cx; nxt[i] = head[c]; head[c] = i; }
    }

    // ---- ice
    void freeze(int c) {
        Ice g; g.q[0] = g.q[1] = g.q[2] = 0; g.q[3] = 1; int id = (int)ice.size(); vec3 m = comps[c].c; for (int i = 0; i < (int)p.size(); i++) if (p[i].state == 1 && p[i].comp == c) { g.id.push_back(i); g.rest.push_back(p[i].p - m); p[i].grp = id; }
        ice.push_back(g); Event e = { E_FREEZE, m, comps[c].n }; ev.push_back(e);
    }
    void thaw(int id) { vec3 m = {}; for (int i : ice[id].id) { if (p[i].grp == id) p[i].grp = -1; m += p[i].p; } if (!ice[id].id.empty()) m = m * (1.0f / ice[id].id.size()); Event e = { E_THAW, m, (int)ice[id].id.size() }; ev.push_back(e); ice[id].id.clear(); ice[id].rest.clear(); }
    static vec3 qrot(const float* q, vec3 v) { vec3 u = V(q[0], q[1], q[2]); vec3 c = cross(u, v) * 2.0f; return v + c * q[3] + cross(u, c); }
    void match(Ice& g) {   // rotation by Muller's iterative extraction, warm-started from the last step
        int n = (int)g.id.size(); if (!n) return; vec3 c = {}, r = {}; for (int k = 0; k < n; k++) { c += p[g.id[k]].p; r += g.rest[k]; } c = c * (1.0f / n); r = r * (1.0f / n);
        vec3 a0 = {}, a1 = {}, a2 = {}; for (int k = 0; k < n; k++) { vec3 d = p[g.id[k]].p - c, q = g.rest[k] - r; a0 += d * q.x; a1 += d * q.y; a2 += d * q.z; }
        for (int it = 0; it < 6; it++) { vec3 x = qrot(g.q, V(1, 0, 0)), y = qrot(g.q, V(0, 1, 0)), z = qrot(g.q, V(0, 0, 1)); vec3 w = cross(x, a0) + cross(y, a1) + cross(z, a2); w = w * (1.0f / (fabsf(dot(x, a0) + dot(y, a1) + dot(z, a2)) + 1e-6f)); float an = len(w); if (an < 1e-6f) break; vec3 u = w * (sinf(an * 0.5f) / an); float cw = cosf(an * 0.5f); float* q = g.q; vec3 qv = V(q[0], q[1], q[2]); vec3 nv = u * q[3] + qv * cw + cross(u, qv); float nw = cw * q[3] - dot(u, qv); float l = 1 / sqrtf(dot(nv, nv) + nw * nw); q[0] = nv.x * l; q[1] = nv.y * l; q[2] = nv.z * l; q[3] = nw * l; }
        for (int k = 0; k < n; k++) p[g.id[k]].p = c + qrot(g.q, g.rest[k] - r);
    }

    // ---- blobs
    void findComps(bool first = false) {
        int n = (int)p.size(); std::vector<int> f(n); for (int i = 0; i < n; i++) f[i] = i; auto root = [&](int a) { while (f[a] != a) { f[a] = f[f[a]]; a = f[a]; } return a; };
        if (first) findPairs(); for (const Pair& q : pairs) if (q.d < 0.27f && p[q.a].grp < 0 && p[q.b].grp < 0) f[root(q.a)] = root(q.b); for (const Ice& g : ice) for (size_t k = 1; k < g.id.size(); k++) f[root(g.id[k])] = root(g.id[0]);
        std::vector<int> id(n, -1); comps.clear(); std::vector<int> cnt; int big = 0, was = bigN;
        for (int i = 0; i < n; i++) { if (p[i].state != 1) { p[i].comp = -1; continue; } int r = root(i); if (id[r] < 0) { id[r] = (int)comps.size(); Comp c = {}; c.grp = p[i].grp; c.solid = p[i].grp >= 0; comps.push_back(c); } Comp& c = comps[id[r]]; p[i].comp = id[r]; c.c += p[i].p; c.v += p[i].v; c.n++; }
        cnt.assign(comps.size() * 8, 0); for (int i = 0; i < n; i++) if (p[i].state == 1) cnt[p[i].comp * 8 + p[i].mask]++;
        for (size_t c = 0; c < comps.size(); c++) { Comp& k = comps[c]; k.c = k.c * (1.0f / k.n); k.v = k.v * (1.0f / k.n); if (k.n >= 14) big++; int lim = tmax(8, k.n / 14), m = 0, best = 0, kinds = 0; for (int j = 0; j < 8; j++) { if (cnt[c * 8 + j] >= lim) { m |= j; if (j) kinds++; } if (cnt[c * 8 + j] > cnt[c * 8 + best]) best = j; } if (k.n < 14) m = best; k.mask = m; bool mixed = false; for (int j = 0; j < 8; j++) if (j && j != m && cnt[c * 8 + j] >= lim) mixed = true; if (mixed && kinds > 1) { Event e = { E_MIX, k.c, m }; ev.push_back(e); } }
        for (int i = 0; i < n; i++) if (p[i].state == 1) { int m = comps[p[i].comp].mask; if (p[i].mask != m) { p[i].mask = m; p[i].tint = maskColor(m); p[i].delay = 0.05f; } }
        joinQuiet -= DT; if (!first && joinQuiet <= 0 && big != was) { // report a split or a join, but not flicker
            Event e = { big > was ? E_SPLIT : E_JOIN, V(0, 0, 0), big }; int bi = -1; for (size_t c = 0; c < comps.size(); c++) if (bi < 0 || comps[c].n > comps[bi].n) bi = (int)c; if (bi >= 0) e.p = comps[bi].c; if (big > was || live + taken + lost == total) ev.push_back(e); joinQuiet = 0.25f; bigN = big; } else if (first) bigN = big;
    }
    void dye(int c, int m, vec3 from) { comps[c].mask = m; for (Particle& a : p) if (a.state == 1 && a.comp == c) { a.mask = m; a.tint = maskColor(m); a.delay = len(a.p - from) * 0.16f; } Event e = { m ? E_DYE : E_WASH, from, m }; ev.push_back(e); }

    void step() {
        const float dt = DT; int n = (int)p.size(); clk += dt; time += won || failed ? 0 : dt; if (won || failed) endT += dt;
        float k = 1 - expf(-8 * dt); float l = hypotf(wantX, wantZ); if (l > 1) { wantX /= l; wantZ /= l; } tx += (wantX - tx) * k; tz += (wantZ - tz) * k; vec3 g = tmul(rot(), V(0, -GRAV, 0));
        // forces
        for (Particle& a : p) { if (a.state != 1) continue; vec3 f = a.grp < 0 ? V(g.x, g.y * 0.6f, g.z) : g; const Comp& c = comps[a.comp];
            if (a.grp < 0 && c.n > 1) { vec3 d = c.c - a.p; float r = len(d); if (r > 1e-4f) f += d * (tmin(r * 9.0f, 5.0f) / r); if (c.n < 14) { float bd = 1.3f; int b = -1; for (size_t j = 0; j < comps.size(); j++) if (comps[j].n >= 14 && !comps[j].solid) { float rad = 0.075f * sqrtf((float)comps[j].n); float dd = len(comps[j].c - a.p) - rad; if (dd < bd) { bd = dd; b = (int)j; } } if (b >= 0) f += norm(comps[b].c - a.p) * 5.0f; } }
            if (a.grp < 0) for (const Magnet& m : mags) { float dx = m.x - a.p.x, dz = m.z - a.p.z, r = sqrtf(dx * dx + dz * dz); if (r > MAGR || r < 1e-3f || fabsf(a.p.y - m.h) > 1.2f) continue; float u = r / MAGR, s = m.push ? -8.5f * (1 - u) : 13.6f * u * (1 - u); f.x += dx / r * s; f.z += dz / r * s; }   // a pull is just weaker than full tilt; frozen metal ignores both
            int cx = ifloor(a.p.x), cz = ifloor(a.p.z); if (a.touch && in(cx, cz)) { const Tile& q = at(cx, cz); if (q.type == T_BELT) { static const float DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 }; float vx = DX[q.dir] * 3.0f - a.v.x * fabsf(DX[q.dir]), vz = DZ[q.dir] * 3.0f - a.v.z * fabsf(DZ[q.dir]); f.x += vx * 14; f.z += vz * 14; } }
            a.v += f * dt; }
        for (const Pair& q : pairs) { Particle &a = p[q.a], &b = p[q.b]; if (a.state != 1 || b.state != 1 || a.grp >= 0 || b.grp >= 0) continue; vec3 d = (b.v - a.v) * ((1 - q.d / HR) * 0.045f); a.v += d; b.v -= d; }
        for (Particle& a : p) if (a.state == 1) { float s = len(a.v); if (s > 10.5f) a.v = a.v * (10.5f / s); a.q = a.p; a.p += a.v * dt; }
        // density relaxation
        findPairs(); std::fill(rho.begin(), rho.end(), 0.0f); std::fill(rhoN.begin(), rhoN.end(), 0.0f);
        for (const Pair& q : pairs) { if (p[q.a].grp >= 0 || p[q.b].grp >= 0) continue; float w = 1 - q.d / HR, w2 = w * w; rho[q.a] += w2; rho[q.b] += w2; rhoN[q.a] += w2 * w; rhoN[q.b] += w2 * w; }
        const float K = 130, KN = 300, R0 = 4.0f; for (int i = 0; i < n; i++) p[i].boost = clampf(2.6f / (0.35f + rho[i] * 1.2f), 1, 2.6f);
        for (const Pair& q : pairs) { Particle &a = p[q.a], &b = p[q.b]; float w = 1 - q.d / HR; if (a.grp >= 0 || b.grp >= 0) { float m = SP * 1.05f - q.d; if (m > 0) { a.p -= q.n * (m * 0.4f); b.p += q.n * (m * 0.4f); } continue; }
            float P = K * (rho[q.a] + rho[q.b] - 2 * R0) * 0.5f, N = KN * (rhoN[q.a] + rhoN[q.b]) * 0.5f, m = clampf(dt * dt * (P * w + N * w * w), -0.02f, 0.03f); a.p -= q.n * (m * 0.5f); b.p += q.n * (m * 0.5f); }
        for (Particle& a : p) if (a.state == 1) collide(a);
        for (int it = 0; it < 3; it++) for (Ice& i : ice) if (!i.id.empty()) { if (it) for (int j : i.id) collide(p[j]); match(i); }
        float speed = 0; for (Particle& a : p) { if (a.state != 1) continue; a.v = (a.p - a.q) * (1 / dt); if (a.touch) { float c = expf(-(a.grp >= 0 ? 0.75f : 1.0f) * dt); a.v.x *= c; a.v.z *= c; } speed += hypotf(a.v.x, a.v.z); }
        roll += ((live ? speed / live : 0) - roll) * 0.05f;
        for (Particle& a : p) { if (a.state != 1) continue; a.delay -= dt; if (a.delay <= 0) a.col = mixv(a.col, a.tint, 0.08f); if (a.p.y < -2.9f || a.p.x < -0.9f || a.p.z < -0.9f || a.p.x > W + 0.9f || a.p.z > D + 0.9f) { a.state = 0; if (a.grp >= 0) { auto& id = ice[a.grp]; for (size_t j = 0; j < id.id.size(); j++) if (&p[id.id[j]] == &a) { id.id.erase(id.id.begin() + j); id.rest.erase(id.rest.begin() + j); break; } } live--; lost++; if (lost % 8 == 1) { Event e = { E_LOST, a.p, lost }; ev.push_back(e); } } }
        findComps(); effects(dt);
    }

    void effects(float dt) {
        int nc = (int)comps.size(); struct Hit { int dye[8], wash, cold, heat, spr; vec3 at; }; std::vector<Hit> h(nc); if (nc) memset(h.data(), 0, sizeof(Hit) * nc); int pad[4] = {}; for (Goal& g : goals) g.have = 0; std::vector<int> onGoal(goals.size() * (size_t)tmax(1, nc), 0);
        for (const Particle& a : p) { if (a.state != 1) continue; int cx = ifloor(a.p.x), cz = ifloor(a.p.z); if (!in(cx, cz)) continue; const Tile& c = at(cx, cz); if (a.p.y > c.h + 0.75f || a.p.y < c.h - 0.2f) continue; Hit& q = h[a.comp];
            switch (c.type) { case T_DYE: if (a.touch) { q.dye[c.mask]++; q.at = a.p; } break; case T_WASH: if (a.touch) { q.wash++; q.at = a.p; } break; case T_COLD: q.cold++; break; case T_HEAT: q.heat++; break; case T_SPRING: q.spr++; break; case T_PAD: pad[c.id]++; break; case T_GOAL: { Goal& g = goals[c.goal]; if (!g.done && a.mask == g.mask) { g.have++; onGoal[c.goal * nc + a.comp]++; } break; } } }
        for (int c = 0; c < nc; c++) { const Comp k = comps[c]; const Hit& q = h[c]; int few = tmax(3, k.n / 25); if (!k.solid) { int bm = 0; for (int m = 1; m < 8; m++) if (q.dye[m] >= few && (!bm || q.dye[m] > q.dye[bm])) bm = m; if (bm && !(k.mask && q.dye[k.mask] >= few)) dye(c, bm, q.at); if (q.wash >= few && k.mask) dye(c, 0, q.at); if (q.cold > k.n * 0.55f) freeze(c); } else if (q.heat > k.n * 0.2f) thaw(k.grp); }
        // springs: the whole blob goes up at once. Ice falls faster, so it gets a harder kick for about the same time in the air
        for (int c = 0; c < nc; c++) { const Comp& k = comps[c]; if (k.n < 6 || h[c].spr <= k.n * 0.7f || k.v.y > 1) continue; for (Particle& a : p) if (a.state == 1 && a.comp == c) { a.v.y = k.solid ? 8.6f : 6.0f; int cx = ifloor(a.p.x), cz = ifloor(a.p.z); if (in(cx, cz) && at(cx, cz).type == T_SPRING) at(cx, cz).st = 1; } if (k.n >= 14) { Event e = { E_SPRING, k.c, k.n }; ev.push_back(e); } }
        { float fv = 0; vec3 fp = {}; for (const Comp& k : comps) if (k.n >= 14) { if (fallV < -2.5f && k.v.y > -1 && k.c.y > -0.2f && len(k.c - fallP) < 0.6f) { Event e = { E_LAND, k.c, k.n }; ev.push_back(e); } if (k.v.y < fv) { fv = k.v.y; fp = k.c; } } fallV = fv; fallP = fp; }
        for (int i = 3; i < 5; i++) { bool on = shutLeft(i) > 0; float was = doorT[i]; doorT[i] = approach(was, on ? 1.0f : 0.0f, dt * 5); if (shutters && i == 3 && ((was == 0 && doorT[i] > 0) || (was == 1 && doorT[i] < 1))) { Event e = { E_TICK, V(W * 0.5f, 0, D * 0.5f), on }; ev.push_back(e); } }
        // crumbling floor: once touched it can't be saved
        for (Tile& c : t) if (c.type == T_CRUMBLE) c.goal = 0;
        for (const Particle& a : p) if (a.state == 1 && a.touch) { int cx = ifloor(a.p.x), cz = ifloor(a.p.z); if (in(cx, cz) && at(cx, cz).type == T_CRUMBLE) at(cx, cz).goal++; }
        for (int i = 0; i < W * D; i++) { Tile& c = t[i]; if (c.type != T_CRUMBLE || (c.goal < 4 && c.st == 0) || won) continue; c.st += dt / CRUMB; if (c.st >= 1) { c.type = T_VOID; c.st = 0; Event e = { E_CRUMBLE, V(i % W + 0.5f, c.base, i / W + 0.5f), 0 }; ev.push_back(e); } }
        portals(dt, nc);
        for (int i = 0; i < 3; i++) { bool on = pad[i] > total * 0.2f; if (i == 2) { if (on && !latch) { latch = true; } on = latch; } float was = doorT[i]; doorT[i] = approach(doorT[i], on ? 1.0f : 0.0f, dt * 2.2f); if ((was == 0 && doorT[i] > 0) || (was == 1 && doorT[i] < 1)) { Event e = { E_DOOR, V(0, 0, 0), i }; for (int z = 0; z < D; z++) for (int x = 0; x < W; x++) if (at(x, z).type == T_DOOR && at(x, z).id == i) e.p = V(x + 0.5f, at(x, z).base, z + 0.5f); ev.push_back(e); } }
        for (Tile& c : t) { if (c.type == T_SPRING) c.st = approach(c.st, 0, dt * 2.5f); if (c.type == T_DOOR) c.h = c.base + WALL * (1 - doorT[c.id]) + 0.01f; if (c.type == T_PAD) { c.st = approach(c.st, pad[c.id] > total * 0.2f || (c.id == 2 && latch) ? 1.0f : 0.0f, dt * 5); c.h = c.base - 0.08f - 0.05f * c.st; } if (c.type == T_GOAL) { const Goal& g = goals[c.goal]; c.st = g.done ? 2.0f : clampf(g.t, 0, 1); } if (c.type == T_GATE) c.st = approach(c.st, 0, dt * 2); }
        for (const Particle& a : p) if (a.state == 1) { int cx = ifloor(a.p.x), cz = ifloor(a.p.z); if (in(cx, cz) && at(cx, cz).type == T_GATE) at(cx, cz).st = 1; }
        bool all = !goals.empty(); int stillNeed = 0;
        for (size_t i = 0; i < goals.size(); i++) { Goal& g = goals[i]; if (!g.done && !failed) { g.t = clampf(g.t + (g.have >= g.need ? dt / 1.1f : -dt * 1.5f), 0, 1); if (g.t >= 1) { g.done = true; int got = 0; std::vector<bool> take(nc, false); for (int c = 0; c < nc; c++) take[c] = onGoal[i * nc + c] > comps[c].n * 0.35f;
                    for (Particle& a : p) if (a.state == 1 && a.mask == g.mask && take[a.comp]) { a.state = 2; a.cap = 0; a.basin = (int)i; got++; if (a.grp >= 0) { ice[a.grp].id.clear(); ice[a.grp].rest.clear(); } } live -= got; taken += got; joinQuiet = 0.3f; Event e = { E_GOAL, g.c, (int)i }; ev.push_back(e); } } if (!g.done) { all = false; stillNeed += g.need; } }
        for (Particle& a : p) if (a.state == 2 && a.cap < 1.2f) { a.cap += dt; const Goal& g = goals[a.basin]; vec3 d = g.c - a.p; float s = smooth(0, 1, a.cap); a.q = a.p; a.p += V(d.x * s * 0.045f - d.z * s * 0.03f, (g.c.y - 0.25f - a.p.y) * s * 0.03f, d.z * s * 0.045f + d.x * s * 0.03f); }
        if (all && !won) { won = true; Event e = { E_WIN, goals[0].c, 0 }; ev.push_back(e); } if (!won && !failed && live < stillNeed) { failed = true; Event e = { E_FAIL, V(0, 0, 0), 0 }; ev.push_back(e); }
    }
    void portals(float dt, int nc) {
        if (ports.empty() || !nc) return; std::vector<int> on(ports.size() * nc, 0), all(ports.size(), 0); for (const Particle& a : p) if (a.state == 1) { int cx = ifloor(a.p.x), cz = ifloor(a.p.z); if (!in(cx, cz)) continue; const Tile& c = at(cx, cz); if (c.type != T_PORTAL || a.p.y > c.h + 0.9f || a.p.y < c.h - 0.2f) continue; on[c.goal * nc + a.comp]++; all[c.goal]++; }
        for (size_t i = 0; i < ports.size(); i++) { Portal& g = ports[i]; g.hold -= dt; if (!g.armed && g.hold <= 0 && all[i] < 3) g.armed = true; if (!g.armed || g.twin < 0 || all[g.twin] > 2) continue;
            for (int c = 0; c < nc; c++) { if (comps[c].n < 6 || on[i * nc + c] < comps[c].n * 0.55f) continue; Portal& o = ports[g.twin]; vec3 m = comps[c].c, to = V(o.cx, m.y + o.h - g.h, o.cz);
                for (Particle& a : p) if (a.state == 1 && a.comp == c) { vec3 d = a.p - m, v = a.p - a.q; float l = hypotf(d.x, d.z); if (a.grp < 0 && l > 0.85f) { d.x *= 0.85f / l; d.z *= 0.85f / l; } a.p = to + d; a.q = a.p - v; }
                comps[c].c = to; o.armed = false; o.hold = 0.4f; g.armed = false; g.hold = 0.2f; Event e = { E_WARP, to, g.pair }, e2 = { E_WARP, m, g.pair + 2 }; ev.push_back(e); ev.push_back(e2); return; } }
        for (Tile& c : t) if (c.type == T_PORTAL) c.st = approach(c.st, ports[c.goal].armed ? 1.0f : 0.0f, dt * 4);
    }
    float delivered() const { return total ? taken / (float)total : 0; }
};

// ---- a player that follows a level's bot script; used by the self test, and it is what proves every board can be finished
struct Bot {
    std::string s; size_t pos = 0; char op = 0; float a[4] = {}, t = 0; vec3 track = {}; bool tight = false; int pid = -1; float re = 0; std::vector<int> path; std::vector<float> pen;
    // ---- finding a way: cheapest route over tiles this blob can stand on, keeping off edges and things that would change it
    static float edge(const Tile& c, int dx, int dz) { return c.base + (c.type == T_RAMP ? Sim::STEP * 0.5f : 0) + (c.gx * dx + c.gz * dz) * 0.5f; }
    static bool pass(const Sim& w, const Tile& c, bool ice, int mask) { switch (c.type) { case T_VOID: case T_WALL: case T_POST: return false; case T_GRATE: return ice; case T_COMB: return !ice; case T_GATE: return c.mask == mask; case T_DOOR: return c.id >= 3 || w.doorT[c.id] > 0.75f; } return true; }
    bool route(Sim& w, int sx, int sz, int gx, int gz, bool ice, int mask) {
        path.clear(); int W = w.W, D = w.D, N = W * D; if (!w.in(sx, sz) || !w.in(gx, gz)) return false; const Tile S = w.at(sx, sz), G = w.at(gx, gz); pen.assign(N, 0); std::vector<char> ok(N, 0), bad(N, 0);
        for (int i = 0; i < N; i++) { const Tile& c = w.t[i]; ok[i] = pass(w, c, ice, mask); bool like = c.type == G.type && c.mask == G.mask && c.id == G.id && (c.type != T_PORTAL || c.goal == G.goal); if (c.type == T_PORTAL && !like && !(S.type == T_PORTAL && S.goal == c.goal)) ok[i] = 0; if (!like && (ice ? c.type == T_HEAT : c.type == T_DYE || c.type == T_WASH || c.type == T_COLD || (c.type == T_PORTAL && !ok[i]))) bad[i] = 1; if (c.type == T_BELT) pen[i] += 1; if (c.type == T_CRUMBLE) pen[i] += 0.5f + 4 * c.st; if (c.type == T_SPRING && !like) pen[i] += 8; if (bad[i]) pen[i] += 5; }
        for (int z = 0; z < D; z++) for (int x = 0; x < W; x++) { bool hole = false, wall = false, near2 = false; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { if (!w.in(x + dx, z + dz)) { hole = true; continue; } int j = (z + dz) * W + x + dx; const Tile& c = w.t[j]; if (c.type == T_VOID || (c.type == T_GRATE && !ice)) hole = true; else if (!ok[j]) wall = true; if (bad[j]) near2 = true; } pen[z * W + x] += (hole ? 2.5f : 0) + (wall ? 0.35f : 0) + (near2 ? 1.5f : 0); if (!ice) for (auto& m : w.mags) { float d = hypotf(m.x - x - 0.5f, m.z - z - 0.5f); if (d < 1.6f) pen[z * W + x] += m.push ? 5.0f : 2.0f; } }
        std::vector<float> ds(N, 1e9f); std::vector<int> from(N, -1); std::vector<char> done(N, 0); int s0 = sz * W + sx, g0 = gz * W + gx; ds[s0] = 0;
        for (;;) { int b = -1; for (int i = 0; i < N; i++) if (!done[i] && ds[i] < 1e8f && (b < 0 || ds[i] < ds[b])) b = i; if (b < 0) return false; if (b == g0) break; done[b] = 1; int x = b % W, z = b / W;
            for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { if ((!dx && !dz) || !w.in(x + dx, z + dz)) continue; int j = (z + dz) * W + x + dx; if (!ok[j] || done[j]) continue; const Tile &A = w.t[b], &B = w.t[j]; static const int BX[4] = { 0, 1, 0, -1 }, BZ[4] = { -1, 0, 1, 0 }; if (A.type == T_BELT && BX[A.dir] * dx + BZ[A.dir] * dz < 0) continue; if (B.type == T_BELT && BX[B.dir] * dx + BZ[B.dir] * dz < 0) continue;
                if (dx && dz) { int j1 = z * W + x + dx, j2 = (z + dz) * W + x; if (!ok[j1] || !ok[j2] || A.type == T_RAMP || B.type == T_RAMP || A.base != B.base || w.t[j1].base != A.base || w.t[j2].base != A.base || w.t[j1].type == T_RAMP || w.t[j2].type == T_RAMP) continue; } else if (edge(B, -dx, -dz) - edge(A, dx, dz) > 0.1f) continue;
                float c = ds[b] + (dx && dz ? 1.414f : 1.0f) + pen[j]; if (c < ds[j]) { ds[j] = c; from[j] = b; } } }
        for (int i = g0; i >= 0; i = from[i]) path.push_back(i); std::reverse(path.begin(), path.end()); return true;
    }
    int commit = -1;   // the shutter it has decided to run
    vec3 mid(Sim& w, int i, bool ice) const {   // where to aim on a tile: on a narrow path the blob belongs in the middle, not over one edge
        int x = i % w.W, z = i / w.W; auto hole = [&](int X, int Z) { if (!w.in(X, Z)) return true; const Tile& c = w.at(X, Z); return c.type == T_VOID || (c.type == T_GRATE && !ice); }; return V(x + 0.5f + (hole(x - 1, z) - hole(x + 1, z)) * 0.5f, 0, z + 0.5f + (hole(x, z - 1) - hole(x, z + 1)) * 0.5f);
    }
    void walk(Sim& w, float dt) {   // G x,z and F x0,z0 x,z
        if (pid < 0 || w.p[pid].state == 0) { int b = -1; float bd = 1e9f; for (size_t i = 0; i < w.comps.size(); i++) { const Comp& c = w.comps[i]; if (c.n < 14) continue; float d = op == 'F' ? hypotf(c.c.x - track.x, c.c.z - track.z) : -(float)c.n; if (d < bd) { bd = d; b = (int)i; } } if (b < 0) return; bd = 1e9f; for (size_t i = 0; i < w.p.size(); i++) if (w.p[i].state == 1 && w.p[i].comp == b) { float d = len(w.p[i].p - w.comps[b].c); if (d < bd) { bd = d; pid = (int)i; } } re = 0; if (pid < 0) return; }
        if (w.p[pid].state == 2) { next(); return; } const Comp c = w.comps[w.p[pid].comp]; if (c.n < 14) { pid = -1; return; } bool jumped = t > dt * 1.5f && hypotf(c.c.x - track.x, c.c.z - track.z) > 1.5f; track = c.c; int gx = (int)(op == 'F' ? a[2] : a[0]), gz = (int)(op == 'F' ? a[3] : a[1]); if (!w.in(gx, gz)) return; const Tile& G = w.at(gx, gz); float d = hypotf(gx + 0.5f - c.c.x, gz + 0.5f - c.c.z);
        int ax = ifloor(c.c.x), az = ifloor(c.c.z); bool air = c.v.y > 1.5f || !w.in(ax, az) || w.at(ax, az).type == T_VOID || (w.at(ax, az).type == T_GRATE && !c.solid) || c.c.y - w.at(ax, az).h > 0.8f; if (w.in(ax, az) && w.at(ax, az).type == T_DOOR) air = false;
        bool there = false; switch (G.type) { case T_SPRING: there = c.v.y > 2 && d < 2.2f && w.in(ax, az) && w.at(ax, az).type == T_SPRING; break; case T_GOAL: there = w.goals[G.goal].done; break; case T_PORTAL: there = jumped; break; case T_COLD: there = c.solid; break; case T_HEAT: there = !c.solid; break; case T_DYE: there = c.mask == G.mask; break; case T_WASH: there = c.mask == 0; break; case T_PAD: there = G.id == 2 ? w.latch : d < 0.45f; break; default: there = d < 0.45f && !air; } if (there || t > 25) { next(); return; }
        if (air && c.c.y > -0.3f && w.hasSpring) { vec3 P = mid(w, gz * w.W + gx, c.solid); float dx = P.x - c.c.x, dz = P.z - c.c.z, l = hypotf(dx, dz), gr = c.solid ? 15.0f : 9.0f, fall = tmax(0.35f, (c.v.y + sqrtf(tmax(0.0f, c.v.y * c.v.y + 2 * gr * (c.c.y - G.h - 0.2f)))) / gr), sp = tmax(tmin(tmin(5.0f, sqrtf(6 * l)), l * 2.6f), tmin(6.0f, tmax(0.0f, l - 0.6f) / fall)) / tmax(l, 0.01f); w.wantX = dx * sp - c.v.x; w.wantZ = dz * sp - c.v.z; path.clear(); re = 0; return; }   // flying: straight for the landing spot
        int sx = ifloor(c.c.x), sz = ifloor(c.c.z); re -= dt; if (re <= 0) { re = 0.1f; route(w, sx, sz, gx, gz, c.solid, c.mask); } vec3 P = G.type == T_SPRING ? mid(w, gz * w.W + gx, c.solid) : V(gx + 0.5f, 0, gz + 0.5f); float vm = 2.8f; const int W = w.W;
        if (G.type == T_GOAL) { const Goal& q = w.goals[G.goal]; int ix = ifloor(q.cx), iz = ifloor(q.cz); if (d < 2 && w.in(ix, iz) && w.at(ix, iz).goal == G.goal) P = V(q.cx, 0, q.cz); } if (G.type == T_PORTAL && d < 1.8f) P = V(w.ports[G.goal].cx, 0, w.ports[G.goal].cz);
        int n = (int)path.size(); if (n > 2 || (n == 2 && d > 1.9f)) { int best = 1; float cap = 0; for (int k = 1; k < tmin(n, 7); k++) { cap = tmax(cap, pen[path[k]]); vec3 A = mid(w, path[k], c.solid); float X = A.x, Z = A.z, L = hypotf(X - c.c.x, Z - c.c.z); bool clear = true; for (float q = 0.4f; q < L && clear; q += 0.2f) { float px = c.c.x + (X - c.c.x) * q / L, pz = c.c.z + (Z - c.c.z) * q / L; int cx = ifloor(px), cz = ifloor(pz); if (!w.in(cx, cz)) { clear = false; break; } if (k > 1) for (int m = 0; m < 4; m++) { int ex = ifloor(px + (m == 0 ? 0.5f : m == 1 ? -0.5f : 0)), ez = ifloor(pz + (m == 2 ? 0.5f : m == 3 ? -0.5f : 0)); if (!w.in(ex, ez) || w.at(ex, ez).type == T_VOID || (w.at(ex, ez).type == T_GRATE && !c.solid)) clear = false; } int j = cz * W + cx; if (cx == sx && cz == sz) continue; bool onp = false; for (int m = 0; m <= k; m++) onp |= path[m] == j; if (!onp && (pen[j] > cap + 0.1f || !pass(w, w.t[j], c.solid, c.mask) || w.t[j].base != w.t[path[0]].base)) clear = false; } if (clear) best = k; else break; }
            if (best < n - 1 || d > 1.9f) P = mid(w, path[best], c.solid); if (pen[path[1]] >= 2.5f || pen[path[0]] >= 2.5f) vm = c.solid ? 1.7f : 2.0f;
            for (int k = 1; k < tmin(n, 5); k++) { const Tile& q = w.t[path[k]]; if (q.type != T_DOOR || q.id < 3) continue; const Tile& me = w.at(sx, sz); if (me.type == T_DOOR) { vm = 3.4f; break; } float X = path[k] % W + 0.5f, Z = path[k] / W + 0.5f, D = hypotf(X - c.c.x, Z - c.c.z), need = (D + 1.0f) / 2.2f; if (w.doorT[q.id] > 0.75f && (w.shutLeft(q.id) > need || commit == q.id)) { commit = q.id; vm = 3.6f; break; } commit = -1; int h = path[tmax(0, k - 2)]; P = mid(w, h, c.solid); if (k == 1) { float l = tmax(D, 0.01f); P = V(c.c.x + (c.c.x - X) / l, 0, c.c.z + (c.c.z - Z) / l); } break; } }
        float dx = P.x - c.c.x, dz = P.z - c.c.z, l = hypotf(dx, dz), sp = tmin(vm, l * 2.4f) / tmax(l, 0.01f); w.wantX = (dx * sp - c.v.x) * 0.8f; w.wantZ = (dz * sp - c.v.z) * 0.8f;
        if (!c.solid) for (auto& m : w.mags) { float mx = m.x - c.c.x, mz = m.z - c.c.z, r = hypotf(mx, mz); if (r > Sim::MAGR || r < 0.05f) continue; float u = r / Sim::MAGR, s2 = (m.push ? -8.5f * (1 - u) : 13.6f * u * (1 - u)) / 4.6f; w.wantX -= mx / r * s2 * 0.8f; w.wantZ -= mz / r * s2 * 0.8f; }   // lean against the magnets
    }
    void start(const char* script) { s = script; pos = 0; next(); }
    float num() { while (pos < s.size() && (s[pos] == ' ' || s[pos] == ',')) pos++; const char* b = s.c_str() + pos; char* e; float v = strtof(b, &e); pos += e - b; return v; }
    void next() { while (pos < s.size() && s[pos] == ' ') pos++; t = 0; pid = commit = -1; path.clear(); if (pos >= s.size()) { op = 0; return; } op = s[pos++]; tight = op == 'n'; if (tight) op = 'N'; int n = op == 'N' || op == 'F' ? 4 : op == 'T' ? 3 : 2; for (int i = 0; i < n; i++) a[i] = num(); if (op == 'N' || op == 'F') track = V(a[0] + 0.5f, 0, a[1] + 0.5f); }
    void drive(Sim& w, float dt) {
        t += dt; w.wantX = w.wantZ = 0; if (!op) return; if (op == 'G' || op == 'F') { walk(w, dt); return; } if (op == 'T') { w.wantX = a[0]; w.wantZ = a[1]; if (t > a[2]) next(); return; }
        int b = -1; float bd = 1e9f; for (size_t i = 0; i < w.comps.size(); i++) { const Comp& c = w.comps[i]; if (c.n < 14) continue; float d = op == 'N' ? hypotf(c.c.x - track.x, c.c.z - track.z) : -(float)c.n; if (d < bd) { bd = d; b = (int)i; } } if (b < 0) return; const Comp& c = w.comps[b]; if (op == 'N') track = c.c;
        float gx = (op == 'N' ? a[2] : a[0]) + 0.5f, gz = (op == 'N' ? a[3] : a[1]) + 0.5f, dx = gx - c.c.x, dz = gz - c.c.z, d = hypotf(dx, dz), sp = tmin(2.6f, d * 2.4f) / tmax(d, 0.01f); w.wantX = (dx * sp - c.v.x) * 0.7f; w.wantZ = (dz * sp - c.v.z) * 0.7f; if (op != 'H' && ((tight ? d < 0.05f && len(c.v) < 0.25f : d < 0.42f) || t > 9)) next();
    }
};
