// draw.h - builds the frame's triangles: the terrain around you and the slope beyond it, forest, rocks, snowmen, flags,
// the chairlift, cabins, the skiers, snowballs, gibs, blood, snow, tracers, and the rifle in your hands.
#pragma once
#include "engine.h"
#include "game.h"
#include "daynight.h"

#define FOGK (T_FOG * (1 + (T_STORMFOG * g_storm + 0.8f * g_smokeK) * (1 - 0.85f * g_caveK)) / 430.0f)
#define VIEWR T_VIEWR
static float g_zoomFov = 22; static vec3 g_deye;   // g_deye: where the camera is, for choosing how much detail things get

static void tri3(vec3 a, vec3 b, vec3 c, vec3 ca, vec3 cb, vec3 cc, int layer = L_FLAT, float ts = 0.5f) {
    vec3 n = norm(cross(b - a, c - a)); if (n.y < -0.2f) n = -n; float u, v;
    planarUV(a, n, ts, u, v); wv(a, u, v, layer, lightN(n, ca)); planarUV(b, n, ts, u, v); wv(b, u, v, layer, lightN(n, cb)); planarUV(c, n, ts, u, v); wv(c, u, v, layer, lightN(n, cc));
}
static void sphere(vec3 c, float r, vec3 col, int seg = 6, float squash = 1) {
    int rings = tmax(3, seg / 2 + 1);
    for (int j = 0; j < rings; j++) for (int i = 0; i < seg; i++) {
        float t0 = PI * j / rings - PI / 2, t1 = PI * (j + 1) / rings - PI / 2, a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg;
        auto P_ = [&](float t, float a) { return c + V(cosf(t) * cosf(a) * r, sinf(t) * r * squash, cosf(t) * sinf(a) * r); };
        vec3 p00 = P_(t0, a0), p01 = P_(t0, a1), p10 = P_(t1, a0), p11 = P_(t1, a1);
        auto put = [&](vec3 p) { vec3 k = lightN(norm(p - c), col); wv(p, 0, 0, L_FLAT, k); };   // smooth: every corner faces straight out
        if (j > 0) { put(p00); put(p01); put(p11); } if (j < rings - 1) { put(p00); put(p11); put(p10); }
    }
}
static void shadowBlob(float x, float z, float r, float k) {
    float y = meshH(x, z) + 0.05f; vec3 col = mix(V(0.86f, 0.875f, 0.90f), V(0.50f, 0.53f, 0.61f), k), n = groundN(x, z);
    for (int i = 0; i < 8; i++) { float a0 = i * PI / 4, a1 = (i + 1) * PI / 4; vec3 p0 = V(x + cosf(a0) * r, 0, z + sinf(a0) * r), p1 = V(x + cosf(a1) * r, 0, z + sinf(a1) * r);
        p0.y = meshH(p0.x, p0.z) + 0.05f; p1.y = meshH(p1.x, p1.z) + 0.05f; faceTri(V(x, y, z), p0, p1, n, col); }
}

// ---------------------------------------------------------------- terrain (the mountains on the horizon are ranges.cpp and sky.frag)
// height, colour, normal, sunlight and surface kind per grid vertex, cached in a ring around you (only new rows get computed as you move)
struct TerrCell { int gx, gz; bool valid; u8 k; int ver; float h, vis, px; vec3 c, n; };   // px: where the middle of the run is
// and the slope beyond it, in bigger cells: 5 m to a few hundred metres out, then 15 m
struct FarCell { int gx, gz; bool valid, dens; float h, wood; vec3 n; }; static std::vector<FarCell> g_far[2];
static std::vector<TerrCell> g_terr(256 * 256);
// shadows follow the sun: every few degrees it moves, the snow is re-shaded a few hundred spots per frame
static vec3 g_shadeSun = { 0, 1, 0 }; static int g_shadeVer = 0, g_shadeBudget = 0;
static void clearCaveMesh();   // (drawcave.h)
static void clearCaches() { clearCaveMesh(); for (auto& t : g_terr) t.valid = false; for (auto& l : g_far) { l.resize(256 * 256); for (auto& c : l) c.valid = false; } for (auto& s : g_treeCache) s.valid = false; for (auto& s : g_bushCache) s.valid = false; for (auto& f : g_feat) f.valid = false; for (auto& o : g_over) o.valid = false; clearSites(); g_trkN = g_trkAt = 0; }
// how much of the sun something is blocking here, 0..1: trees and cabins throw a long soft shadow away from it, rocks a small one
static float shadeAt(float x, float z) {
    float open = 1, fl = tmax(0.05f, len(V(g_shadeSun.x, 0, g_shadeSun.z))); vec3 sd = V(-g_shadeSun.x / fl, 0, -g_shadeSun.z / fl); float tanE = tmax(0.12f, g_shadeSun.y / fl), LM = tanE < 0.45f ? 21.0f : 14.0f;   // long shadows when it's low
    auto cast = [&](float ox, float oz, float L, float w0, float w1, float k) {
        float rx = x - ox, rz = z - oz, a = rx * sd.x + rz * sd.z; if (a < -w0 || a > L) return; float b = fabsf(rx * sd.z - rz * sd.x), t = clampf(a / L, 0, 1), w = lerpf(w0, w1, t);
        open *= 1 - k * (1 - smooth(w * 0.5f, w + 1.4f, b)) * (1 - 0.6f * t * t); };
    forTrees(x, z, LM, [&](const Tree& t) { cast(t.x, t.z, tmin(LM, t.h * 0.85f / tanE), t.h * 0.2f + 0.5f, 0.4f, t.kind == 1 ? 0.3f : 0.7f); });
    forRocks(x, z, 5, [&](const Rock& r) { cast(r.x, r.z, r.s * 1.8f + 1, r.s * 1.1f, r.s * 0.6f, 0.6f); });
    int cz = (int)floorf(z / 70); for (int k = cz - 1; k <= cz + 1; k++) for (int cx = 0; cx < 2; cx++) { Cabin c; if (cabinAt(cx, k, c) && fabsf(c.x - x) < 14 && fabsf(c.z - z) < 14) cast(c.x, c.z, 9, 4.2f, 3.2f, 0.8f); }
    return 1 - open;
}
static const TerrCell& terr(int gx, int gz) {
    TerrCell& t = g_terr[((gz & 255) << 8) | (gx & 255)];
    if (!t.valid || t.gx != gx || t.gz != gz) {
        float x = gx * GC, z = gz * GC; t.valid = true; t.gx = gx; t.gz = gz; t.h = rawH(x, z);
        t.px = pathX(z); vec3 n = rawN(x, z); float adx = fabsf(x - t.px), ka = kickerAdd(x, z);
        vec3 base = adx < 16 ? V(1.0f, 1.0f, 1.0f) : mix(V(0.97f, 0.98f, 1.0f), V(0.84f, 0.89f, 0.98f), smooth(22, 40, adx));
        if (ka > 0.05f) base = V(0.90f, 0.94f, 1.0f);
        t.c = cmul(base, MT.snow);   // (world.frag carves the drifts and grooves, and shows rock where it's steep)
 t.n = n; t.ver = g_shadeVer - 1; t.k = iceAt(x, z) || caveIce(x, z) ? 3 : ka > 0.05f ? 2 : adx < 15 ? 1 : 0; g_shadeBudget++;
    }
    if (t.ver != g_shadeVer && g_shadeBudget > 0) { g_shadeBudget--; t.ver = g_shadeVer; t.vis = T_SHADOWS > 0 ? 1 - tmin(1.0f, shadeAt(gx * GC, gz * GC) * T_SHADOWS * 1.5f) : 1; }   // (in shadow only the blue of the sky is left)
    return t;
}
static float g_cullCos = 0.3f;
static FarCell& farCell(int lv, float cs, int gx, int gz) {
    FarCell& c = g_far[lv][((gz & 255) << 8) | (gx & 255)];
    if (!c.valid || c.gx != gx || c.gz != gz) { c.valid = true; c.dens = false; c.gx = gx; c.gz = gz; c.h = rawH(gx * cs, gz * cs); }
    return c;
}
static const FarCell& farFull(int lv, float cs, int gx, int gz) {   // with its slope and how wooded it is
    FarCell& c = farCell(lv, cs, gx, gz); if (c.dens) return c;
    float hx = farCell(lv, cs, gx - 1, gz).h - farCell(lv, cs, gx + 1, gz).h, hz = farCell(lv, cs, gx, gz - 1).h - farCell(lv, cs, gx, gz + 1).h;
    c.dens = true; c.n = norm(V(hx, 2 * cs, hz)); c.wood = clampf(forestP(gx * cs, gz * cs), 0, 1); return c;
}
static void drawFarSlope(const Cam& cam, vec3 fh, bool cull) {
    const float R0 = VIEWR - 9, SPLIT = 420, R1 = 860, ts = 1.0f / 6.0f; g_kind = K_SNOW;
    for (int lv = 0; lv < 2; lv++) {
        const bool deep = deepIn(cam.eye.z); if (deep && lv) break; const float cs = lv ? GC * 6 : GC * 2, in = lv ? SPLIT - 22 : R0, out = lv ? R1 : SPLIT; const int M = (int)(out / cs) + 1, cx = (int)floorf(cam.eye.x / cs), cz = (int)floorf(cam.eye.z / cs);
        for (int j = -M; j <= M; j++) { const float px = deep ? pathX((cz + j + 0.5f) * cs) : 0; for (int i = -M; i <= M; i++) {
            if (deep && fabsf((cx + i + 0.5f) * cs - px) > 48) continue; float rx = (cx + i + 0.5f) * cs - cam.eye.x, rz = (cz + j + 0.5f) * cs - cam.eye.z, d2 = rx * rx + rz * rz; if (d2 > out * out || d2 < in * in) continue;
            float d = sqrtf(d2); if (cull && (rx * fh.x + rz * fh.z) / d < g_cullCos - cs * 1.5f / d) continue;
            int gx = cx + i, gz = cz + j; const FarCell &A = farFull(lv, cs, gx, gz), &B = farFull(lv, cs, gx + 1, gz), &C = farFull(lv, cs, gx, gz + 1), &D = farFull(lv, cs, gx + 1, gz + 1);
            const float sink = d < in + 26 ? (lv ? 1.6f : 0.5f) : 0.0f, woods = smooth(T_FARR - 90, T_FARR - 5, d);   // tucked under the finer ground where they meet; past the last tree the ground itself turns to forest
            auto mk = [&](const FarCell& c, int x, int z) { vec3 p = V(x * cs, c.h - sink, z * cs); return mkv(p, p.x * ts, p.z * ts, L_POWDER, mix(cmul(V(0.96f, 0.975f, 1.0f), MT.snow), cmul(V(0.13f, 0.20f, 0.19f), MT.fir), c.wood * woods * 0.92f), 1 - 0.55f * c.wood * T_SHADOWS / 0.6f, c.n, K_SNOW); };
            quadv(mk(A, gx, gz), mk(B, gx + 1, gz), mk(D, gx + 1, gz + 1), mk(C, gx, gz + 1));
        } }
    }
}
static void drawTerrain(const Cam& cam) {
    for (auto& d : g_terrDirty) for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) { int gx = (int)floorf(d.x / GC) + i, gz = (int)floorf(d.z / GC) + j; TerrCell& t = g_terr[((gz & 255) << 8) | (gx & 255)]; if (t.gx == gx && t.gz == gz) t.valid = false; }
    g_terrDirty.clear();   // (a tree came down: its shadow goes with it)
    if (dot(g_shadeSun, g_sun) < 0.9990f) { g_shadeSun = g_sun; g_shadeVer++; }
    g_shadeBudget = 700; g_kind = K_SNOW;
    const int N = (int)(VIEWR * 2 / GC);
    int gx0 = (int)floorf(cam.eye.x / GC) - N / 2, gz0 = (int)floorf(cam.eye.z / GC) - N / 2;
    vec3 fh = flatv(cam.f); float fl = len(fh); bool cull = fl > 0.35f; if (cull) fh = fh * (1.0f / fl);
    float R2 = VIEWR * VIEWR; const float ts = 1.0f / 6.0f;
    const bool deep = deepIn(cam.eye.z);   // (inside the hollow glacier only the floor of the cave is there to be seen)
    gatherMelts(cam.eye.z - 60, cam.eye.z + VIEWR); std::vector<Melt> melt; auto sag = [&](float x, float z) { float m = 0; for (auto& q : melt) m = tmax(m, meltAt(q, x, z)); return m; };   // (the ground gives way under lava)
    for (int j = 0; j < N; j++) { { const float zr = (gz0 + j) * GC; melt.clear(); for (auto& q : g_melts) if (q.z1 > zr && q.z0 < zr + GC) melt.push_back(q); } const float px = deep ? pathX((gz0 + j) * GC) : 0; for (int i = 0; i < N; i++) {
        if (deep && fabsf((gx0 + i) * GC - px) > 45) continue; float x0 = (gx0 + i) * GC, z0 = (gz0 + j) * GC, rx = x0 + GC * 0.5f - cam.eye.x, rz = z0 + GC * 0.5f - cam.eye.z, d2 = rx * rx + rz * rz;
        if (d2 > R2) continue;
        if (cull && d2 > 900) { float d = sqrtf(d2); if ((rx * fh.x + rz * fh.z) / d < g_cullCos - 4.0f / d) continue; }
        const TerrCell &A = terr(gx0 + i, gz0 + j), &B = terr(gx0 + i + 1, gz0 + j), &Cc = terr(gx0 + i, gz0 + j + 1), &D = terr(gx0 + i + 1, gz0 + j + 1);
        int k = tmax(tmax(A.k, B.k), tmax(Cc.k, D.k)); int layer = k == 3 ? L_FLAT : k == 2 ? L_PACKED : k == 1 ? L_CORD : L_POWDER;
        vec3 pa = V(x0, A.h, z0), pb = V(x0 + GC, B.h, z0), pc = V(x0, Cc.h, z0 + GC), pd = V(x0 + GC, D.h, z0 + GC);
        if (!melt.empty() && fabsf(x0 - A.px) < 60) { pa.y -= sag(pa.x, pa.z); pb.y -= sag(pb.x, pb.z); pc.y -= sag(pc.x, pc.z); pd.y -= sag(pd.x, pd.z); }
        auto mk = [&](vec3 p, const TerrCell& t) { return mkv(p, (k == 1 ? p.x - t.px : p.x) * ts, p.z * ts, layer, t.c, t.vis, t.n, K_SNOW); };   // (the groomer follows the run)
        quadv(mk(pa, A), mk(pb, B), mk(pd, D), mk(pc, Cc));
    } }
    drawFarSlope(cam, fh, cull);
}

#include "models.h"   // people, monsters, guns

// ---------------------------------------------------------------- forest and things
static int g_char = 0;   // the tree being drawn is on fire (1) or burnt out (2)
static void drawTree(const Tree& t, float dist) {
    if (g_char == 2) {   // a black pole and what's left of its branches
        const vec3 b = V(t.x, t.y - 0.5f, t.z), c = V(0.09f, 0.08f, 0.08f); u32 s = t.id; const float rot = rnd01(s) * 6.28f; { const float lx = (rnd01(s) - 0.5f) * t.h * 0.05f, h = t.h * (0.70f + 0.25f * rnd01(s)); Knot k[4] = { { b, t.r * 1.0f, t.r * 1.0f }, { b + V(lx * 0.2f, h * 0.10f, 0), t.r * 0.68f, t.r * 0.68f }, { b + V(lx, h * 0.6f, 0), t.r * 0.40f, t.r * 0.40f }, { b + V(lx * 0.7f, h, 0), t.r * 0.06f, t.r * 0.06f } }; limb(k, 4, V(1, 0, 0), c, L_BARK, 0.6f, dist < 60 ? 6 : 4); }
        for (int i = 0, n = dist < 60 ? 11 : 6; i < n; i++) { const float y = t.h * (0.22f + 0.58f * i / n), a = rot + i * 2.4f, l = t.h * (0.16f - 0.10f * i / n) * (0.6f + 0.5f * rnd01(s)); const vec3 p = b + V(0, y, 0); beam(p, p + V(cosf(a) * l, l * 0.15f, sinf(a) * l), 0.045f, c, L_BARK); }
        return;
    }
    float h = t.h; vec3 b = V(t.x, t.y - 0.5f, t.z); u32 s = t.id; float rot = rnd01(s) * 6.28f;
    int sides;
    vec3 bark = V(0.40f, 0.29f, 0.20f);
    if (t.kind == 1) {   // a dead birch: pale trunk and a few bare branches
        vec3 pale = V(0.86f, 0.84f, 0.78f);
        beam(b, b + V(0, h * 0.85f, 0), t.r * 0.8f, pale, L_BARK);
        for (int i = 0; i < 4; i++) { float y = h * (0.35f + i * 0.13f), a = rot + i * 2.1f; vec3 p = b + V(0, y, 0); beam(p, p + V(cosf(a) * h * 0.18f, h * 0.12f, sinf(a) * h * 0.18f), 0.06f, pale * 0.9f, L_BARK); }
        return;
    }
    // a fir: whorls of boughs (the L_FIR texture, cut out along its needles) hanging one over the other up the trunk
    if (dist < 130) { vec3 top = b + V(0, h * 0.55f, 0); for (int i = 0; i < 5; i++) { float a0 = rot + 2 * PI * i / 5, a1 = rot + 2 * PI * (i + 1) / 5; vec3 o0 = V(cosf(a0), 0, sinf(a0)) * t.r, o1 = V(cosf(a1), 0, sinf(a1)) * t.r;
        litTri(b + o0, b + o1, top + o1 * 0.45f, bark, L_BARK, 0.6f); litTri(b + o0, top + o1 * 0.45f, top + o0 * 0.45f, bark, L_BARK, 0.6f); } }
    const int tiers = dist < 42 ? 8 : dist < 100 ? 6 : dist < VIEWR ? 4 : 3; sides = dist < 42 ? 7 : dist < 100 ? 6 : dist < VIEWR ? 5 : 4;
    const float shade = 0.82f + 0.30f * rnd01(s), warm = rnd01(s) * 0.10f, slim = 0.88f + 0.24f * rnd01(s); const vec3 tint = g_char ? V(0.30f, 0.17f, 0.10f) : cmul(V(shade * (0.95f + warm), shade, shade * (1.0f - warm)), mix(V(1, 1, 1), MT.fir, 0.55f + 0.45f * rnd01(s))), deep = tint * 0.62f;
    float cs[9], sn[9]; for (int i = 0; i <= sides; i++) { float a = rot + 2 * PI * i / sides; cs[i] = cosf(a); sn[i] = sinf(a); }
    for (int k = 0; k < tiers; k++) {
        const float f = (float)k / tiers, tw = k * 2.4f + rot, ct = cosf(tw), st = sinf(tw), y0 = h * (0.11f + 0.81f * f), y1 = k == tiers - 1 ? h * 1.03f : y0 + h * (1.55f / tiers) * (1 - 0.30f * f), r = h * slim * (0.26f * powf(1 - f, 0.80f) + 0.030f), ri = r * 0.10f;
        const float us = k * 0.37f, du = (k > tiers / 2 ? 1.0f : 2.0f) / sides; float rr[9]; for (int i = 0; i < sides; i++) rr[i] = r * (0.86f + 0.28f * h01((int)t.id + i, k, 77)); rr[sides] = rr[0];
        const vec3 md = mix(deep, tint, 0.7f); WV E[9], M[9], T[9];   // the rim, the bend and the top of each bough
        for (int i = 0; i <= sides; i++) {
            const vec3 d = V(cs[i] * ct - sn[i] * st, 0, sn[i] * ct + cs[i] * st), n = V(d.x * 0.8f, 0.6f, d.z * 0.8f); const float u = us + i * du;
            E[i] = mkv(b + d * rr[i] + V(0, y0 - (i % sides & 1 ? 0.10f : 0.02f) * r, 0), u, 0.99f, L_FIR, tint, 1, n, K_FIR);
            if (dist < VIEWR) T[i] = mkv(b + d * ri + V(0, y1, 0), u, 0.04f, L_FIR, deep, 0.38f, n, K_FIR);
            if (dist < 42) M[i] = mkv(b + d * (rr[i] * 0.60f) + V(0, lerpf(y0, y1, 0.50f), 0), u, 0.52f, L_FIR, md, 0.8f, n, K_FIR);   // close up the boughs bend: out from the trunk, then down under their snow
        }
        if (dist >= VIEWR) { WV top = mkv(b + V(0, y1, 0), us + sides * du * 0.5f, 0.12f, L_FIR, deep, 0.5f, V(0, 1, 0), K_FIR), *o = wvGrow(3 * sides); for (int i = 0; i < sides; i++) { *o++ = E[i]; *o++ = E[i + 1]; top.u = us + (i + 0.5f) * du; *o++ = top; } }
        else if (dist < 42) for (int i = 0; i < sides; i++) { quadv(E[i], E[i + 1], M[i + 1], M[i]); quadv(M[i], M[i + 1], T[i + 1], T[i]); }
        else for (int i = 0; i < sides; i++) quadv(E[i], E[i + 1], T[i + 1], T[i]);
    }
}
// a boulder: a ball split along a dozen random planes, which leaves the flat faces and hard edges of broken rock (world.frag snows on it)
static void boulder(vec3 c, float R, float squash, u32 s, bool fine, vec3 col) {
    const int NP = 12, seg = fine ? 14 : 9, rings = fine ? 9 : 6; vec3 pn[NP]; float ph[NP];
    for (int i = 0; i < NP; i++) { float y = rnd01(s) * 1.7f - 0.7f, a = rnd01(s) * 6.28f, q = sqrtf(tmax(0.0f, 1 - y * y)); pn[i] = V(cosf(a) * q, y, sinf(a) * q); ph[i] = 0.60f + 0.36f * rnd01(s); }
    float rot = rnd01(s) * 6.28f; vec3 p[10][15];
    for (int j = 0; j <= rings; j++) for (int i = 0; i <= seg; i++) { float t = PI * j / rings - PI / 2, a = rot + 2 * PI * (i % seg) / seg; vec3 d = V(cosf(t) * cosf(a), sinf(t), cosf(t) * sinf(a)); float r = 1.04f; for (int k = 0; k < NP; k++) { float q = dot(d, pn[k]); if (q > 0.05f) r = tmin(r, ph[k] / q); } d = d * (r * R); d.y *= squash; p[j][i] = c + d; }
    for (int j = 1; j < rings; j++) for (int i = 0; i < seg; i++) { litTri(p[j][i], p[j][i + 1], p[j + 1][i + 1], col, L_ROCK, 0.45f); if (j < rings - 1) litTri(p[j][i], p[j + 1][i + 1], p[j + 1][i], col, L_ROCK, 0.45f); }
}
static void drawRock(const Rock& r, float dist) {
    u32 s = r.id; float a = rnd01(s) * 6.28f, g = 0.50f + 0.14f * rnd01(s); vec3 col = cmul(V(g * 1.02f, g * 0.99f, g), MT.rock);
    boulder(V(r.x, r.y + r.s * 0.18f, r.z), r.s * 1.02f, 0.86f, s, dist < 45, col);
    if (r.s > 1.1f || rnd01(s) < 0.4f) { vec3 o = V(r.x + cosf(a) * r.s * 0.85f, 0, r.z + sinf(a) * r.s * 0.85f); o.y = groundH(o.x, o.z) + r.s * 0.05f; boulder(o, r.s * 0.42f, 0.8f, s ^ 0x5bd1u, false, col * 0.94f); }   // a piece that came off it
}
static void drawSnowman(const Snowman& m) {
    vec3 b = V(m.x, m.y, m.z), w = V(0.98f, 0.99f, 1.0f); vec3 to = V(pathX(m.z) - m.x, 0, -6); vec3 f = norm(to), r = V(f.z, 0, -f.x);
    sphere(b + V(0, 0.45f, 0), 0.55f, w, 12, 0.92f); sphere(b + V(0, 1.15f, 0), 0.40f, w, 12, 0.94f); sphere(b + V(0, 1.68f, 0), 0.28f, w, 10);
    for (int i = 0; i < 3; i++) sphere(b + V(0, 0.98f + i * 0.17f, 0) + f * (0.385f - 0.02f * fabsf(i - 1.0f)), 0.035f, V(0.06f, 0.06f, 0.07f), 5);   // coal buttons
    beam(b + V(0, 1.68f, 0) + f * 0.25f, b + V(0, 1.66f, 0) + f * 0.5f, 0.035f, V(1.0f, 0.45f, 0.05f));
    obox(b + V(0, 1.76f, 0) + f * 0.25f + r * 0.1f, r * 0.03f, V(0, 0.03f, 0), f * 0.02f, V(0.05f, 0.05f, 0.05f)); obox(b + V(0, 1.76f, 0) + f * 0.25f - r * 0.1f, r * 0.03f, V(0, 0.03f, 0), f * 0.02f, V(0.05f, 0.05f, 0.05f));
    const Ring hat[] = { { 1.84f, 0, 0.33f, 0.33f }, { 1.88f, 0, 0.33f, 0.33f }, { 1.885f, 0, 0.20f, 0.20f }, { 2.16f, 0, 0.225f, 0.225f } }, band[] = { { 1.89f, 0, 0.212f, 0.212f }, { 1.95f, 0, 0.216f, 0.216f } };
    loft(b, r, f, V(0, 1, 0), hat, 4, V(0.08f, 0.08f, 0.10f), L_FLAT, 1, 10); loft(b, r, f, V(0, 1, 0), band, 2, V(0.75f, 0.12f, 0.12f), L_FLAT, 1, 10);
    beam(b + V(0, 1.25f, 0) + r * 0.35f, b + V(0, 1.6f, 0) + r * 0.95f, 0.03f, V(0.35f, 0.24f, 0.15f)); beam(b + V(0, 1.25f, 0) - r * 0.35f, b + V(0, 1.5f, 0) - r * 0.95f, 0.03f, V(0.35f, 0.24f, 0.15f));
    obox(b + V(0, 1.42f, 0) + f * 0.3f, r * 0.32f, V(0, 0.05f, 0), f * 0.08f, V(0.85f, 0.1f, 0.12f));   // scarf
}
static void drawCabin(const Cabin& c) {
    vec3 b = V(c.x, c.y, c.z), wood = V(0.66f, 0.43f, 0.26f), roofC = V(0.34f, 0.22f, 0.15f), snow = V(0.90f, 0.915f, 0.94f);
    obox(b + V(0, 1.45f, 0), V(c.hw, 0, 0), V(0, 1.85f, 0), V(0, 0, c.hd), wood, L_LOG, 0.5f); obox(b + V(0, -0.45f, 0), V(c.hw + 0.12f, 0, 0), V(0, 0.62f, 0), V(0, 0, c.hd + 0.12f), V(0.52f, 0.50f, 0.50f), L_ROCK, 0.6f);   // log walls on a stone footing
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) for (int i = 0; i < 6; i++) { vec3 q = b + V(sx * c.hw, 0.45f + i * 0.5f, sz * c.hd); beam(q - V(0.28f, 0, 0), q + V(0.28f, 0, 0), 0.11f, wood * 0.85f); beam(q + V(0, 0.25f, -0.28f), q + V(0, 0.25f, 0.28f), 0.11f, wood * 0.95f); }   // crossed log ends at the corners
    float ry = c.y + 3.3f; vec3 r0 = V(c.x - c.hw - 0.6f, ry, c.z - c.hd - 0.5f), r1 = V(c.x + c.hw + 0.6f, ry, c.z - c.hd - 0.5f), r2 = V(c.x + c.hw + 0.6f, ry, c.z + c.hd + 0.5f), r3 = V(c.x - c.hw - 0.6f, ry, c.z + c.hd + 0.5f);
    vec3 rid0 = V(c.x, ry + 2.2f, c.z - c.hd - 0.5f), rid1 = V(c.x, ry + 2.2f, c.z + c.hd + 0.5f);
    for (int k = -1; k <= 1; k += 2) {   // two planked slopes, each under a deep, soft-edged blanket of snow
        vec3 e = k < 0 ? (r0 + r3) * 0.5f : (r1 + r2) * 0.5f, t = (rid0 + rid1) * 0.5f, m = (e + t) * 0.5f, Xs = (t - e) * 0.5f, n = norm(V(k * 2.2f, c.hw + 0.6f, 0)), Zs = V(0, 0, c.hd + 0.5f);
        obox(m - n * 0.09f, Xs, n * 0.09f, Zs, roofC, L_WOOD, 0.5f); rbox(m + n * 0.17f + Xs * 0.02f, Xs * 0.99f, n * 0.19f, Zs * 0.985f, snow, L_POWDER, 0.5f, 10, 0.8f);
    }
    rbox((rid0 + rid1) * 0.5f + V(0, 0.16f, 0), V(0.42f, 0, 0), V(0, 0.22f, 0), V(0, 0, c.hd + 0.45f), snow, L_POWDER, 0.5f, 10, 0.8f);
    litTri(V(c.x - c.hw, ry, c.z - c.hd), V(c.x + c.hw, ry, c.z - c.hd), V(c.x, ry + 2.0f, c.z - c.hd), wood, L_LOG); litTri(V(c.x - c.hw, ry, c.z + c.hd), V(c.x + c.hw, ry, c.z + c.hd), V(c.x, ry + 2.0f, c.z + c.hd), wood, L_LOG);
    float side = (pathX(c.z) > c.x) ? 1.0f : -1.0f;
    {   vec3 win = g_lamps > 0.3f ? mix(V(1.0f, 0.70f, 0.32f), V(1.9f, 1.25f, 0.5f), g_lamps) : V(1.0f, 0.82f, 0.4f);   // somebody's home
        obox(b + V(side * (c.hw + 0.02f), 1.9f, -1.2f), V(0.03f, 0, 0), V(0, 0.45f, 0), V(0, 0, 0.55f), win);
        obox(b + V(side * (c.hw + 0.02f), 1.9f, 1.4f), V(0.03f, 0, 0), V(0, 0.45f, 0), V(0, 0, 0.55f), win);
        if (g_lamps > 0) addLight(b + V(side * (c.hw + 1.6f), 1.7f, 0.1f), 11, V(1.0f, 0.62f, 0.26f) * (1.15f * g_lamps * T_LAMPX)); }
    obox(b + V(side * (c.hw + 0.02f), 1.0f, 0.1f), V(0.04f, 0, 0), V(0, 1.0f, 0), V(0, 0, 0.5f), V(0.3f, 0.18f, 0.1f));
    obox(b + V(-1.2f, 5.0f, 0.8f), V(0.3f, 0, 0), V(0, 0.9f, 0), V(0, 0, 0.3f), V(0.5f, 0.45f, 0.45f), L_ROCK);
    vec3 trim = V(0.88f, 0.84f, 0.76f), eave = b + V(side * (c.hw + 0.6f), 3.05f, 0); float fx = side * (c.hw + 0.05f);
    for (int w = 0; w < 2; w++) { float wz = w ? 1.4f : -1.2f;   // window frames and shutters
        obox(b + V(fx, 1.9f, wz), V(0.03f, 0, 0), V(0, 0.45f, 0), V(0, 0, 0.03f), trim); obox(b + V(fx, 1.9f, wz), V(0.03f, 0, 0), V(0, 0.03f, 0), V(0, 0, 0.55f), trim); obox(b + V(fx, 1.42f, wz), V(0.09f, 0, 0), V(0, 0.05f, 0), V(0, 0, 0.65f), V(0.97f, 0.98f, 1.0f));
        for (int s = -1; s <= 1; s += 2) obox(b + V(fx, 1.9f, wz + s * 0.72f), V(0.03f, 0, 0), V(0, 0.47f, 0), V(0, 0, 0.14f), V(0.18f, 0.36f, 0.28f)); }
    u32 h = hash2((int)c.x, (int)c.z, 71);
    for (int i = 0; i < 14; i++) { float iz = -c.hd + 0.2f + i * (2 * c.hd - 0.4f) / 13, l = 0.15f + 0.45f * rnd01(h); litTri(eave + V(0, 0, iz - 0.05f), eave + V(0, 0, iz + 0.05f), eave + V(0, -l, iz), V(0.80f, 0.90f, 1.0f)); }   // icicles
    for (int r = 0; r < 3; r++) for (int i = 0; i < 6 - r; i++) { vec3 e = b + V(side * (c.hw + 0.35f), 0.2f + r * 0.22f, 2.1f + (i + r * 0.5f) * 0.24f); obox(e, V(0.3f, 0, 0), V(0, 0.1f, 0), V(0, 0, 0.1f), i & 1 ? V(0.62f, 0.45f, 0.28f) : V(0.52f, 0.36f, 0.22f), L_BARK); }   // a woodpile
    for (int i = 0; i < 2; i++) beam(b + V(side * (c.hw + 0.5f), -0.1f, -2.6f - i * 0.2f), b + V(side * (c.hw + 0.08f), 1.8f, -2.6f - i * 0.2f), 0.04f, i ? V(0.95f, 0.75f, 0.1f) : V(0.85f, 0.15f, 0.12f));   // skis against the wall
}
static void drawChimneySmoke(const Cabin& c, float t, const Cam& cam) {
    float ph0 = h01((int)c.x, (int)c.z, 72); for (int i = 0; i < 9; i++) {
        float n = t * 0.22f + ph0 + i / 9.0f, u = n - floorf(n); vec3 p = V(c.x - 1.2f + u * u * 5 + sinf(n * 5 + i) * 0.25f * u, c.y + 6.0f + u * 6.5f, c.z + 0.8f + u * 1.6f);
        float g = 0.72f + 0.14f * u; bill(p, (0.16f + 0.75f * u) * (1 - u * u * u), V(g, g, g * 1.03f), cam.r, cam.u); }
}
// ---------------------------------------------------------------- gates, rails, bend boards, undergrowth, tracks, birds, village lights
static void drawFeature(const Feature& f, vec3 eye, float t) {
    int next = -1; if (g_course.k == f.k || P.pos.z < (f.k + 1) * FSEG) for (int i = f.nGate - 1; i >= 0; i--) if (f.g[i].z > P.pos.z) next = i;
    for (int i = 0; i < f.nGate; i++) {
        const Gate& g = f.g[i]; if (len(V(g.x - eye.x, 0, g.z - eye.z)) > VIEWR) continue; int st = g_course.k == f.k ? g_course.st[i] : 0;
        vec3 col = st == 1 ? V(0.2f, 0.9f, 0.35f) : st == 2 ? V(0.35f, 0.33f, 0.36f) : (i & 1) ? V(0.12f, 0.32f, 1.0f) : V(1.0f, 0.14f, 0.1f); if (i == next) col = col * (1.25f + 0.25f * sinf(t * 9));
        Shine sh(g_lamps > 0.05f ? 0.35f + 0.9f * g_lamps : 0.0f);   // lit from inside after dark
        if (g_lamps > 0.05f) for (int s = -1; s <= 1; s += 2) addLight(V(g.x + s * (GATEW + 0.75f), groundH(g.x + s * GATEW, g.z) + 1.5f, g.z - 0.6f), 8, col * (0.8f * g_lamps * T_LAMPX));
        for (int s = -1; s <= 1; s += 2) {
            float x0 = g.x + s * GATEW, x1 = x0 + s * 1.5f, y0 = groundH(x0, g.z), y1 = groundH(x1, g.z), wob = st == 1 ? sinf(t * 22 + s) * 0.12f * expf(-(tmax(0.0f, g_course.t)) * 1.5f) : 0;   // they shiver as you go by
            vec3 a = V(x0, y0, g.z), b = V(x1, y1, g.z), ta = a + V(wob, 2.6f, wob), tb = b + V(wob, 2.6f, wob), dn = V(0, -1.3f, 0);
            beam(a - V(0, 0.2f, 0), ta, 0.07f, col); beam(b - V(0, 0.2f, 0), tb, 0.07f, col);
            flatTri(ta, tb, tb + dn, col * 0.95f); flatTri(ta, tb + dn, ta + dn, col * 0.95f);
            vec3 z = V(0, 0, -0.02f), w0 = mix(ta, ta + dn, 0.4f) + z, w1 = mix(tb, tb + dn, 0.4f) + z, h = V(0, -0.26f, 0); flatTri(w0, w1, w1 + h, V(1, 1, 1)); flatTri(w0, w1 + h, w0 + h, V(1, 1, 1));   // a white band across the panel
        }
    }
    for (int i = 0; i < f.nRail; i++) {
        const Rail& r = f.r[i]; float d = len(V(r.x + r.dx * r.len / 2 - eye.x, 0, r.z + r.dz * r.len / 2 - eye.z)); if (d > VIEWR + r.len / 2) continue;
        vec3 steel = V(0.62f, 0.70f, 0.80f), paint = (r.id & 1) ? V(0.95f, 0.30f, 0.55f) : V(0.15f, 0.65f, 0.85f), sd = V(r.dz, 0, -r.dx); int n = (int)(r.len / 2); vec3 lp;
        const float neon = g_lamps > 0.05f ? 0.35f + 1.3f * g_lamps : 0.0f;   // a neon tube runs under the rail at night
        if (neon > 0) for (float u = 2; u < r.len; u += 7) addLight(V(r.x + r.dx * u, railY(r, u) - 0.1f, r.z + r.dz * u), 7, paint * (0.9f * g_lamps * T_LAMPX));
        for (int k = 0; k <= n; k++) { float u = r.len * k / n; vec3 p = V(r.x + r.dx * u, railY(r, u) - 0.06f, r.z + r.dz * u);
            if (k) { beam(lp, p, 0.06f, u < 5.5f || u > r.len - 1.5f ? V(1.0f, 0.75f, 0.1f) : steel); Shine sh(neon); beam(lp - V(0, 0.13f, 0), p - V(0, 0.13f, 0), 0.035f, paint); }
            if (k % 2 == 0 && k) { float gy = groundH(p.x, p.z) - 0.2f; beam(V(p.x, gy, p.z), p, 0.045f, paint); if (d < 90) beam(V(p.x, gy + 0.22f, p.z) - sd * 0.35f, V(p.x, gy + 0.22f, p.z) + sd * 0.35f, 0.03f, paint); }
            lp = p; }
        for (int s = -1; s <= 1; s += 2) { vec3 b = V(r.x, 0, r.z) + sd * (s * 1.3f); b.y = groundH(b.x, b.z); beam(b, b + V(0, 2.4f, 0), 0.06f, V(1.0f, 0.75f, 0.1f)); flatTri(b + V(0, 2.4f, 0), b + V(0, 1.5f, 0), b + V(0, 1.95f, 0) + sd * (s * 1.1f), paint); }   // two pennants mark the way on
    }
}
static void drawSign(const Sign& s) {
    vec3 b = V(s.x, s.y, s.z), X = V(1, 0, 0), Y = V(0, 1, 0), c = b + Y * 1.35f; for (int k = -1; k <= 1; k += 2) beam(b + X * (0.6f * k) - Y * 0.3f, b + X * (0.6f * k) + Y * 1.8f, 0.05f, V(0.45f, 0.33f, 0.22f), L_WOOD);
    obox(c, X * 0.95f, Y * 0.42f, V(0, 0, 0.04f), V(1.0f, 0.78f, 0.1f)); obox(c + Y * 0.46f, X * 0.98f, Y * 0.05f, V(0, 0, 0.09f), V(0.97f, 0.98f, 1.0f));
    float d = -s.side; for (int k = -1; k <= 1; k++) { vec3 o = c + X * (0.55f * k) - V(0, 0, 0.06f), tip = o + X * (0.2f * d);   // three black chevrons
        for (int v = -1; v <= 1; v += 2) { vec3 e = o + Y * (0.3f * v) - X * (0.12f * d), w = X * (0.17f * d); flatTri(tip, e, e - w, V(0.06f, 0.06f, 0.07f)); flatTri(tip, e - w, tip - w, V(0.06f, 0.06f, 0.07f)); } }
}
static void drawBush(const Bush& b, float d) {
    u32 r = b.id | 1u; vec3 o = V(b.x, b.y - 0.08f, b.z), snow = V(0.95f, 0.97f, 1.0f); float rot = rnd01(r) * 6.28f;
    if (b.kind == 0) { float h = 1.25f * b.s, g = 0.85f + 0.3f * rnd01(r); int tiers = d < 40 ? 4 : 2;   // a little fir, same boughs as the big ones
        auto put = [&](vec3 p, float a, float u, float v, float c, float vis) { g_kind = K_FIR; g_nrm = norm(V(cosf(a), 0.8f, sinf(a))); wv(p, u, v, L_FIR, V(c, c, c), vis); };
        for (int k = 0; k < tiers; k++) { float f = (float)k / tiers, y0 = h * (0.04f + 0.80f * f), y1 = k == tiers - 1 ? h : y0 + h * 1.5f / tiers, R = h * (0.36f * (1 - f) + 0.05f);
            for (int i = 0; i < 5; i++) { float a0 = rot + k + 2 * PI * i / 5, a1 = rot + k + 2 * PI * (i + 1) / 5; put(o + V(cosf(a0) * R, y0, sinf(a0) * R), a0, i * 0.2f, 0.98f, g, 1); put(o + V(cosf(a1) * R, y0, sinf(a1) * R), a1, (i + 1) * 0.2f, 0.98f, g, 1); put(o + V(0, y1, 0), a0, (i + 0.5f) * 0.2f, 0.12f, g * 0.7f, 0.6f); } } }
    else if (b.kind == 1) { vec3 c = V(0.33f, 0.24f, 0.18f); int n = d < 40 ? 9 : 5; for (int i = 0; i < n; i++) { float a = rot + i * 2.4f, l = (0.45f + 0.55f * rnd01(r)) * b.s, s = 0.3f + 0.4f * rnd01(r); vec3 tip = o + V(cosf(a) * l * s, l, sinf(a) * l * s), w = V(-sinf(a), 0, cosf(a)) * 0.022f; flatTri(o - w, o + w, tip, c * (0.8f + 0.4f * rnd01(r)));
            if (d < 30) { vec3 m = mix(o, tip, 0.55f); flatTri(m - w * 0.6f, m + w * 0.6f, m + V(cosf(a + 1) * l * 0.25f, l * 0.3f, sinf(a + 1) * l * 0.25f), c); } } }
    else if (b.kind == 2) { int n = d < 40 ? 11 : 6; for (int i = 0; i < n; i++) { float a = rot + i * 2.4f, l = (0.25f + 0.35f * rnd01(r)) * b.s; vec3 q = o + V(cosf(a) * 0.12f, 0, sinf(a) * 0.12f), w = V(-sinf(a), 0, cosf(a)) * 0.02f; flatTri(q - w, q + w, q + V(cosf(a) * l * 0.5f, l, sinf(a) * l * 0.5f), mix(V(0.62f, 0.52f, 0.30f), V(0.78f, 0.70f, 0.48f), rnd01(r))); } }
    else { float R = 0.24f * b.s + 0.05f; beam(o - V(0, 0.2f, 0), o + V(0, 0.4f, 0), R, V(0.38f, 0.27f, 0.18f), L_BARK); obox(o + V(0, 0.43f, 0), V(R * 1.05f, 0, 0), V(0, 0.07f, 0), V(0, 0, R * 1.05f), snow, L_POWDER); }
}
static void drawTracks(vec3 eye) {
    for (int i = 0; i < g_trkN; i++) {
        const Track& t = TRK[i]; float dx = t.b.x - eye.x, dz = t.b.z - eye.z; if (dx * dx + dz * dz > 95 * 95) continue; const vec3 c = V(0.62f, 0.67f, 0.77f);
        auto groove = [&](float off, float w) { vec3 a0 = t.a + t.sa * (off - w), a1 = t.a + t.sa * (off + w), b0 = t.b + t.sb * (off - w), b1 = t.b + t.sb * (off + w); faceTri(a0, a1, b1, t.n, c); faceTri(a0, b1, b0, t.n, c); };
        if (t.w > 0) groove(0, t.w); else { groove(-0.15f, 0.055f); groove(0.15f, 0.055f); }
    }
}
static void drawBirds(vec3 eye, float t) {   // crows, a loose flock wheeling over each stretch of the valley
    for (int k = (int)floorf(eye.z / 330) - 1; k <= (int)floorf(eye.z / 330) + 1; k++) {
        if (h01(k, 1, 671) > 0.75f) continue; float cz = (k + 0.5f) * 330, cx = pathX(cz) + (h01(k, 2, 671) - 0.5f) * 70, cy = groundH(cx, cz) + 30 + 14 * h01(k, 3, 671); int n = 5 + (int)(6 * h01(k, 4, 671));
        for (int i = 0; i < n; i++) { float w = 0.32f + 0.06f * h01(i, k, 672), a = t * w + i * 0.55f + k, R = 20 + 12 * h01(i, k, 673); vec3 p = V(cx + cosf(a) * R, cy + sinf(t * 0.6f + i * 1.7f) * 3 + i * 0.7f, cz + sinf(a) * R), f = V(-sinf(a), 0, cosf(a)), s = V(cosf(a), 0.35f, sinf(a));
            float fl = sinf(t * 9 + i * 2.1f) * clampf(sinf(t * 0.8f + i) * 2, 0, 1); vec3 c = V(0.09f, 0.09f, 0.11f), up = V(0, 0.55f * fl + 0.12f, 0);   // a few beats, then a glide
            flatTri(p + f * 0.45f, p - f * 0.55f, p + V(0, 0.1f, 0), c); flatTri(p + f * 0.2f, p - f * 0.2f, p + s * 0.95f + up, c); flatTri(p + f * 0.2f, p - f * 0.2f, p - s * 0.95f + up, c); }
    }
}
static void drawBulbs(vec3 eye, float t) {   // strings of coloured lights across the run through the village
    static const vec3 C[4] = { { 2.2f, 0.5f, 0.35f }, { 2.0f, 1.6f, 0.5f }, { 0.4f, 1.9f, 0.7f }, { 0.5f, 1.0f, 2.3f } };
    for (int k = (int)floorf((eye.z - VIEWR) / LAMPS); k <= (int)floorf((eye.z + VIEWR) / LAMPS); k++) { Lamp a, b; if (!lampAt(k, -1, a) || !lampAt(k, 1, b) || len(V(a.x - eye.x, 0, a.z - eye.z)) > VIEWR * 0.85f) continue;
        vec3 p0 = V(a.x, a.y + 4.2f, a.z), p1 = V(b.x, b.y + 4.2f, b.z), last = p0; const int N = 16;
        for (int i = 1; i <= N; i++) { float u = i / (float)N; vec3 p = mix(p0, p1, u) - V(0, 1.1f * 4 * u * (1 - u), 0); ribbon(last, p, 0.015f, V(0.1f, 0.1f, 0.12f), eye); if (i < N) { float tw = 0.75f + 0.25f * sinf(t * 2 + i * 1.9f + k); vec3 q = p - V(0, 0.12f, 0); obox(q, V(0.07f, 0, 0), V(0, 0.09f, 0), V(0, 0, 0.07f), C[(i + k) & 3] * tw);
                if (g_lamps > 0.05f && i % 4 == 0) addLight(q - V(0, 0.5f, 0), 9, C[(i + k) & 3] * (0.42f * tw * g_lamps * T_LAMPX)); } last = p; } }
}
static void drawLift(float z0, float z1, vec3 eye, float t) {
    int k0 = (int)floorf(z0 / PYL), k1 = (int)ceilf(z1 / PYL);
    vec3 metal = V(0.42f, 0.44f, 0.48f), cable = V(0.15f, 0.15f, 0.17f);
    auto top = [&](float z) { float x = liftX(z); return V(x, groundH(x, z) + PYLH, z); };
    for (int k = k0; k <= k1; k++) {
        float pz = k * PYL; vec3 tp = top(pz), bp = V(tp.x, tp.y - PYLH - 0.5f, tp.z); if (len(tp - eye) > VIEWR + 20) continue;
        beam(bp, tp, 0.35f, metal); obox(tp + V(0, 0.2f, 0), V(3.0f, 0, 0), V(0, 0.18f, 0), V(0, 0, 0.25f), V(0.85f, 0.25f, 0.1f));
        vec3 nt = top(pz + PYL);
        for (int s = -1; s <= 1; s += 2) { const vec3 o = V(2.7f * s, 0.3f, 0); for (int i = 0; i < 6; i++) { const vec3 a = mix(tp, nt, i / 6.0f) + o, b = mix(tp, nt, (i + 1) / 6.0f) + o; ribbon(a, b, tmax(0.03f, len((a + b) * 0.5f - eye) * 0.0024f), cable, eye); } }   // never thinner than a pixel
    }
    // chairs: up on the left cable, down on the right
    const float SP = 22, SPEED = 3.2f;
    for (int dir = 0; dir < 2; dir++) {
        float off = fmodf(t * SPEED * (dir ? 1.0f : -1.0f), SP); if (off < 0) off += SP;
        for (float z = floorf(z0 / SP) * SP + off; z < z1; z += SP) {
            int k = (int)floorf(z / PYL); float f = z / PYL - k; vec3 a = top(k * PYL), b2 = top((k + 1) * PYL); vec3 c = mix(a, b2, f) + V(dir ? 2.7f : -2.7f, 0.3f, 0);
            if (len(c - eye) > VIEWR) continue;
            vec3 seat = c - V(0, 2.4f, 0); beam(c, seat + V(0, 0.4f, 0), 0.04f, cable);
            obox(seat, V(0.7f, 0, 0), V(0, 0.06f, 0), V(0, 0, 0.3f), V(0.2f, 0.3f, 0.6f)); obox(seat + V(0, 0.35f, dir ? -0.3f : 0.3f), V(0.7f, 0, 0), V(0, 0.3f, 0), V(0, 0, 0.05f), V(0.2f, 0.3f, 0.6f));
            // people riding up (nobody rides down): each chair keeps its own two seats' worth
            if (dir || len(c - eye) > 130) continue; int id = (int)floorf((z + t * SPEED) / SP + 0.5f);
            for (int q = 0; q < 2; q++) { if (h01(id, q, 681) > 0.6f) continue; static const vec3 J[5] = { { 0.9f, 0.2f, 0.15f }, { 0.1f, 0.55f, 0.75f }, { 0.95f, 0.7f, 0.1f }, { 0.5f, 0.2f, 0.65f }, { 0.2f, 0.65f, 0.3f } };
                drawRider(seat + V(q ? 0.34f : -0.34f, 0.06f, 0), J[(int)(h01(id, q, 682) * 4.99f)], J[(id + q) & 3], sinf(t * 1.6f + id + q * 2) * 0.08f, len(c - eye) < 45); }
        }
    }
}
// ---------------------------------------------------------------- whatever crosses high over the run (world.h: Over)
static vec3 sagAt(vec3 a, vec3 b, float sag, float f) { return mix(a, b, f) - V(0, sag * 4 * f * (1 - f), 0); }
static void sagWire(vec3 a, vec3 b, float sag, float w, vec3 col, vec3 eye) {   // never thinner than about a pixel, so far wires don't flicker
    vec3 l = a; for (int i = 1; i <= 12; i++) { const vec3 p = sagAt(a, b, sag, i / 12.0f); ribbon(l, p, tmax(w, len((l + p) * 0.5f - eye) * 0.0024f), col, eye); l = p; } }
static void drawOver(const Over& o, vec3 eye, float t) {
    const vec3 Y = V(0, 1, 0), snow = V(0.95f, 0.97f, 1.0f), wire = V(0.10f, 0.10f, 0.12f), steel = V(0.42f, 0.44f, 0.48f); vec3 S[8], T[8], D[8];
    for (int i = 0; i < o.n; i++) { D[i] = norm(flatv(o.p[tmin(i + 1, o.n - 1)] - o.p[tmax(i - 1, 0)])); S[i] = V(D[i].z, 0, -D[i].x); T[i] = o.p[i] + Y * o.h[i]; }
    int mid = 0; for (int i = 0; i + 1 < o.n; i++) if (o.p[i].x < pathX(o.p[i].z)) mid = i;   // the span that goes over the run
    if (o.kind == OV_PHONE) {
        const vec3 wood = V(0.40f, 0.29f, 0.20f); static const float WX[6] = { -0.95f, -0.42f, 0.42f, 0.95f, -0.80f, 0.80f }, WY[6] = { -0.36f, -0.36f, -0.36f, -0.36f, -1.16f, -1.16f };
        for (int i = 0; i < o.n; i++) {
            beam(o.p[i] - Y * 0.6f, T[i], 0.15f, wood, L_BARK); rbox(T[i] + Y * 0.06f, S[i] * 0.21f, Y * 0.10f, D[i] * 0.21f, snow, L_POWDER);
            for (int a = 0; a < 2; a++) { const vec3 c = T[i] - Y * (a ? 1.30f : 0.50f), arm = S[i] * (a ? 0.95f : 1.15f); obox(c, arm, Y * 0.06f, D[i] * 0.06f, wood * 0.9f, L_WOOD); obox(c + Y * 0.08f, arm * 0.97f, Y * 0.025f, D[i] * 0.065f, snow); for (int s = -1; s <= 1; s += 2) beam(c + S[i] * (0.6f * s), c - Y * 0.5f, 0.025f, steel); }
            for (int w = 0; w < 6; w++) obox(T[i] + S[i] * WX[w] + Y * (WY[w] - 0.01f), S[i] * 0.045f, Y * 0.07f, D[i] * 0.045f, V(0.62f, 0.80f, 0.76f));   // glass insulators
            if (((o.id >> i) & 3) == 0) { const vec3 c = T[i] - Y * 2.5f + D[i] * 0.42f; beam(c - Y * 0.45f, c + Y * 0.45f, 0.27f, V(0.50f, 0.53f, 0.55f), L_METAL); rbox(c + Y * 0.50f, S[i] * 0.29f, Y * 0.08f, D[i] * 0.29f, snow, L_POWDER); }   // a transformer
            if (i == 0 || i == o.n - 1) { const vec3 g = o.p[i] + D[i] * (i ? 4.5f : -4.5f); ribbon(T[i] - Y * 0.8f, V(g.x, groundH(g.x, g.z), g.z), 0.02f, steel, eye); }
        }
        for (int i = 0; i + 1 < o.n; i++) for (int w = 0; w < 6; w++) sagWire(T[i] + S[i] * WX[w] + Y * (WY[w] + 0.05f), T[i + 1] + S[i + 1] * WX[w] + Y * (WY[w] + 0.05f), len(T[i + 1] - T[i]) * (0.022f + 0.003f * (w % 3)), 0.016f, wire, eye);
        // crows sat along the top wire, who all go up as you come under them
        const int nb = (o.id >> 9) % 8; const float q = clampf((eye.z - o.z0 + 34) / 34, 0, 4); if (q >= 4) return; const vec3 a = T[mid] + S[mid] * WX[3] + Y * (WY[3] + 0.05f), b = T[mid + 1] + S[mid + 1] * WX[3] + Y * (WY[3] + 0.05f); const float sag = len(b - a) * 0.022f;
        for (int i = 0; i < nb; i++) { const float f = 0.22f + 0.56f * h01(i, o.k, 846), late = tmax(0.0f, q - 0.35f * h01(i, o.k, 847)), dir = (h01(i, o.k, 848) - 0.5f) * 2; const vec3 c = V(0.07f, 0.07f, 0.09f); vec3 p = sagAt(a, b, sag, f) + Y * (0.13f + late * 3.2f) + D[mid] * (late * dir * 5) + V(0, 0, late * 6);
            const vec3 F = late > 0 ? norm(V(dir * 0.8f, 0.3f, 1)) : S[mid] * (dir > 0 ? 1.0f : -1.0f), R = norm(cross(Y, F));
            flatTri(p + F * 0.20f, p - F * 0.30f, p + Y * 0.13f, c); obox(p, R * 0.065f, Y * 0.085f, F * 0.14f, c); obox(p + F * 0.13f + Y * 0.10f, R * 0.045f, Y * 0.045f, F * 0.06f, c);
            if (late > 0) { const float fl = sinf(t * 16 + i * 2) * 0.35f; for (int s = -1; s <= 1; s += 2) flatTri(p + F * 0.14f, p - F * 0.14f, p + R * (0.62f * s) + Y * fl, c); } }
        return;
    }
    if (o.kind == OV_LIFT) {
        const float HW = 2.3f; const bool gondola = (o.id & 1) != 0; const vec3 red = V(0.80f, 0.22f, 0.12f), cable = V(0.13f, 0.13f, 0.15f); float at[8]; at[0] = 0;
        for (int i = 0; i + 1 < o.n; i++) at[i + 1] = at[i] + len(T[i + 1] - T[i]);
        for (int i = 0; i < o.n; i++) {
            if (i == 0 || i == o.n - 1) {   // the station at each end
                const vec3 c = o.p[i] + Y * 3.2f + D[i] * (i ? 1.5f : -1.5f); obox(c, D[i] * 4.5f, Y * 5.0f, S[i] * 3.9f, V(0.62f, 0.42f, 0.27f), L_LOG, 0.5f); obox(c + Y * 5.1f, D[i] * 5.1f, Y * 0.15f, S[i] * 4.5f, V(0.30f, 0.20f, 0.14f), L_WOOD, 0.5f); rbox(c + Y * 5.5f, D[i] * 5.0f, Y * 0.35f, S[i] * 4.4f, snow, L_POWDER, 0.5f);
                obox(c + Y * 3.2f + D[i] * (i ? -4.52f : 4.52f), D[i] * 0.03f, Y * 1.6f, S[i] * 3.3f, V(0.05f, 0.05f, 0.06f)); continue; }
            beam(o.p[i] - Y * 0.8f, T[i], 0.36f, steel, L_METAL); obox(T[i] + Y * 0.15f, S[i] * (HW + 0.45f), Y * 0.17f, D[i] * 0.22f, red); obox(T[i] + Y * 0.36f, S[i] * (HW + 0.40f), Y * 0.05f, D[i] * 0.24f, snow);
            for (int s = -1; s <= 1; s += 2) obox(T[i] + S[i] * (HW * s) - Y * 0.10f, S[i] * 0.07f, Y * 0.12f, D[i] * 1.1f, steel * 0.7f);   // the wheels the cable runs over
            for (float y = 1.5f; y < o.h[i] - 1 && len(T[i] - eye) < 90; y += 0.6f) obox(o.p[i] + Y * y + D[i] * 0.42f, S[i] * 0.22f, Y * 0.02f, D[i] * 0.02f, steel);   // rungs
        }
        for (int i = 0; i + 1 < o.n; i++) for (int s = -1; s <= 1; s += 2) sagWire(T[i] + S[i] * (HW * s), T[i + 1] + S[i + 1] * (HW * s), (at[i + 1] - at[i]) * 0.022f, 0.032f, cable, eye);
        const float SP = gondola ? 31.0f : 15.0f, SPEED = gondola ? 5.0f : 3.4f; static const vec3 J[6] = { { 0.85f, 0.16f, 0.12f }, { 0.10f, 0.45f, 0.75f }, { 0.95f, 0.66f, 0.10f }, { 0.20f, 0.58f, 0.30f }, { 0.50f, 0.22f, 0.62f }, { 0.90f, 0.90f, 0.92f } };
        for (int dir = 0; dir < 2; dir++) {
            const float v = dir ? -1.0f : 1.0f; float off = fmodf(t * SPEED * v, SP); if (off < 0) off += SP;
            for (float s = off; s < at[o.n - 1]; s += SP) {
                int i = 0; while (i + 2 < o.n && s > at[i + 1]) i++; const float f = (s - at[i]) / (at[i + 1] - at[i]), side = dir ? HW : -HW; const vec3 c = sagAt(T[i] + S[i] * side, T[i + 1] + S[i + 1] * side, (at[i + 1] - at[i]) * 0.022f, f), F = norm(flatv(T[i + 1] - T[i])) * v, R = V(F.z, 0, -F.x);
                const float d = len(c - eye); if (d > 260) continue; const int id = (int)floorf((s - t * SPEED * v) / SP + 0.5f); const vec3 col = J[(hash2(id, dir, o.id) >> 4) % 6];
                if (gondola) {
                    const vec3 m = c - Y * 2.9f; beam(c, m + Y * 1.0f, 0.06f, cable); obox(c - Y * 0.05f, R * 0.08f, Y * 0.10f, F * 0.35f, steel);
                    rbox(m - Y * 0.60f, R * 0.95f, Y * 0.47f, F * 1.15f, col, L_PAINT, 1, 10, 0.35f); rbox(m + Y * 0.88f, R * 0.95f, Y * 0.17f, F * 1.15f, col, L_PAINT, 1, 10, 0.5f);
                    for (int a = -1; a <= 1; a += 2) { for (int b = -1; b <= 1; b++) beam(m + R * (0.89f * a) + F * (1.05f * b) - Y * 0.25f, m + R * (0.89f * a) + F * (1.05f * b) + Y * 0.85f, 0.05f, col); }
                    rbox(m + Y * 1.06f, R * 0.80f, Y * 0.09f, F * 0.98f, snow, L_POWDER, 1, 8, 0.6f);
                    { const vec3 glass = mix(V(0.16f, 0.24f, 0.32f), V(1.9f, 1.35f, 0.65f), g_lamps); Shine sh(1.1f * g_lamps); obox(m + Y * 0.30f, R * 0.86f, Y * 0.52f, F * 1.03f, glass); }
                    if (d < 60) for (int k = 0; k < 2; k++) beam(m + R * 1.02f + F * (0.25f + k * 0.18f) - Y * 0.75f, m + R * 1.02f + F * (0.25f + k * 0.18f) + Y * 0.35f, 0.025f, J[(id + k) & 3]);   // skis in the rack on the door
                    if (g_lamps > 0.05f && d < 130) addLight(m - Y * 1.6f, 15, V(1.0f, 0.68f, 0.34f) * (0.8f * g_lamps * T_LAMPX));
                } else {
                    const vec3 seat = c - Y * 2.5f; beam(c, seat + Y * 0.75f - F * 0.30f, 0.045f, cable); obox(seat, R * 1.05f, Y * 0.06f, F * 0.28f, V(0.16f, 0.20f, 0.28f)); obox(seat + Y * 0.42f - F * 0.28f, R * 1.05f, Y * 0.32f, F * 0.05f, V(0.16f, 0.20f, 0.28f));
                    if (d < 160) for (int k = -1; k <= 1; k++) { const u32 h = hash2(id, k + dir * 8, o.id); if ((h & 15) > 8) continue; drawRider(seat + R * (0.62f * k) + Y * 0.06f, J[(h >> 5) % 5], J[(h >> 9) % 5], sinf(t * 1.7f + id * 2 + k) * 0.10f, d < 40, F); }
                    if (d < 60) beam(seat + F * 0.42f + Y * 0.36f - R * 1.0f, seat + F * 0.42f + Y * 0.36f + R * 1.0f, 0.028f, steel);   // the safety bar
                }
            }
        }
        return;
    }
    // a power line: lattice towers, six heavy wires, and orange balls on them so the helicopters see it
    static const float AY[3] = { 1.5f, 5.5f, 9.5f }, AX[3] = { 3.6f, 5.2f, 4.2f }; const vec3 zinc = V(0.50f, 0.52f, 0.56f);
    for (int i = 0; i < o.n; i++) {
        const float d = len(o.p[i] - eye), H = o.h[i]; if (d > 330) continue; const int LV = d < 170 ? 6 : 3; auto corner = [&](int c, float y) { const float r = lerpf(1.9f, 0.35f, clampf(y / H, 0, 1)); return o.p[i] + Y * y + S[i] * ((c == 0 || c == 3) ? r : -r) + D[i] * (c < 2 ? r : -r); };
        for (int c = 0; c < 4; c++) { beam(corner(c, -1.2f), corner(c, H), 0.09f, zinc, L_METAL); for (int l = 0; l < LV; l++) { const float y0 = H * l / LV, y1 = H * (l + 1) / LV; beam(corner(c, y0), corner((c + 1) & 3, y1), 0.045f, zinc); if (d < 170) beam(corner((c + 1) & 3, y0), corner(c, y1), 0.045f, zinc); beam(corner(c, y1), corner((c + 1) & 3, y1), 0.045f, zinc); } }
        for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) { const vec3 tip = T[i] - Y * AY[a] + S[i] * (AX[a] * s); beam(T[i] - Y * (AY[a] - 0.9f), tip, 0.06f, zinc); beam(T[i] - Y * (AY[a] + 0.5f), tip, 0.06f, zinc); for (int k = 0; k < 4; k++) obox(tip - Y * (0.2f + k * 0.24f), S[i] * 0.11f, Y * 0.05f, D[i] * 0.11f, V(0.36f, 0.22f, 0.18f)); }
        if (g_lamps > 0.05f) { const float on = 0.5f + 0.5f * sinf(t * 2.6f + o.k); Shine sh(2.0f * on * g_lamps); obox(T[i] + Y * 0.3f, S[i] * 0.2f, Y * 0.25f, D[i] * 0.2f, V(2.4f, 0.15f, 0.08f) * (0.3f + 0.7f * on)); }   // a red light for the aeroplanes
    }
    for (int i = 0; i + 1 < o.n; i++) for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
        const vec3 A = T[i] - Y * (AY[a] + 1.15f) + S[i] * (AX[a] * s), B = T[i + 1] - Y * (AY[a] + 1.15f) + S[i + 1] * (AX[a] * s); const float sag = len(B - A) * 0.030f; sagWire(A, B, sag, 0.028f, wire, eye);
        if (a == 0 && i >= mid - 1 && i <= mid + 1) for (int k = 1; k < 4; k++) sphere(sagAt(A, B, sag, k * 0.25f), 0.42f, k & 1 ? V(1.0f, 0.42f, 0.06f) : V(0.95f, 0.95f, 0.95f), 10); }
}
static void drawFlags(float z0, float z1) {
    const float FS = 22; for (float z = floorf(z0 / FS) * FS; z < z1; z += FS) {
        int k = (int)floorf(z / FS + 0.5f); if (siteBusy(z, 1) || slalomSlot((int)floorf(z / FSEG)) || zoneK(z, Z_VILLAGE) > 0.5f) continue;   // the piste edge (inside a course, only gates look like gates)
        Shine sh(g_lamps > 0.05f ? 0.25f + 0.65f * g_lamps : 0.0f);   // reflective tape: the edge of the run stays easy to see at night
        float side = (k & 1) ? 1.0f : -1.0f, x = pathX(z) + side * 13.0f, y = groundH(x, z); vec3 col = (k & 1) ? V(0.15f, 0.3f, 0.95f) : V(0.95f, 0.12f, 0.1f);
        beam(V(x, y - 0.2f, z), V(x, y + 1.9f, z), 0.03f, V(0.95f, 0.95f, 0.95f));
        litTri(V(x, y + 1.9f, z), V(x, y + 1.35f, z), V(x - side * 0.6f, y + 1.62f, z + 0.1f), col);
    }
    int k0 = (int)floorf((z0 - 30) / KSEG), k1 = (int)floorf((z1 - 30) / KSEG) + 1;
    for (int k = k0; k <= k1; k++) { Kicker K; if (!kickerOf(k, K)) continue;   // orange poles mark every lip
        Shine sh(g_lamps > 0.05f ? 0.35f + 1.0f * g_lamps : 0.0f); if (g_lamps > 0.05f) for (int s = -1; s <= 1; s += 2) addLight(V(K.x + s * (K.w + 1.0f), groundH(K.x + s * K.w, K.z) + 1.9f, K.z - 0.4f), 8, V(1.0f, 0.5f, 0.1f) * (0.9f * g_lamps * T_LAMPX));
        for (int s = -1; s <= 1; s += 2) { float x = K.x + s * (K.w + 1.2f), z = K.z; float y = groundH(x, z); beam(V(x, y - 0.2f, z), V(x, y + 2.4f, z), 0.05f, V(1.0f, 0.5f, 0.05f)); litTri(V(x, y + 2.4f, z), V(x, y + 1.8f, z), V(x + s * 0.7f, y + 2.1f, z), V(1.0f, 0.5f, 0.05f)); }
        obox(V(K.x, groundH(K.x, K.z - 0.3f) + 0.02f, K.z - 0.3f), V(K.w, 0, 0), V(0, 0.04f, 0), V(0, 0, 0.12f), V(0.25f, 0.45f, 0.95f));
    }
}

// ---------------------------------------------------------------- what's left of them
static void drawGib(const Gib& g) {
    float k = clampf(g.life / 0.6f, 0, 1);   // shrinks away over its last moments instead of popping out
    const Body body(1); rbox(g.p, g.ax[0] * (g.half.x * k), g.ax[1] * (g.half.y * k), g.ax[2] * (g.half.z * k), g.col, L_GRIP, 4, 7, 0.45f);
    if (g.kind == 1 && k > 0.9f) {   // skull: sockets and a jaw line
        vec3 f = g.ax[2] * (g.half.z * 1.02f);
        for (int s = -1; s <= 1; s += 2) obox(g.p + f + g.ax[0] * (0.05f * s) + g.ax[1] * 0.03f, g.ax[0] * 0.035f, g.ax[1] * 0.03f, g.ax[2] * 0.01f, V(0.08f, 0.02f, 0.02f));
        obox(g.p + f - g.ax[1] * 0.07f, g.ax[0] * 0.07f, g.ax[1] * 0.012f, g.ax[2] * 0.01f, V(0.15f, 0.05f, 0.04f));
    }
}
static void drawDecal(const Decal& d) {
    vec3 t = V(cosf(d.rot), 0, sinf(d.rot)); t = norm(t - d.n * dot(t, d.n)); vec3 b = cross(d.n, t);
    u32 s = (u32)(d.rot * 10000) | 1u; vec3 pts[7];
    for (int i = 0; i < 7; i++) { float a = i * 2 * PI / 7, r = d.size * (0.55f + 0.6f * rnd01(s)); pts[i] = d.p + t * (cosf(a) * r) + b * (sinf(a) * r); }
    for (int i = 0; i < 7; i++) faceTri(d.p, pts[i], pts[(i + 1) % 7], d.n, d.col * 1.12f);
}

#include "models_rare.h"   // snowmobile, helicopter, piste basher, leopard, wolves
#include "models_foe.h"    // the big cast: what the ones on skis wear and carry
#include "models_foe2.h"   // and the ones that aren't people, their bosses, and what they leave lying about
#include "drawevents.h"    // avalanche, fire, meteors, boulders, wrecks
#include "drawcave.h"      // ice caves
#include "drawlava.h"      // pits and streams of it
#include "drawhaz.h"       // bridges, holes in the ice, the railway

// a weak spot (weak.h). It sits on your side of whatever it marks, so the body it's on never hides it, and it never gets thinner than you can see
static void weakGlow(const Weak& w, const Cam& cam, float time, bool light) {
    const vec3 to = cam.eye - w.p; const float d = len(to); if (d < 1.0f) return; const float zf = tanf(cam.fov * PI / 360), px = d * zf, beat = 0.5f + 0.5f * sinf(time * 11), r = tmax(w.r * 1.15f, px * 0.030f) * (1 + 0.10f * beat), th = tmax(r * 0.17f, px * 0.0065f); const vec3 c = w.p + to * (tmin(w.r + 0.15f, d * 0.4f) / d);
    Shine sh(1); const vec3 hotc = mix(V(3.0f, 0.25f, 1.55f), V(3.0f, 2.1f, 2.7f), beat * beat * 0.8f), rim = V(3.0f, 0.18f, 1.35f); auto at = [&](float a, float q) { return c + (cam.r * cosf(a) + cam.u * sinf(a)) * q; };
    for (int k = 0; k < 4; k++) { const float a0 = time * 1.7f + k * PI / 2 + 0.17f; for (int j = 0; j < 5; j++) { const float a = a0 + j * 0.246f, b = a + 0.246f; flatTri(at(a, r), at(a, r + th), at(b, r + th), rim); flatTri(at(a, r), at(b, r + th), at(b, r), rim); }
        const float m = time * -1.1f + k * PI / 2, in = r * (1.22f + 0.22f * beat), out = in + r * 0.55f + th; flatTri(at(m, in), at(m - 0.16f, out), at(m + 0.16f, out), hotc); }   // four arcs one way round, four barbs the other
    if (w.core) { const float q = tmin(w.r * 0.42f, r * 0.42f) * (0.85f + 0.3f * beat); disc(c, tmax(q, px * 0.010f), hotc, cam.r, cam.u); sphere(w.p, w.r * 0.50f, rim, 8); }
    if (light && d < 130) addLight(c, 6 + 6 * w.r, V(1.9f, 0.22f, 0.95f) * ((0.8f + 0.7f * beat) * T_LAMPX));
}
// ---------------------------------------------------------------- the whole world
static vec3 g_flakes[2000]; static bool g_flakesInit = false;
static void drawWorld(const Cam& cam, float time, float dt) {
    vec3 eye = cam.eye; g_deye = eye;
    drawTerrain(cam);
    vec3 fh = flatv(cam.f); float fl = len(fh); bool cull = fl > 0.35f; if (cull) fh = fh * (1.0f / fl);
    auto visible = [&](float x, float z, float pad, float& dist) { float rx = x - eye.x, rz = z - eye.z; dist = sqrtf(rx * rx + rz * rz); if (dist > VIEWR + pad) return false; if (cull && dist > 12 && (rx * fh.x + rz * fh.z) / dist < g_cullCos - (pad + 4) / dist) return false; return true; };
    const float treeR = tmax((float)VIEWR, tmin(T_FARR, 400.0f));
    g_fireLights = 0; const bool fires = HV.kind == EV_FIRE || !BURNTS.empty();
    const bool deep = deepIn(eye.z); if (!deep) forTrees(eye.x, eye.z, treeR, [&](const Tree& t) {
        g_char = fires ? treeFire(t.id, t.z) : 0; if (g_char == 1 && !g_felled.count(t.id)) { float fd; if (visible(t.x, t.z, 6, fd)) treeFlames(t, fd, time, cam); else if (fd > VIEWR && fd < treeR && t.z > eye.z) treeFlames(t, fd, time, cam); }
        float d; { float rx = t.x - eye.x, rz = t.z - eye.z, d2 = rx * rx + rz * rz; if (d2 > VIEWR * VIEWR) { d = sqrtf(d2); if (d < treeR && (!cull || (rx * fh.x + rz * fh.z) / d > g_cullCos - 8 / d) && !g_felled.count(t.id)) drawTree(t, d); return; } }   // the woods further down: a few boughs each
        auto it = g_felled.end(); if (!g_felled.empty()) it = g_felled.find(t.id);
        if (it == g_felled.end()) { if (visible(t.x, t.z, 6, d)) drawTree(t, d); return; }
        if (!visible(t.x, t.z, t.h, d)) return;
        // a felled tree: a stump, and the rest of it swung down about the cut, accelerating like a real one
        const Felled& f = it->second; vec3 piv = V(t.x, t.y + 0.35f, t.z);
        beam(V(t.x, t.y - 0.5f, t.z), piv, t.r, V(0.40f, 0.29f, 0.20f), L_BARK); obox(piv, V(t.r, 0, 0), V(0, 0.02f, 0), V(0, 0, t.r), V(0.85f, 0.7f, 0.45f));
        size_t v0 = g_wv.size(); drawTree(t, d);
        float sl = (groundH(t.x + f.dir.x * 8, t.z + f.dir.z * 8) - t.y) / 8, aEnd = clampf(PI / 2 - atanf(sl) - 0.04f, 1.0f, 2.0f);   // lie along the slope
        float k = tmin(1.0f, f.t / 1.05f), ang = k * k * aEnd +(f.landed ? sinf(tmin(f.t - 1.05f, 0.6f) * 16) * 0.04f * expf(-(f.t - 1.05f) * 6) : 0);
        vec3 ax = norm(cross(V(0, 1, 0), f.dir));
        for (size_t i = v0; i < g_wv.size(); i++) { WV& v = g_wv[i]; vec3 p = rotAxis(V(v.x, v.y, v.z) - piv, ax, ang) + piv; v.x = p.x; v.y = p.y; v.z = p.z; }
        if (g_char == 1 && d < 90) for (int i = 0; i < 5; i++) { const vec3 a = rotAxis(V(0, t.h * (0.15f + 0.17f * i), 0), ax, ang) + piv; flame(a, 0.6f, 1.9f, time + i, cam, 1); }
    }, true);
    g_char = 0; drawEvents(cam, time); drawHazards(cam, time); drawLava(cam, time);
    if (!deep) forRocks(eye.x, eye.z, VIEWR, [&](const Rock& r) { float d; if (visible(r.x, r.z, 3, d)) drawRock(r, d); });
    { int k0 = (int)floorf((eye.z - VIEWR) / SMC), k1 = (int)floorf((eye.z + VIEWR) / SMC); for (int k = k0; k <= k1; k++) { Snowman m; float d; if (snowmanAt(k, m) && !g_deadSnowmen.count(m.id) && visible(m.x, m.z, 2, d)) drawSnowman(m); } }
    { int k0 = (int)floorf((eye.z - VIEWR) / 70), k1 = (int)floorf((eye.z + VIEWR) / 70); for (int k = k0; k <= k1; k++) for (int cx = 0; cx < 2; cx++) { Cabin c; float d; if (cabinAt(cx, k, c) && visible(c.x, c.z, 8, d)) { drawCabin(c); drawChimneySmoke(c, time, cam); } } }
    drawTracks(eye);
    if (T_BRUSH > 0 && !deep) forBushes(eye.x, eye.z, T_BRUSH, [&](const Bush& b) { float d; if (visible(b.x, b.z, 1, d) && d < T_BRUSH) drawBush(b, d); });
    forFeatures(eye.z - VIEWR, eye.z + VIEWR, [&](const Feature& f) { drawFeature(f, eye, time); });
    for (int k = (int)floorf((eye.z - VIEWR) / SIGNS); k <= (int)floorf((eye.z + VIEWR) / SIGNS); k++) { Sign s; float d; if (signAt(k, s) && !g_deadSnowmen.count(s.id) && visible(s.x, s.z, 2, d)) drawSign(s); }
    if (!deep) drawBirds(eye, time); drawBulbs(eye, time);
    {   // village lamp posts: dark iron and a warm lamp
        int k0 = (int)floorf((eye.z - VIEWR) / LAMPS), k1 = (int)floorf((eye.z + VIEWR) / LAMPS);
        for (int k = k0; k <= k1; k++) for (int s = -1; s <= 1; s += 2) { Lamp l; float d; if (!lampAt(k, s, l) || !visible(l.x, l.z, 5, d)) continue;
            vec3 b = V(l.x, l.y - 0.3f, l.z), t = V(l.x, l.y + 4.2f, l.z), arm = t + V(-s * 0.7f, 0, 0);
            beam(b, t, 0.07f, V(0.12f, 0.12f, 0.14f)); beam(t, arm, 0.04f, V(0.12f, 0.12f, 0.14f)); obox(V(l.x, l.y + 0.15f, l.z), V(0.16f, 0, 0), V(0, 0.18f, 0), V(0, 0, 0.16f), V(0.12f, 0.12f, 0.14f));
            obox(arm - V(0, 0.22f, 0), V(0.16f, 0, 0), V(0, 0.16f, 0), V(0, 0, 0.16f), V(2.4f, 1.8f, 0.9f)); if (g_lamps > 0) addLight(arm - V(0, 0.7f, 0), 17, V(1.0f, 0.70f, 0.34f) * (1.35f * g_lamps * T_LAMPX)); obox(arm - V(0, 0.02f, 0), V(0.2f, 0, 0), V(0, 0.04f, 0), V(0, 0, 0.2f), V(0.1f, 0.1f, 0.12f));
        }
    }
    {   // logs across the run in the woods
        int k0 = (int)floorf((eye.z - VIEWR) / LOGS), k1 = (int)floorf((eye.z + VIEWR) / LOGS);
        for (int k = k0; k <= k1; k++) { Log g; float d; if (!logAt(k, g) || !visible(g.x, g.z, g.half + 1, d)) continue;
            vec3 ax = V(cosf(g.yaw), 0, -sinf(g.yaw)); vec3 a = V(g.x, 0, g.z) - ax * g.half, b = V(g.x, 0, g.z) + ax * g.half;
            a.y = groundH(a.x, a.z) + g.r; b.y = groundH(b.x, b.z) + g.r;
            beam(a, b, g.r, V(0.38f, 0.26f, 0.16f), L_BARK); beam(a + V(0, g.r * 0.85f, 0), b + V(0, g.r * 0.85f, 0), g.r * 0.45f, V(0.95f, 0.97f, 1.0f));   // snow along the top
            for (int s = 0; s < 2; s++) { vec3 e = s ? b : a; obox(e + ax * (s ? 0.01f : -0.01f), ax * 0.01f, V(0, g.r * 0.95f, 0), cross(ax, V(0, 1, 0)) * (g.r * 0.95f), V(0.75f, 0.6f, 0.4f)); }   // cut ends
        }
    }
    if (!deep) drawLift(eye.z - VIEWR, eye.z + VIEWR, eye, time);
    forOvers(eye.z - 2 * OVS, eye.z + 320, [&](const Over& o) { const float ahead = o.z0 - eye.z; if (ahead > 320 || ahead < -200 || (cull && ahead * fh.z < -110)) return; drawOver(o, eye, time); });
    drawFlags(eye.z - VIEWR, eye.z + VIEWR);
    for (int i = 0; i < g_decalN; i++) { const Decal& d = DECALS[i]; float dd; if (visible(d.p.x, d.p.z, 2, dd)) drawDecal(d); }
    // where you'll land: a ring on the snow (cyan clean, orange it'll hurt, red there's something solid there)
    { vec3 at; int kind; if (T_LANDMARK > 0.5f && g_state == ST_PLAY && P.airT > 0.15f && predictLanding(at, kind) && len(at - P.pos) > 2.5f) {
        float pulse = 0.5f + 0.5f * sinf(g_playT * 14); Shine sh(1);
        vec3 col = kind == 2 ? V(1.0f, 0.15f, 0.1f) : kind == 1 ? V(1.0f, 0.6f, 0.1f) : V(0.3f, 0.9f, 1.0f); col = mix(col, V(1, 1, 1), 0.25f * pulse);
        float r0 = 1.1f + 0.15f * pulse, r1 = r0 + 0.22f;
        for (int i = 0; i < 20; i++) {
            float a0 = i * 2 * PI / 20, a1 = (i + 1) * 2 * PI / 20;
            vec3 p[4] = { V(at.x + cosf(a0) * r0, 0, at.z + sinf(a0) * r0), V(at.x + cosf(a0) * r1, 0, at.z + sinf(a0) * r1), V(at.x + cosf(a1) * r1, 0, at.z + sinf(a1) * r1), V(at.x + cosf(a1) * r0, 0, at.z + sinf(a1) * r0) };
            for (auto& q : p) q.y = meshH(q.x, q.z) + 0.09f;
            flatTri(p[0], p[1], p[2], col); flatTri(p[0], p[2], p[3], col);
        }
        if (kind == 2) for (int s = -1; s <= 1; s += 2) { vec3 a = V(at.x - 0.7f, 0, at.z - 0.7f * s), b = V(at.x + 0.7f, 0, at.z + 0.7f * s); a.y = meshH(a.x, a.z) + 0.1f; b.y = meshH(b.x, b.z) + 0.1f; beam(a, b, 0.07f, col); }   // and an X
    } }
    for (auto& e : EN) { float d; const bool foe = isFoe(e.type); if (!visible(e.pos.x, e.pos.z, isMach(e.type) ? 8.0f : foe && ownBody(e.type) ? foeReach(e.type) + 4 : 3.0f, d)) { if (!offGround(e.type) || d > 260 || (cull && ((e.pos.x - eye.x) * fh.x + (e.pos.z - eye.z) * fh.z) < -12)) continue; } if (e.type == E_RIVAL) drawRival(e); else drawEnemy(e); const float fs = foe ? foeShadow(e) : 1; if (fs > 0) shadowBlob(e.pos.x, e.pos.z, foe ? fs : e.type == E_SLED ? 1.2f : e.type == E_HELI ? 2.6f : e.type == E_GROOM ? 2.6f : isBeast(e.type) ? 0.7f : 0.55f, clampf(1 - (e.pos.y - meshH(e.pos.x, e.pos.z)) * 0.08f, 0.2f, 0.7f)); }
    shadowBlob(P.pos.x, P.pos.z, 0.6f, clampf(0.7f - (P.pos.y - meshH(P.pos.x, P.pos.z)) * 0.06f, 0.15f, 0.7f));
    drawPlayerBody();
    for (auto& p : PROPS) { float d; if (visible(p.p.x, p.p.z, p.kind == PR_WALL || p.kind == PR_GATE ? 11.0f : 4.0f, d)) drawProp(p, time); }
    if (g_state != ST_TITLE) {   // the spots worth shooting: a hot pink ring round each, barbs stabbing in at it, and a light that throws pink on everything near by
        Weak w[MAXWEAK]; for (auto& e : EN) if (len(e.pos - eye) < 240) { const int n = weakSpots(e, w); for (int i = 0; i < n; i++) weakGlow(w[i], cam, time + i * 0.13f, i == 0 || w[i].core); } for (auto& p : PROPS) if (weakSpot(p, w)) weakGlow(w[0], cam, time, true); }
    for (size_t i = 0; i < BALLS.size(); i++) drawBall(BALLS[i], (int)i, time);
    for (auto& r : ROCKETS) if (const vec3 rp = r.p + r.off * expf(-r.age * 7); len(rp - eye) > 2) { vec3 d = norm(r.v); beam(rp - d * 0.55f, rp, 0.055f, V(0.3f, 0.34f, 0.2f)); beam(rp, rp + d * 0.22f, 0.04f, V(0.25f, 0.25f, 0.27f)); const vec3 tl = rp - d * 0.56f; const float fl = 1 + 0.25f * sinf(time * 90), gw = tmin(1.0f, len(rp - eye) / 7);   // the motor: a hot root, a ragged tongue behind it, small till it's clear of your face
        disc(tl - d * 0.03f, 0.085f * fl * gw, V(1.9f, 1.6f, 0.9f), cam.r, cam.u); for (int i = 0; i < 5; i++) { const float an = i * 1.2566f + time * 31; const vec3 o = (cam.r * cosf(an) + cam.u * sinf(an)) * (0.20f * gw), sd = norm(cross(d, tl - eye) + cam.r * 1e-4f) * (0.055f * gw); flatTri(tl - sd, tl + sd, tl - d * (0.55f * fl) + o, i & 1 ? V(1.8f, 1.2f, 0.4f) : V(1.7f, 0.65f, 0.15f)); } }
    for (auto& g : GIBS) { float d; if (visible(g.p.x, g.p.z, 2, d)) drawGib(g); }
    // fire, muzzle flashes, sparks and explosions light up whatever is around them: nearby flames are gathered into one light
    { struct Fire { vec3 p, c; float w; } F[14]; int nf = 0; for (auto& p : PARTS) { if (p.kind != 3 && p.kind != 5 && p.kind != 7 && p.kind != 8) continue;
          float w = p.size * p.size * (p.kind == 5 || p.kind == 8 ? 5.0f : 34.0f) * tmin(1.0f, p.life / p.max * 2); int b = -1; for (int i = 0; i < nf; i++) { vec3 d = F[i].p * (1 / F[i].w) - p.p; if (dot(d, d) < 9) { b = i; break; } }
          if (b < 0) { if (nf == 14) continue; b = nf++; F[b].p = F[b].c = V(0, 0, 0); F[b].w = 1e-4f; } F[b].p += p.p * w; F[b].c += p.col * w; F[b].w += w; }
      for (int i = 0; i < nf; i++) { float k = tmin(1.0f, F[i].w); if (k > 0.02f) addLight(F[i].p * (1 / F[i].w) + V(0, 0.4f, 0), 7 + 9 * tmin(1.0f, F[i].w / 6), F[i].c * (1 / F[i].w) * (k * (0.35f + 0.65f * g_lamps) * T_LAMPX)); } }
    for (auto& r : ROCKETS) addLight(r.p, 14, V(1.3f, 0.75f, 0.3f) * ((0.35f + 0.65f * g_lamps) * T_LAMPX));
    for (auto& p : PARTS) {
        if (p.kind == 7) continue; Shine sh(p.kind == 3 ? 1.5f : 0.0f);
        if (p.kind != 3 && len(p.p - eye) < 1.1f) continue;   // never paint the lens with a particle
        float a = p.life / p.max, s = p.size; vec3 col = p.col;
        if (p.kind == 1 || p.kind == 2) s *= 0.5f + 0.5f * a;
        if (p.kind == 3) col = col * (0.6f + 0.4f * a);
        if (p.kind == 8) s *= 0.25f + 0.75f * tmin(1.0f, (1 - a) * 3);   // (a thin jet that opens out)
        if (p.kind == 5 || p.kind == 8) { col = mix(V(0.35f, 0.07f, 0.03f), col, tmin(1.0f, a * 1.4f)); s *= 0.55f + 0.45f * a; }
        if (p.kind == 6) s *= 0.35f + 0.65f * tmin(1.0f, a * 2.5f);
        const float pd = len(p.p - eye); if (p.kind != 3) s = tmin(s, pd * 0.055f);   // (however big, never a slab across the view)
        if (p.kind == 6 && s > 0.05f &&s > pd * 0.008f) { if (pd > 1.5f) puff(p.p, s * (1.5f - 0.5f * a), col, cam, (int)(p.max * 9973), a * 2); continue; }
        if ((p.kind == 3 || p.kind == 5 || p.kind == 8) && s > pd * 0.010f) disc(p.p, s * 1.1f, col, cam.r, cam.u); else bill(p.p, s, col, cam.r, cam.u);
    }
    for (auto& t : TRACERS) { Shine sh(1.6f); float k = 1 - t.t / 0.22f; const vec3 d = t.b - t.a; const float L = len(d); ribbon(t.a + d * tmin(0.9f, 140 * t.t / tmax(L, 1.0f)), t.b,   // (it leaves the barrel, so a kicking gun never comes away from its own tracer)
 0.035f * k + 0.005f, mix(V(1.0f, 0.75f, 0.35f), V(1, 1, 0.9f), k), eye); }
    const bool nearCave = caveIn(eye.z, 25) != 0;
    // snowfall: flakes live in a box round your head, so at speed they stream past
    if (!g_flakesInit) { g_flakesInit = true; for (auto& f : g_flakes) f = eye + V(rnd(-20, 20), rnd(-10, 14), rnd(-20, 20)); }
    for (int i = 0, nf = tmin(2000, (int)(T_FLAKES * (1 + 2 * g_storm))); i < nf; i++) {
        vec3& f = g_flakes[i]; f = f + (V(sinf(time * 0.7f + i) * 0.6f + 0.8f, -1.3f, 0.3f) + V(13 + 4 * sinf(time * 0.9f), -3, -4) * g_storm) * dt; vec3 r = f - eye;
        if (r.x < -20) f.x += 40; if (r.x > 20) f.x -= 40; if (r.y < -10) f.y += 24; if (r.y > 14) f.y -= 24; if (r.z < -20) f.z += 40; if (r.z > 20) f.z -= 40;
        if (g_storm > 0.25f && (i & 1)) { if (nearCave && underIce(f.x, f.y, f.z)) continue; const vec3 v = V(13 + 4 * sinf(time * 0.9f), -4, -4) - P.vel * 0.8f; ribbon(f, f + v * (0.024f * g_storm), 0.032f, V(1, 1, 1), eye, 0); continue; }   // in a whiteout it comes at you in streaks
        if (nearCave && underIce(f.x, f.y, f.z)) continue;
        bill(f, tmin(0.035f, 0.012f * tmin(1.4f, tanf(cam.fov * PI / 360)) * len(f - eye)), g_smokeK > 0.1f && i % 3 == 0 ? V(0.30f, 0.28f, 0.28f) : V(1, 1, 1), cam.r, cam.u);   // (ash in it, near a fire)
    }
    caveTint(eye);
}
