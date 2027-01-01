#pragma once
// What stands on the ground and lies in it in theme 1. Same as plants.h: small canvases stamped into the soil, in shades.
static const u32 BONE_RAMP[6] = { TK(1), TK(3), TK(4), TK(5), TK(6), TK(7) }, STONE_RAMP[5] = { TK(1), TK(2), TK(3), TK(4), TK(5) };

static void ball(Canvas& a, float cx, float cy, float r, const u32* rmp, int n, float add = 0) {
    for (int y = (int)floorf(cy - r); y <= (int)ceilf(cy + r); y++) for (int x = (int)floorf(cx - r); x <= (int)ceilf(cx + r); x++) { float u = (x - cx) / r, v = (y - cy) / r, q = u * u + v * v; if (q <= 1) a.face(x, y, packN(u, v, .9f)); if (q <= 1) a.set(x, y, ramp(rmp, n, 0.25f + add + 0.7f * (sqrtf(1 - q) * 0.7f - u * 0.4f - v * 0.45f), x, y), L_PLANT); }
}
static void ribs(int x, int n, float size, int face, uint32_t& s) {   // ribs of something huge, curling out of the hill
    g_plants.push_back(x); int g = g_surf[x]; Canvas a(200, 130); const int CX = 100, CY = 100;
    for (int k = n - 1; k >= 0; k--) { float R = size * (1 - fabsf(k - (n - 1) * 0.4f) / n * 0.8f), ox = CX + face * (k - n / 2.f) * 15.f, w = frange(s, 0.85f, 1.1f);
        for (float t = 0; t < 1; t += 0.008f) { float an = t * 2.3f, px = ox + face * (1 - cosf(an)) * R * 0.42f * w, py = CY + 12 - sinf(an) * R - t * 6, r = 3.6f * (1 - t * 0.72f); if (k & 1) r *= 0.8f; ball(a, px, py, r, BONE_RAMP, 6, k & 1 ? -0.30f : -0.16f); } }
    a.outline(L_PLANT, TK(0)); a.stamp(x - CX, g - CY, true);
}
// Who stands where, so that nothing grows out of anything else. Skulls may lie in heaps and at the foot of a stone; hands,
// trees, ribs and big skulls want their ground for themselves.
enum { ST_SKULL, ST_STONE, ST_ALONE }; struct Stand { int x, r, kind, y = 0; }; static std::vector<Stand> g_stand;   // y: only in the archipelago, where things stand above each other
static bool standsClear(const Stand& a, const Stand& b) { return abs(a.y - b.y) > 130 || gapX(a.x, b.x) >= a.r + b.r || (a.kind == ST_SKULL && b.kind == ST_SKULL) || (a.kind + b.kind == ST_SKULL + ST_STONE); }
static bool claim(int x, int r, int kind) { Stand a = { x, r, kind }; if (!g_isles && (x < 60 || x > WW - 60)) return false; if (g_isles) { a.y = g_surf[wrapX(x)]; if (a.y < 0 || a.y >= WH) return false; } for (auto& b : g_stand) if (!standsClear(a, b)) return false; g_stand.push_back(a); return true; }
static void smallSkull(int x, uint32_t& s) {
    if (!claim(x, 13, ST_SKULL)) return; const Relief& r = g_skull[xrand(s) % SKULLS]; standRelic(r, x, g_surf[onMap(x)] - (int)(r.size * frange(s, .85f, 1.25f)), 6, .05f); }
static bool grave(int x, int kind, uint32_t& s) {
    if (!claim(x, kind == T_HAND ? 25 : 17, kind == T_HAND ? ST_ALONE : ST_STONE)) return false;
    g_plants.push_back(x); standRelic(g_tomb[kind * 2 + (xrand(s) & 1)], x, g_surf[x], kind == T_HAND ? 6 : 5, kind == T_HAND ? .03f : .06f); return true;
}
static void heap(int x, uint32_t& s) {   // what has gathered at the foot of a stone
    for (int k = xrand(s) % 4, i = 0; i < k; i++) smallSkull(x + (xrand(s) & 1 ? 1 : -1) * (int)frange(s, 14, 32), s);
}
static void branch(Canvas& a, float x, float y, float an, float len, float r, int depth, uint32_t& s) {
    for (float t = 0; t < len; t += 0.7f) { x += cosf(an) * 0.7f; y += sinf(an) * 0.7f; an += frange(s, -0.09f, 0.09f); float q = r * (1 - t / len * 0.45f); if (q > 0.9f) ball(a, x, y, q, STONE_RAMP, 5, -0.12f); else a.set((int)x, (int)y, TK(2), L_PLANT); }
    if (depth) for (int k = 0; k < 2 + (depth > 2); k++) branch(a, x, y, an + frange(s, 0.35f, 0.85f) * (k & 1 ? 1 : -1), len * frange(s, 0.55f, 0.8f), r * 0.55f, depth - 1, s);
}
static void deadTree(int x, uint32_t& s) { g_plants.push_back(x); Canvas a(161, 140); branch(a, 80, 128, -PI / 2 + frange(s, -0.15f, 0.15f), 32, 4.6f, 3, s); for (int i = -3; i <= 3; i++) for (int j = 0; j < 12; j++) a.set(80 + i, 126 + j, TK(i < 0 ? 3 : 2), L_PLANT); a.outline(L_PLANT, TK(0)); a.stamp(x - 80, g_surf[x] - 122, true); }
static void bigSkull(int x, int i) { g_plants.push_back(x); const Relief& r = g_big[i % BIGS]; int low = g_surf[x], reach = (int)(r.size * .9f); for (int k = -reach; k <= reach; k++) low = tmax(low, (int)g_surf[onMap(x + k)]); standRelic(r, x, low - (int)(r.size * (i % BIGS % 3 == 1 ? .86f : 1.2f)), 6, .045f); }   // without a jaw it sits deeper

// ---- things lying in the soil: 0 bone, 1 skull, 2 cogwheel, 3 spine, 4 ammonite ----
static void fossil(int kind, int x, int y, uint32_t& s) {
    Canvas a(65, 65); const int C = 32; float an = frange(s, 0, TAU), ca = cosf(an), sa = sinf(an), z = frange(s, 0.8f, 1.25f);
    if (kind == 1) { const Relief& r = g_skull[SKULLS / 2 + (int)(z * 97) % (SKULLS / 2)]; for (int j = 0; j < r.h; j++) for (int i = 0; i < r.w; i++) if (r.at(i, j) >= 0) a.set(C + i - (int)r.cx, C + j - (int)r.cy, TK(relicShade(r.at(i, j), x + i, y + j, 7, .04f, true)), L_PLANT); }
    else if (kind == 0) { float l = 10 * z; for (float t = -l; t <= l; t += 0.5f) ball(a, C + ca * t, C + sa * t, 1.9f * z, BONE_RAMP, 6); for (int e = -1; e <= 1; e += 2) for (int q = -1; q <= 1; q += 2) ball(a, C + ca * l * e - sa * q * 2.2f, C + sa * l * e + ca * q * 2.2f, 2.8f * z, BONE_RAMP, 6); }
    else if (kind == 3) for (int i = -4; i <= 4; i++) { float t = i * 5.6f * z, b = an + sinf(i * 0.5f) * 0.25f, px = C + cosf(b) * t, py = C + sinf(b) * t; for (float q = -6; q <= 6; q += 0.6f) ball(a, px - sa * q + ca * q * q * 0.05f, py + ca * q + sa * q * q * 0.05f, 1.2f, BONE_RAMP, 6, -0.1f); ball(a, px, py, 2.8f * z, BONE_RAMP, 6); }
    else { float r = (kind == 2 ? 11 : 13) * z; for (int j = -24; j <= 24; j++) for (int i = -24; i <= 24; i++) {
        float d = sqrtf((float)(i * i + j * j)), b = atan2f((float)j, (float)i) + an, v;
        if (kind == 2) { float rim = r + (sinf(b * 9) > 0 ? 2.6f : 0); if (d > rim || d < r * 0.24f) continue; bool hole = d > r * 0.42f && d < r * 0.74f && fabsf(sinf(b * 2)) > 0.35f; if (hole) continue; v = 0.5f - (i + j) * 0.018f - (d > r * 0.8f ? 0.12f : 0); }
        else { if (d > r) continue; float q = d / r * 3 - b / TAU; q -= floorf(q); v = 0.72f - fabsf(q - 0.45f) * 1.1f - (i + j) * 0.012f + (fabsf(sinf(b * 11)) < 0.25f ? -0.12f : 0); }
        a.set(C + i, C + j, ramp(BONE_RAMP, 6, v, C + i, C + j), L_PLANT); } }
    // long in the ground: stained, and a shade or two darker than what lies on the surface
    static const u8 OLD[8] = { 0, 1, 1, 2, 3, 4, 5, 6 }; for (int j = 0; j < a.h; j++) for (int i = 0; i < a.w; i++) if (u32& q = a.c[j * a.w + i]) { u32 h = hash2(i + x, j + y); q = TK(tmax(0, OLD[q & 7] - ((h & 7) == 0) - (vnoise((i + x) / 5.f, (j + y) / 4.f, 5) > .6f))); }
    a.outline(L_PLANT, TK(0)); a.stamp(x - C, y - C, false);
}
static void buryBones(uint32_t& s) {
    static const signed char WHAT[ZONES][4] = { { 0, 0, 0, 1 }, { 1, 1, 0, 3 }, { 0, 3, 0, 4 }, { 1, 0, 3, 1 }, { 4, 4, 0, 3 }, { 4, 1, 4, 0 }, { 2, 2, 2, 0 }, { 2, 0, 1, 4 }, { 3, 3, 1, 0 }, { 2, 1, 2, 3 } };
    for (int i = 0; i < 900; i++) {
        int x = 70 + (int)(frand(s) * (WW - 140)), y = g_surf[x] + 50 + (int)(frand(s) * (WH - g_surf[x] - 130)), k = WHAT[zoneAt(x, y)][xrand(s) & 3]; bool rock = false; for (int j = -24; j <= 24 && !rock; j += 4) rock = g_hard.countBox(x - 24, y + j, 49, 1) > 0; if (k == 2 || k == 4) k = i & 2 ? 3 : 1; if (!rock && (i & 1)) fossil(k, x, y, s);   // no cogwheels or shells, they look harmless
    }
}
static void graveyard(uint32_t& s) {
    g_stand.clear(); g_stand.push_back({ WW / 2, 14, ST_ALONE });   // where you start
    struct Main { int x, k; }; std::vector<Main> main_; for (int i = 0; i < 15; i++) {
        int x = 150 + i * 116 + xrand(s) % 50; if (x > WW - 120) break; if (abs(x - WW / 2) < 45) continue; int lo = 9999, hi = 0; for (int q = -16; q <= 16; q += 8) { lo = tmin(lo, g_surf[x + q]); hi = tmax(hi, g_surf[x + q]); }
        enum { RIBS = TOMBS, TREE, SKULL }; static const signed char PLAN[15] = { T_ROUND, TREE, T_CELTIC, SKULL, T_GOTHIC, T_REAPER, T_LATIN, TREE, T_ROUND, SKULL, T_CELTIC, T_GOTHIC, T_HAND, RIBS, T_LATIN }; int k = PLAN[i]; if (hi - lo > 26 && k > T_HAND) k = T_LATIN;
        if (k < RIBS) { if (!grave(x, k, s)) continue; }
        else { if (!claim(x, k == RIBS ? 66 : k == TREE ? 32 : (int)(g_big[i % BIGS].size * .95f) + 2, ST_ALONE)) continue; if (k == RIBS) ribs(x, 5 + xrand(s) % 2, frange(s, 50, 66), xrand(s) & 1 ? 1 : -1, s); else if (k == TREE) deadTree(x, s); else bigSkull(x, i); }
        main_.push_back({ x, k });
    }
    // between them, where there is room left: a hand, a smaller stone, loose skulls
    for (auto& m : main_) {
        int q = m.x + 56 + (int)(xrand(s) % 12), w = xrand(s) % 5, k = xrand(s) & 1 ? T_LATIN : T_GOTHIC; if (m.k < T_HAND) heap(m.x, s); else if (m.k == T_HAND + 3) smallSkull(m.x + (xrand(s) & 1 ? 48 : -48), s);
        if (q > WW - 110 || abs(q - WW / 2) < 60) continue; if (w < 2) { int at = q; for (int t = 0; t < 7; t++) { at = q + (t & 1 ? -1 : 1) * (t + 1) / 2 * 7; if (grave(at, w ? k : T_HAND, s)) break; } } else for (int n = 0; n < w - 1; n++) smallSkull(q + n * 13 - 10, s);
    }
}
