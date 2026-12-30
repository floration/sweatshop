// splat.h - hitting the ground without a canopy: the clay pictures from tools/clay_splat.py played like stop motion, the hole he makes,
// and the bits of clay and ground that fly. Everything in here moves in steps of a twelfth of a second. Only the camera is smooth.
#pragma once
#include "world.h"

struct Splat {
    enum Kind { BELLY, HEAD, BACK, HEAP };      // HEAP: no splat, he just stays lying there after a tumble
    static constexpr float STEP = 1 / 12.0f, HOLE = 1.55f;
    struct Bit { vec3 p, v, n, col; float sz; u32 seed; int mat; bool lies; };
    bool on = false, wet = false; int kind = 0, mat = M_GRASS; float t = 0, camA = 0, camB = 0, slide = 0; u32 seed = 1; int steps = 0;
    vec3 from, dir, at, spot, N, F, ground; std::vector<Bit> bits;      // spot: where he is right now, at: where he was drawn at the last step

    static vec3 flatOn(vec3 v, vec3 n) { return v - n * dot(v, n); }
    static vec3 normalAt(const World& w, float x, float z) {
        const float d = 0.7f; float a = w.ground(x - d, z), b = w.ground(x + d, z), c = w.ground(x, z - d), e = w.ground(x, z + d); vec3 n = norm(V(a - b, 2 * d, c - e)); return n.y < 0.12f ? norm(V(n.x, 0.14f, n.z)) : n; }
    static vec3 onGround(const World& w, vec3 p) { p.y = w.ground(p.x, p.z); return p; }

    // F, U: where his head points and his back faces. vel: how he came in
    void start(const World& w, vec3 pos, vec3 vel, vec3 bF, vec3 bU, vec3 eye, bool suit, bool heap = false) {
        on = true; t = 0; steps = 0; bits.clear(); seed = (u32)(g_rng & 0xffff) + 1; bool roof = false; wet = false;
        for (int i = 0; i < 24 && w.hitTree(onGround(w, pos) + V(0, 0.6f, 0), 1.2f); i++) { vec3 b = len2d(vel) > 1 ? norm(flat(vel)) : w.out; pos = pos - b * 0.4f; }      // out from under the tree he hit
        pos.y = w.ground(pos.x, pos.z, &wet, &roof); from = at = spot = pos; N = wet ? V(0, 1, 0) : normalAt(w, pos.x, pos.z); if (roof && N.y < 0.5f) N = V(0, 1, 0);
        kind = heap && !wet ? HEAP : dot(bF, N) < -0.70f ? HEAD : dot(bU, N) < -0.15f ? BACK : BELLY; vec3 along = flatOn(vel, N); float al = len(along);
        F = flatOn(kind == HEAD && al > 3 ? along : bF, N); if (len(F) < 0.15f) F = al > 3 ? along : flatOn(w.out, N); F = norm(F);
        slide = wet || roof ? 0 : tmin(al * (kind == HEAD ? 0.016f : 0.042f), 2.3f); dir = al > 0.5f ? norm(along) : F;
        float a, b; w.toAB(pos.x, pos.z, a, b); if (roof) { ground = V(0.52f, 0.50f, 0.48f); mat = M_FLAT; } else if (wet) { ground = V(0.62f, 0.78f, 0.86f); mat = M_FLAT; } else w.groundLook(a, b, pos.x, pos.z, pos.y, N.y, ground, mat);
        if (mat == M_ROWSU || mat == M_ROWSV || mat == M_LEAVES) mat = M_GRASS;
        // the camera swings from behind him around to his side, wherever no tree is in the way
        float a0 = atan2f(eye.z - pos.z, eye.x - pos.x); const vec3 end = onGround(w, pos + dir * slide); camA = a0; camB = a0 + 1; const float TRY[12] = { 1, -1, 0.6f, -0.6f, 1.5f, -1.5f, 0.2f, -0.2f, 2.1f, -2.1f, 2.7f, -2.7f }; for (int i = 0; i < 12; i++) { float c = a0 + ((seed & 1) ? -TRY[i] : TRY[i]); bool ok = true; vec3 e = viewFrom(c); for (int k = 1; k <= 4 && ok; k++) { vec3 q = end + e * (k / 4.0f); ok = !w.hitTree(q, 0.7f) && q.y > w.ground(q.x, q.z) + 0.2f; } if (ok) { camB = c; break; } }
        // what flies: clay in the colors he wears, and the ground
        const vec3 cloth = suit ? V(0.25f, 0.42f, 0.66f) : V(0.86f, 0.40f, 0.17f), CL[6] = { cloth, cloth, cloth, V(0.17f, 0.22f, 0.33f), V(0.26f, 0.27f, 0.30f), V(0.86f, 0.83f, 0.76f) };
        vec3 e1 = F, e2 = cross(N, F); float hard = clampf(len(vel) / 55, 0.5f, 1.2f); int nc = wet || kind == HEAP ? 0 : 22, ng = wet ? 46 : kind == HEAP ? 7 : 26;
        for (int i = 0; i < nc + ng; i++) { Bit q; bool clay = i < nc; float an = rnd(0, 2 * PI), out = rnd(1.5f, clay ? 6.0f : 4.5f) * hard, up = rnd(2.5f, clay ? 6.0f : 7.5f) * hard; vec3 r = e1 * cosf(an) + e2 * sinf(an);
            q.p = pos + r * rnd(0.3f, 1.0f) + N * 0.15f; q.v = r * out + N * up + dir * (al * (wet ? 0.05f : 0.09f)); q.n = N; q.lies = false; q.seed = seed + i * 17; q.mat = clay || wet ? M_FLAT : mat;
            q.sz = clay ? rnd(0.035f, 0.10f) : rnd(0.05f, 0.16f); q.col = clay ? CL[(int)rnd(0, 5.99f)] : dirt(rnd()); bits.push_back(q); }
    }
    vec3 dirt(float k) const { vec3 c = wet ? mix(ground, V(0.93f, 0.97f, 1), k) : mat == M_GRASS ? mix(ground, V(0.36f, 0.27f, 0.18f), 0.35f + 0.5f * k) : ground * (0.70f + 0.35f * k); return c; }
    // from him to the camera, for a direction around him
    vec3 viewFrom(float a) const { vec3 h = V(cosf(a), 0, sinf(a)), s = flatOn(h, N); s = len(s) > 0.2f ? norm(s) : norm(flatOn(V(0, 1, 0), N)); return N * 2.05f + s * 2.45f; }
    vec3 view() const { return viewFrom(lerpf(camA, camB, smooth(0, 2.0f, t)) + tmax(t - 1.5f, 0.0f) * 0.07f * (camB > camA ? 1 : -1)); }

    static float slid(float x) { x = clampf(x / 0.5f, 0, 1); return 1 - (1 - x) * (1 - x); }
    void tick(const World& w, float dt) {
        if (!on) return; t += dt; float s = slide * slid(t); if (slide > 0) { spot = from + dir * s; spot = onGround(w, spot); }
        while (steps * STEP <= t) { steps++; at = spot; if (slide > 0 && t < 0.7f) { vec3 n = normalAt(w, at.x, at.z); if (dot(n, N) > 0.5f) { N = n; F = norm(flatOn(F, N)); } }
            for (Bit& b : bits) { if (b.lies) continue; b.v = b.v + V(0, -13, 0) * STEP; b.p = b.p + b.v * STEP; float g = w.ground(b.p.x, b.p.z); if (b.p.y < g + 0.01f && steps > 2) { b.p.y = g + 0.01f; b.lies = true; b.n = wet ? V(0, 1, 0) : normalAt(w, b.p.x, b.p.z); if (wet) b.sz = 0; } } }
    }
    int picture() const {
#ifdef SPR_HURL
        if (kind == HEAP) return SPR_HEAP;
#endif
#ifdef SPR_SPLATS
        static const int FLAT_AT[] = { 0, 1, 2, 4, 6, 9, 12 }, HEAD_AT[] = { 0, 1, 2, 4, 7, 10, 12, 15 };      // the step each picture comes on at
        const int* T = kind == HEAD ? HEAD_AT : FLAT_AT; int n = SPR_SPLAT[kind][1], s = tmax(steps - 1, 0), i = 0; while (i + 1 < n && s >= T[i + 1]) i++; return SPR_SPLAT[kind][0] + i;
#else
        return 0;
#endif
    }
    // the card, brought toward the eye by as much as lets it stand clear of the ground he lies on, and shrunk so it looks the same
    void card(std::vector<Vtx>& out, vec3 eye, vec3 u, float pxOne) const {
        if (wet) return; static bool use[SPR_N], made = false; if (!made) { for (int i = 0; i < SPR_N; i++) use[i] = SPR_VIEW[i][0] > -1; made = true; }
        float d = tmax(len(eye - at), 0.5f), up = dot(eye - at, N) / d, k = 1 - tmin(1.45f * sqrtf(tmax(1 - up * up, 0.0f)) + 0.06f, d * 0.6f) / d; size_t n = out.size(); drawDiverSprite(out, at + N * (kind == HEAP ? 0.15f : 0.02f), F, N, picture(), eye, u, pxOne / d, use);
        for (size_t i = n; i < out.size(); i++) { out[i].b |= 8; vec3 p = eye + (V(out[i].x, out[i].y, out[i].z) - eye) * k; out[i].x = p.x; out[i].y = p.y; out[i].z = p.z; }
    }
    // a lump somebody rolled between two fingers: an octahedron with every side split, pushed around a little
    static void lump(Mesh& M, vec3 c, vec3 x, vec3 y, vec3 z, vec3 col, int mat, u32 s) {
        static const i8 D[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } }; vec3 ix = x * (1 / tmax(dot(x, x), 1e-8f)), iy = y * (1 / tmax(dot(y, y), 1e-8f)), iz = z * (1 / tmax(dot(z, z), 1e-8f));
        auto put = [&](vec3 d) { d = norm(d); int key = (int)(d.x * 5 + 9) * 400 + (int)(d.y * 5 + 9) * 20 + (int)(d.z * 5 + 9); float r = 0.80f + 0.38f * hashf(key, 3, s); vec3 p = c + (x * d.x + y * d.y + z * d.z) * r; M.vert(p, (p.x + p.y) * 4, (p.z - p.y) * 4, col, mat, norm(ix * d.x + iy * d.y + iz * d.z)); };
        for (int i = 0; i < 8; i++) { const i8 *a = D[i & 1], *b = D[2 + (i >> 1 & 1)], *e = D[4 + (i >> 2 & 1)]; vec3 A = V(a[0], a[1], a[2]), B = V(b[0], b[1], b[2]), C = V(e[0], e[1], e[2]), ab = A + B, bc = B + C, ca = C + A; const vec3 T[12] = { A, ab, ca, ab, B, bc, ca, bc, C, ab, bc, ca }; for (vec3 q : T) put(q); }
    }
    void draw(Mesh& M, const World& w) const {
        vec3 e1 = F, e2 = cross(N, F); float open = tmin(steps / 3.0f, 1.0f);
        if (kind == HEAP && !wet) {} else if (!wet) {   // the hole: churned up ground, no darker than the rest so it doesn't look like a shadow under him, and what was in it in a ring around it, longer the way he slid
            vec3 back = from - at; float bl = len(back); vec3 bd = bl > 0.05f ? back * (1 / bl) : -F; const int NS = 18, NR = 4; static const float RR[NR + 1] = { 0, 0.42f, 0.72f, 0.92f, 1.10f }, DK[NR + 1] = { 0.90f, 0.90f, 0.92f, 0.95f, 0.99f };
            auto spotAt = [&](float an, float r) { vec3 d = e1 * cosf(an) + e2 * sinf(an); float b = tmax(dot(d, bd), 0.0f); vec3 p = at + d * (HOLE * r * (0.9f + 0.2f * hashf((int)(an * 7), 1, seed)) * open) + bd * (bl * r * smooth(0.1f, 0.9f, b)); float g = w.ground(p.x, p.z); p = p + N * 0.035f; if (N.y > 0.45f && p.y < g + 0.035f) p.y = tmin(g + 0.035f, p.y + 0.5f); return p; };
            for (int i = 0; i < NS; i++) { float a0 = i * 2 * PI / NS, a1 = (i + 1) % NS * 2 * PI / NS; for (int j = 0; j < NR; j++) { vec3 p[4] = { spotAt(a0, RR[j]), spotAt(a1, RR[j]), spotAt(a1, RR[j + 1]), spotAt(a0, RR[j + 1]) }; float dk[4] = { DK[j], DK[j], DK[j + 1], DK[j + 1] }; static const int Q[6] = { 0, 1, 2, 0, 2, 3 };
                for (int q : Q) { M.vert(p[q], (p[q].x + p[q].y * 0.5f) * 2, (p[q].z + p[q].y * 0.5f) * 2, dirt(0.5f) * dk[q], mat, N); } } }
            for (int i = 0; i < 26; i++) { float h = hashf(i, 5, seed), an = (i + 0.7f * h) * 2 * PI / 26, sz = (0.11f + 0.15f * hashf(i, 6, seed)) * open * (1 - 0.45f * clampf(bl, 0, 1) * tmax(dot(e1 * cosf(an) + e2 * sinf(an), bd), 0.0f)); vec3 p = spotAt(an, 1.02f + 0.10f * h), d = e1 * cosf(an) + e2 * sinf(an), s = cross(N, d); float lift = steps <= 4 ? 0.10f * (4 - steps) * h : 0; lump(M, p + N * (sz * 0.25f + lift), d * (sz * 0.9f), N * (sz * 0.8f), s * (sz * 1.35f), dirt(hashf(i, 7, seed)), mat, seed + i); }
        } else if (steps < 22) {   // the water: a crown that comes up and falls back, then rings
            float s = (float)steps, up = sinf(tmin(s / 9.0f, 1.0f) * PI), R = 0.7f + 0.10f * s; for (int i = 0; i < 16 && s < 9; i++) { float an = i * 2 * PI / 16 + hashf(i, 1, seed) * 0.3f, h = up * (0.7f + 0.9f * hashf(i, 2, seed)); vec3 d = V(cosf(an), 0, sinf(an)); lump(M, at + d * R + V(0, h * 0.5f, 0), d * 0.20f, V(0, 0.1f + h * 0.55f, 0) + d * (0.25f * h), V(-d.z, 0, d.x) * 0.32f, dirt(hashf(i, 3, seed)), M_FLAT, seed + i); }
            for (int k = 0; k < 3; k++) { float r = 0.6f + 0.16f * s - k * 0.9f; if (r < 0.3f) continue; for (int i = 0; i < 20; i++) { float a0 = i * 2 * PI / 20, a1 = (i + 1) * 2 * PI / 20, r1 = r + 0.14f * (1 - s / 22); vec3 c = at + V(0, 0.05f, 0), A = V(cosf(a0), 0, sinf(a0)), B = V(cosf(a1), 0, sinf(a1)); M.quad(c + A * r, c + B * r, c + B * r1, c + A * r1, V(0.85f, 0.93f, 0.97f), M_FLAT); } }
        }
        for (const Bit& b : bits) { if (b.sz <= 0) continue; vec3 y = b.n, x = norm(fabsf(y.x) < 0.8f ? cross(y, V(1, 0, 0)) : cross(y, V(0, 0, 1))), z = cross(x, y); float fl = b.lies ? 0.42f : 1, wd = b.lies ? 1.35f : 1; lump(M, b.p, x * (b.sz * wd), y * (b.sz * fl), z * (b.sz * wd), b.col, b.mat, b.seed + (b.lies ? 0 : steps)); }
    }
};
