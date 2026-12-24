#pragma once
// What stands on the ground and lies in it in theme 1. Same as plants.h: small canvases stamped into the soil, in shades.
static const u32 BONE_RAMP[6] = { TK(1), TK(3), TK(4), TK(5), TK(6), TK(7) }, STONE_RAMP[5] = { TK(1), TK(2), TK(3), TK(4), TK(5) };

static void ball(Canvas& a, float cx, float cy, float r, const u32* rmp, int n, float add = 0) {
    for (int y = (int)floorf(cy - r); y <= (int)ceilf(cy + r); y++) for (int x = (int)floorf(cx - r); x <= (int)ceilf(cx + r); x++) { float u = (x - cx) / r, v = (y - cy) / r, q = u * u + v * v; if (q <= 1) a.set(x, y, ramp(rmp, n, 0.25f + add + 0.7f * (sqrtf(1 - q) * 0.7f - u * 0.4f - v * 0.45f), x, y), L_PLANT); }
}
static void ribs(int x, int n, float size, int face, uint32_t& s) {   // ribs of something huge, curling out of the hill
    g_plants.push_back(x); int g = g_surf[x]; Canvas a(200, 130); const int CX = 100, CY = 100;
    for (int k = n - 1; k >= 0; k--) { float R = size * (1 - fabsf(k - (n - 1) * 0.4f) / n * 0.8f), ox = CX + face * (k - n / 2.f) * 15.f, w = frange(s, 0.85f, 1.1f);
        for (float t = 0; t < 1; t += 0.008f) { float an = t * 2.3f, px = ox + face * (1 - cosf(an)) * R * 0.42f * w, py = CY + 12 - sinf(an) * R - t * 6, r = 3.6f * (1 - t * 0.72f); if (k & 1) r *= 0.8f; ball(a, px, py, r, BONE_RAMP, 6, k & 1 ? -0.14f : 0.02f); } }
    a.outline(L_PLANT, TK(0)); a.stamp(x - CX, g - CY, true);
}
static void grave(int x, int kind, uint32_t& s) {
    g_plants.push_back(x); Canvas a(61, 70); const int CX = 30, CY = 50; float lean = frange(s, -0.16f, 0.16f); int h = 24 + xrand(s) % 12, w = kind ? 3 : 9 + xrand(s) % 3;
    for (int j = -14; j <= h; j++) for (int i = -14; i <= 14; i++) {
        bool in = kind ? abs(i) <= w || (abs(i) <= 11 && abs(j - h * 2 / 3) <= 3) : abs(i) <= w && (j < h - w || i * i + (j - h + w) * (j - h + w) <= w * w); if (!in) continue;
        float v = 0.62f - i * 0.022f + j * 0.004f; if ((hash2(i / 3 + x, j / 3) & 7) == 0) v -= 0.22f; if (!kind && (i == w || i == w - 1)) v -= 0.3f; if (!kind && i == -w) v += 0.25f;
        if (!kind && ((abs(i) <= 0 && j > h - 20 && j < h - 5) || (abs(i) <= 3 && j == h - 10))) v = 0.05f; int cx = CX + (int)floorf(i + j * lean + 0.5f); a.set(cx, CY - j, ramp(STONE_RAMP, 5, v, cx, CY - j), L_PLANT);
    }
    a.outline(L_PLANT, TK(0)); a.stamp(x - CX, g_surf[x] - CY, true);
}
static void branch(Canvas& a, float x, float y, float an, float len, float r, int depth, uint32_t& s) {
    for (float t = 0; t < len; t += 0.7f) { x += cosf(an) * 0.7f; y += sinf(an) * 0.7f; an += frange(s, -0.09f, 0.09f); float q = r * (1 - t / len * 0.45f); if (q > 0.9f) ball(a, x, y, q, STONE_RAMP, 5, 0.05f); else a.set((int)x, (int)y, TK(3), L_PLANT); }
    if (depth) for (int k = 0; k < 2 + (depth > 2); k++) branch(a, x, y, an + frange(s, 0.35f, 0.85f) * (k & 1 ? 1 : -1), len * frange(s, 0.55f, 0.8f), r * 0.55f, depth - 1, s);
}
static void deadTree(int x, uint32_t& s) { g_plants.push_back(x); Canvas a(161, 140); branch(a, 80, 128, -PI / 2 + frange(s, -0.15f, 0.15f), 32, 4.6f, 3, s); for (int i = -3; i <= 3; i++) for (int j = 0; j < 12; j++) a.set(80 + i, 126 + j, TK(i < 0 ? 3 : 2), L_PLANT); a.outline(L_PLANT, TK(0)); a.stamp(x - 80, g_surf[x] - 122, true); }
// A skull of any size, tilted. sink: the hill covers its lower part
static void skullInto(Canvas& a, float cx, float cy, float r, float ang) {
    float ca = cosf(ang), sa = sinf(ang); int R = (int)(r * 1.7f) + 1;
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
        float u = (x * ca + y * sa) / r, v = (-x * sa + y * ca) / r, q = u * u + (v + 0.15f) * (v + 0.15f) * 1.1f; bool top = q <= 1, face = fabsf(u) < 0.62f - tmax(0.f, v - 0.7f) * 0.3f && v > 0 && v < 1.22f; if (!top && !face) continue;
        float sh = 0.30f + 0.62f * (sqrtf(tmax(0.f, 1 - tmin(1.f, q))) * 0.75f - (x * 0.45f + y * 0.45f) / r); if (!top) sh = 0.55f - u * 0.25f;
        if (r > 15) {   // big ones have room for temples, brows, cheekbones and a crack
            float tx = fabsf(u) - 0.98f, ty = v - 0.10f; if (tx * tx * 3 + ty * ty < 0.10f) sh -= 0.28f; if (v > -0.16f && v < -0.06f && fabsf(u) > 0.12f && fabsf(u) < 0.72f) sh += 0.16f; if (v > 0.55f && v < 0.68f && fabsf(u) > 0.3f) sh += 0.14f; if (v > 0.68f && v < 0.86f && fabsf(u) > 0.3f) sh -= 0.22f;
            float crack = 0.34f + 0.07f * sinf(v * 23) + 0.05f * sinf(v * 51); if (v < -0.3f && v > -1.0f && fabsf(u - crack) < 0.75f / r) sh = 0.02f;
        }
        float ex = fabsf(u) - 0.40f, ey = v - 0.22f + (r > 15 ? -ex * 0.25f : 0); if (ex * ex + ey * ey * 1.2f < (r > 15 ? 0.088f : 0.075f)) sh = -1; if (v > 0.48f && v < 0.74f && fabsf(u) < (v - 0.44f) * 0.45f) sh = -1; if (v > 0.90f && fabsf(sinf(u * 13)) > 0.86f) sh = -1; if (v > 1.0f && v < 1.0f + 1.3f / r) sh = -1;
        int px = (int)floorf(cx + x), py = (int)floorf(cy + y); a.set(px, py, sh < 0 ? TK(0) : ramp(BONE_RAMP, 6, sh, px, py), L_PLANT);
    }
}
static void bigSkull(int x, uint32_t& s) { g_plants.push_back(x); Canvas a(121, 121); float r = frange(s, 21, 30), an = frange(s, -0.35f, 0.35f); skullInto(a, 60, 60, r, an); a.outline(L_PLANT, TK(0)); a.stamp(x - 60, g_surf[x] - 60 - (int)(r * 1.02f), true); }

// ---- things lying in the soil: 0 bone, 1 skull, 2 cogwheel, 3 spine, 4 ammonite ----
static void fossil(int kind, int x, int y, uint32_t& s) {
    Canvas a(65, 65); const int C = 32; float an = frange(s, 0, TAU), ca = cosf(an), sa = sinf(an), z = frange(s, 0.8f, 1.25f);
    if (kind == 1) skullInto(a, C, C, 9 * z, sinf(an) * 0.9f);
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
        int x = 70 + (int)(frand(s) * (WW - 140)), y = g_surf[x] + 50 + (int)(frand(s) * (WH - g_surf[x] - 130)), k = WHAT[zoneAt(x, y)][xrand(s) & 3]; bool rock = false; for (int j = -24; j <= 24 && !rock; j += 4) rock = g_hard.countBox(x - 24, y + j, 49, 1) > 0; if (!rock && (i & 1)) fossil(k, x, y, s);
    }
}
static void graveyard(uint32_t& s) {
    for (int i = 0; i < 15; i++) {
        int x = 150 + i * 116 + xrand(s) % 50; if (x > WW - 120) break; if (abs(x - WW / 2) < 45) continue; int lo = 9999, hi = 0; for (int q = -16; q <= 16; q += 8) { lo = tmin(lo, g_surf[x + q]); hi = tmax(hi, g_surf[x + q]); }
        static const signed char PLAN[15] = { 0, 3, 1, 4, 0, 2, 1, 3, 0, 4, 1, 0, 3, 2, 1 }; int k = PLAN[i]; if (hi - lo > 26 && k > 1) k = 0;
        if (k == 0) grave(x, 0, s); else if (k == 1) grave(x, 1, s); else if (k == 2) ribs(x, 5 + xrand(s) % 2, frange(s, 50, 66), xrand(s) & 1 ? 1 : -1, s); else if (k == 3) deadTree(x, s); else bigSkull(x, s);
    }
}
