// arena.h - the dark room: a grid of full-height walls, so every question about sight and sound is a 2D one.
// Point-symmetric (rotate 180 degrees about the centre) so both spawns are equally good. Floors are made of things
// that sound different under your feet: concrete, metal grating, standing water, broken glass.
#pragma once
#include "base.h"
#include <queue>

static const int GN = 24; static const float CELL = 2.0f, CEIL = 3.2f, ARENA = GN * CELL;
enum Mat { M_CONCRETE, M_METAL, M_WATER, M_GLASS, M_WALL, M_CEIL, M_BODY, M_STONE, M_FLASH, M_SHELF };
static const char* MAT_NAME[4] = { "concrete", "grating", "water", "glass" };
enum Amb { A_FAN, A_DRIP, A_CLOCK, A_BUZZ, A_COUNT };
static const int PRESETS = 4;
static const char* ARENA_NAME[PRESETS] = { "cistern", "foundry", "archive", "anywhere" };
static const char* ARENA_BLURB[PRESETS] = { "flooded concrete, long echoes", "iron grating that rings", "tight shelves, glass on the floor", "a new room every match" };

struct Prop { vec3 pos; float dist, occl; bool direct; };   // how a sound reaches a listener: from where it seems to come, how far it went, how muffled

struct Arena {
    u8 wall[GN * GN], mat[GN * GN]; int preset; u32 seed; int spawn[2]; bool fallback; vec3 amb[A_COUNT]; float rt60, wet, size;
    static int mirror(int c) { return GN * GN - 1 - c; }
    bool isWall(int x, int z) const { return x < 0 || z < 0 || x >= GN || z >= GN || wall[z * GN + x]; }
    bool wallAt(float x, float z) const { return isWall((int)floorf(x / CELL), (int)floorf(z / CELL)); }
    vec3 center(int c) const { return V((c % GN + .5f) * CELL, 0, (c / GN + .5f) * CELL); }
    int cellOf(vec3 p) const { int x = clampi((int)floorf(p.x / CELL), 0, GN - 1), z = clampi((int)floorf(p.z / CELL), 0, GN - 1); return z * GN + x; }
    int matAt(vec3 p) const { return mat[cellOf(p)]; }

    // Grid walk from a to b (xz only). Returns the fraction of the way at which a wall cell is entered, 1 if none is.
    float trace2(float ax, float az, float bx, float bz, int* axis = 0) const {
        float px = ax / CELL, pz = az / CELL, dx = bx / CELL - px, dz = bz / CELL - pz; int cx = (int)floorf(px), cz = (int)floorf(pz);
        if (isWall(cx, cz)) { if (axis) *axis = -1; return 0; }
        int sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sz = dz > 0 ? 1 : dz < 0 ? -1 : 0; float tdx = sx ? 1 / fabsf(dx) : 1e30f, tdz = sz ? 1 / fabsf(dz) : 1e30f;
        float tmx = sx > 0 ? (cx + 1 - px) * tdx : sx < 0 ? (px - cx) * tdx : 1e30f, tmz = sz > 0 ? (cz + 1 - pz) * tdz : sz < 0 ? (pz - cz) * tdz : 1e30f;
        for (int i = 0; i < 4 * GN; i++) {
            float t; int ax_; if (tmx < tmz) { t = tmx; cx += sx; tmx += tdx; ax_ = 0; } else { t = tmz; cz += sz; tmz += tdz; ax_ = 2; }
            if (t >= 1) return 1; if (isWall(cx, cz)) { if (axis) *axis = ax_; return t; }
        }
        return 1;
    }
    bool sees(vec3 a, vec3 b) const { return trace2(a.x, a.z, b.x, b.z) >= 1; }
    // 3D ray against walls, floor and ceiling. d need not be unit; returns the parameter of the hit (<=maxT) and its normal.
    float ray(vec3 o, vec3 d, float maxT, vec3* n) const {
        int ax; float t = trace2(o.x, o.z, o.x + d.x * maxT, o.z + d.z * maxT, &ax) * maxT; vec3 nn = ax == 0 ? V(d.x > 0 ? -1.0f : 1.0f, 0, 0) : ax == 2 ? V(0, 0, d.z > 0 ? -1.0f : 1.0f) : -norm(d);
        if (d.y < 0) { float tf = -o.y / d.y; if (tf < t) { t = tf; nn = V(0, 1, 0); } } if (d.y > 0) { float tc = (CEIL - o.y) / d.y; if (tc < t) { t = tc; nn = V(0, -1, 0); } }
        if (n) *n = nn; return t;
    }
    void collide(vec3& p, float r) const {   // push a circle out of the wall cells around it
        for (int it = 0; it < 2; it++) { int cx = (int)floorf(p.x / CELL), cz = (int)floorf(p.z / CELL);
            for (int z = cz - 1; z <= cz + 1; z++) for (int x = cx - 1; x <= cx + 1; x++) { if (!isWall(x, z)) continue;
                float nx = clampf(p.x, x * CELL, (x + 1) * CELL), nz = clampf(p.z, z * CELL, (z + 1) * CELL), dx = p.x - nx, dz = p.z - nz, d2 = dx * dx + dz * dz;
                if (d2 >= r * r) continue; if (d2 > 1e-10f) { float d = sqrtf(d2), k = (r - d) / d; p.x += dx * k; p.z += dz * k; } else { p.x = clampf(p.x, cx * CELL + r, (cx + 1) * CELL - r); p.z = clampf(p.z, cz * CELL + r, (cz + 1) * CELL - r); } } }
        p.x = clampf(p.x, CELL + r, ARENA - CELL - r); p.z = clampf(p.z, CELL + r, ARENA - CELL - r);
    }

    // Path length (metres) from one cell to every other, 8-way, no squeezing diagonally past a corner.
    void field(int from, float* D) const {
        for (int i = 0; i < GN * GN; i++) D[i] = 1e9f; if (wall[from]) return; D[from] = 0;
        typedef std::pair<float, int> E; std::priority_queue<E, std::vector<E>, std::greater<E> > q; q.push(E(0, from));
        while (!q.empty()) { E e = q.top(); q.pop(); int c = e.second; if (e.first > D[c]) continue; int x = c % GN, z = c / GN;
            for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { if (!dx && !dz) continue; int nx = x + dx, nz = z + dz; if (isWall(nx, nz)) continue; if (dx && dz && (isWall(x + dx, z) || isWall(x, z + dz))) continue;
                int n = nz * GN + nx; float w = e.first + ((dx && dz) ? 1.41421f : 1.0f) * CELL; if (w < D[n]) { D[n] = w; q.push(E(w, n)); } } }
    }
    int downhill(int c, const float* D) const {   // the neighbour one step closer to wherever D was measured from
        int x = c % GN, z = c / GN, best = c; float bd = D[c];
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { if (!dx && !dz) continue; int nx = x + dx, nz = z + dz; if (isWall(nx, nz)) continue; if (dx && dz && (isWall(x + dx, z) || isWall(x, z + dz))) continue; int n = nz * GN + nx; if (D[n] < bd) { bd = D[n]; best = n; } }
        return best;
    }
    // Sound from src to a listener at lis (D = field from the listener's cell). Around corners it seems to come from the
    // last opening the path goes through, from as far away as the path is long, and duller the more it had to bend.
    Prop propagate(vec3 lis, const float* D, vec3 src) const {
        Prop p; vec3 d = src - lis; float straight = len(d);
        if (sees(lis, src)) { p.pos = src; p.dist = straight; p.occl = 0; p.direct = true; return p; }
        int c = cellOf(src); p.direct = false; if (D[c] > 1e8f) { p.pos = src; p.dist = straight + 40; p.occl = 1; return p; }
        float path = D[c] + len2d(src - center(c)); vec3 ap = src;
        for (int i = 0; i < 64; i++) { vec3 cc = center(c); cc.y = src.y; if (sees(lis, cc)) { ap = cc; break; } int n = downhill(c, D); if (n == c) { ap = cc; break; } c = n; }
        path = tmax(path, straight); vec3 dir = norm(ap - lis); p.pos = lis + dir * path; p.dist = path; p.occl = clampf(.35f + (path - straight) / (straight + 3) * 1.6f, .35f, 1); return p;
    }

    void generate(int pr, u32 sd) {
        preset = pr; seed = sd; u32 r = sd * 2654435761u + (u32)pr * 977u + 12345u; if (!r) r = 1; rnd32(r);
        bool ok = false;
        for (int attempt = 0; attempt < 400 && !ok; attempt++) {
            memset(wall, 0, sizeof wall); for (int i = 0; i < GN; i++) wall[i] = wall[(GN - 1) * GN + i] = wall[i * GN] = wall[i * GN + GN - 1] = 1;
            auto set = [&](int x, int z) { if (x < 1 || z < 1 || x > GN - 2 || z > GN - 2) return; int c = z * GN + x; wall[c] = wall[mirror(c)] = 1; };
            int feats = pr == 2 ? 22 : pr == 1 ? 15 : 13;
            for (int f = 0; f < feats; f++) {
                int kind = rnd32(r) % 10, x = 1 + rnd32(r) % (GN - 2), z = 1 + rnd32(r) % (GN / 2);
                if (kind < 5) {   // a wall with a doorway in it
                    bool h = rnd32(r) & 1; int L = 3 + rnd32(r) % (pr == 2 ? 5 : 7), gap = L > 4 ? 1 + rnd32(r) % (L - 2) : -1;
                    for (int i = 0; i < L; i++) if (i != gap) set(h ? x + i : x, h ? z : z + i);
                } else if (kind < 8) {   // a pillar
                    set(x, z); if (rnd32(r) % 3 == 0) { set(x + 1, z); set(x, z + 1); set(x + 1, z + 1); }
                } else {   // an L
                    int L = 2 + rnd32(r) % 4; int sx = rnd32(r) & 1 ? 1 : -1, sz = rnd32(r) & 1 ? 1 : -1; for (int i = 0; i < L; i++) { set(x + i * sx, z); set(x, z + i * sz); }
                }
            }
            int floorN = 0, first = -1; for (int i = 0; i < GN * GN; i++) if (!wall[i]) { floorN++; if (first < 0) first = i; }
            if (floorN < (GN - 2) * (GN - 2) * (pr == 2 ? .62f : .70f)) continue;
            static float D[GN * GN]; field(first, D); int reach = 0; for (int i = 0; i < GN * GN; i++) if (!wall[i] && D[i] < 1e8f) reach++; if (reach != floorN) continue;
            // no 1-cell nooks: fill dead ends (a leaf can't cut anything off) until every floor cell has two open neighbours
            for (bool again = true; again;) { again = false; for (int i = 0; i < GN * GN; i++) if (!wall[i]) { int x = i % GN, z = i / GN, o = !isWall(x + 1, z) + !isWall(x - 1, z) + !isWall(x, z + 1) + !isWall(x, z - 1); if (o < 2) { wall[i] = wall[mirror(i)] = 1; again = true; } } }
            floorN = 0; first = -1; for (int i = 0; i < GN * GN; i++) if (!wall[i]) { floorN++; if (first < 0) first = i; }
            if (floorN < (GN - 2) * (GN - 2) * (pr == 2 ? .58f : .66f)) continue;
            field(first, D); reach = 0; for (int i = 0; i < GN * GN; i++) if (!wall[i] && D[i] < 1e8f) reach++; if (reach != floorN) continue;
            // spawns: the floor cell furthest (by walking) from its mirror image, within a few cells of a corner region
            int bestC = first; float bestD = -1; for (int i = 0; i < GN * GN; i++) { if (wall[i] || i >= GN * GN / 2) continue; field(i, D); float d = D[mirror(i)]; if (d < 1e8f && d > bestD + .01f) { bestD = d; bestC = i; } }
            if (bestD < ARENA * .8f) continue;
            spawn[0] = bestC; spawn[1] = mirror(bestC); ok = true;
        }
        fallback = !ok;
        if (!ok) {   // never seen, but never fail: an empty hall with a ring of pillars
            memset(wall, 0, sizeof wall); for (int i = 0; i < GN; i++) wall[i] = wall[(GN - 1) * GN + i] = wall[i * GN] = wall[i * GN + GN - 1] = 1;
            for (int z = 4; z < GN - 4; z += 4) for (int x = 4; x < GN - 4; x += 4) wall[z * GN + x] = wall[mirror(z * GN + x)] = 1; spawn[0] = 2 * GN + 2; spawn[1] = mirror(spawn[0]);
        }
        // floors: a coarse patchwork, mirrored like the walls
        static const float W[PRESETS][4] = { { .40f, .10f, .40f, .10f }, { .30f, .50f, .10f, .10f }, { .55f, .10f, .05f, .30f }, { .45f, .20f, .18f, .17f } };
        int B = 4, NB = (GN + B - 1) / B; u8 blk[64]; for (int i = 0; i < NB * NB; i++) { float x = rnd01(r), a = 0; blk[i] = 0; for (int m = 0; m < 4; m++) { a += W[pr][m]; if (x < a) { blk[i] = (u8)m; break; } } }
        for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) { int c = z * GN + x; if (c >= GN * GN / 2) continue; int jx = clampi(x + (int)(rnd01(r) * 3) - 1, 0, GN - 1), jz = clampi(z + (int)(rnd01(r) * 3) - 1, 0, GN - 1); mat[c] = mat[mirror(c)] = blk[(jz / B) * NB + jx / B]; }
        mat[spawn[0]] = mat[spawn[1]] = M_CONCRETE;
        // landmarks you can hear from anywhere: one per quadrant, deliberately NOT mirrored, so they tell you which half you are in
        int quad[4] = { 0, 1, 2, 3 }; for (int i = 3; i > 0; i--) { int j = rnd32(r) % (i + 1); int t = quad[i]; quad[i] = quad[j]; quad[j] = t; }
        for (int a = 0; a < A_COUNT; a++) {
            int qx = quad[a] & 1, qz = quad[a] >> 1, best = -1; for (int k = 0; k < 200 && best < 0; k++) { int x = qx * GN / 2 + 2 + rnd32(r) % (GN / 2 - 4), z = qz * GN / 2 + 2 + rnd32(r) % (GN / 2 - 4); int c = z * GN + x; if (wall[c]) continue; if (!(isWall(x + 1, z) || isWall(x - 1, z) || isWall(x, z + 1) || isWall(x, z - 1)) && k < 150) continue; best = c; }
            if (best < 0) best = spawn[0]; vec3 p = center(best); static const float Y[A_COUNT] = { 2.9f, 3.0f, 1.9f, 2.7f }; p.y = Y[a]; amb[a] = p;
            if (a == A_DRIP) { int x = best % GN, z = best / GN; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (!isWall(x + dx, z + dz)) mat[(z + dz) * GN + x + dx] = M_WATER; }
        }
        static const float RT[PRESETS] = { 2.2f, 1.3f, .65f, 1.1f }, WET[PRESETS] = { .55f, .38f, .2f, .32f }, SZ[PRESETS] = { 1.35f, 1.1f, .8f, 1 };
        rt60 = RT[pr]; wet = WET[pr]; size = SZ[pr];
        if (pr == 3) { rt60 = .7f + rnd01(r) * 1.3f; wet = .2f + rnd01(r) * .3f; size = .85f + rnd01(r) * .45f; }
    }
    vec3 spawnPos(int side) const { return center(spawn[side]); }
    float spawnYaw(int side) const { vec3 d = center(spawn[1 - side]) - center(spawn[side]); return yawOf(d); }
};
