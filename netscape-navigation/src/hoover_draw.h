// hoover_draw.h - what Hoover! paints on top of the shared 3D engine (quad_view.h): the ceiling, a floor drawn row by row with its dirt
// and its shine, and small round things for whatever lies on it. No graphics card is involved.
#pragma once
#include "hoover_play.h"

struct HvView : QuadView {
    void walls(const HvKitchen& K, int r0, int r1) {
        surfaces(K.tex, r0, r1);
        // the ceiling, where nothing else is
        const float up = HROOM_Z - eye.z; const HvTex& T = K.tex[HT_CEIL];
        for (int y = r0; y < std::min(r1, (int)cy); y++) {
            const float t = up * f / (cy - y - .5f), iz = 1 / t; const int l = level(t * 128 / f * 2, 6), n = 128 >> l; const V3 step = right * (t / f), p = eye + fwd * t + step * (.5f - cx); u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w];
            for (int x = 0; x < w; x++) if (iz > Z[x]) { Z[x] = iz; const float X = p.x + step.x * x, Y = p.y + step.y * x; o[x] = shade(T.m[l][(size_t)((int)floorf(Y * n) & (n - 1)) * n + ((int)floorf(X * n) & (n - 1))], (u32)clampv(118 - 11 * hypotf(X - 2.4f, Y - 3.0f), 60.f, 128.f)); }
        }
    }
    // The floor: one distance for a whole row. What is clean shines, so it shows a little of what is above
    void floor_(const HvGame& G, int r0, int r1, bool shiny) {
        const HvKitchen& K = *G.k; const HvTex &C = K.tex[HT_TILE], &D = K.tex[HT_DIRTY]; const float S = 1 / .66f;
        for (int y = std::max(r0, (int)cy + 1); y < r1; y++) {
            const float t = eye.z * f / (y + .5f - cy), iz = 1 / t; const int l = level(t * 128 * S / f * sqrtf(std::max(1.f, t / eye.z)) * .8f, 6), n = 128 >> l; const V3 step = right * (t / f), p = eye + fwd * t + step * (.5f - cx);
            u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w]; const int up = (int)(2 * cy) - y; const u32* mir = shiny && up >= 0 ? &px[(size_t)up * w] : nullptr;
            for (int x = 0; x < w; x++) {
                if (iz <= Z[x]) continue; Z[x] = iz; const float X = p.x + step.x * x, Y = p.y + step.y * x; const float gx = clampv(X / HCELL - .5f, 0.f, HGX - 1.01f), gy = clampv(Y / HCELL - .5f, 0.f, HGY - 1.01f);
                const int i = (int)gx, j = (int)gy, fx = (int)((gx - i) * 16), fy = (int)((gy - j) * 16), at = j * HGX + i; auto mix4 = [&](const u8* q) { return ((q[at] * (16 - fx) + q[at + 1] * fx) * (16 - fy) + (q[at + HGX] * (16 - fx) + q[at + HGX + 1] * fx) * fy) >> 8; };
                const int here = K.cell(X, Y), kind = G.ground[here], tx = (int)floorf(X * S * n) & (n - 1), ty = (int)floorf(Y * S * n) & (n - 1); const int light = mix4(K.light.data());
                const u32 dirt = D.m[l][(size_t)ty * n + tx]; int k = clampv((mix4(G.dust.data()) * 3 - (int)(dirt >> 24)) * 2, 0, 232); u32 c, m = 38;
                if (kind == HF_RUG) { const bool mat = X > 4; const HvTex& R = K.tex[mat ? HT_MAT : HT_RUG]; c = R.m[l][(size_t)((int)floorf(Y * n * 1.61f) & (n - 1)) * n + ((int)floorf(X * n * 1.25f) & (n - 1))]; m = 0; if (mat && Y > .24f && Y < .34f && G.letters(X, Y)) c = 0x201810; k = k * 3 / 4; }
                else c = C.m[l][(size_t)ty * n + tx];
                if (k) { const u32 r = ((c >> 16 & 255) * (256 - k) + (dirt >> 16 & 255) * k) >> 8, g = ((c >> 8 & 255) * (256 - k) + (dirt >> 8 & 255) * k) >> 8, b = ((c & 255) * (256 - k) + (dirt & 255) * k) >> 8; c = r << 16 | g << 8 | b; m = m * (256 - k) >> 8; }
                if (kind == HF_WET) { const float a = bNoise(X * 22 + G.clock * .5f, Y * 22, 61); c = mixu(c, a > .62f ? 0xD8FFFF : 0x38C8D8, .62f); m = 90; } else if (kind == HF_JAM) { const float a = bNoise(X * 60, Y * 60, 62); c = mixu(0x780818, 0xD82038, a); if (a > .74f) c = 0xFF9098; m = 60; }
                c = shade(c, light);
                if (mir && m) { const u32 q = mir[x]; const u32 r = ((c >> 16 & 255) * (256 - m) + (q >> 16 & 255) * m) >> 8, g = ((c >> 8 & 255) * (256 - m) + (q >> 8 & 255) * m) >> 8, b = ((c & 255) * (256 - m) + (q & 255) * m) >> 8; c = r << 16 | g << 8 | b; }
                o[x] = c;
            }
        }
    }
    // a round thing: kind says which
    void ball(const HvKitchen& K, V3 p, float r, int kind, float turn, int r0, int r1) {
        float X, Y, d; if (!spot(p, X, Y, d)) return; const float R = r * f / d, iz = 1 / (d - r); const int light = std::max(40, (int)K.light[K.cell(p.x, p.y)]); if (X + R < 0 || X - R > w || Y + R < r0 || Y - R > r1) return;
        static const u32 COL[][3] = { { 0x7A4A18, 0xD8A050, 0xFFE0A0 }, { 0x1C6010, 0x58B828, 0xC8F890 }, { 0xA04810, 0xF09028, 0xFFD890 }, { 0x9C7020, 0xF0D060, 0xFFFFD0 }, { 0xA83C04, 0xF88C10, 0xFFE0A0 } }; const u32* c = COL[kind];
        if (R < .8f) { const int x = (int)X, y = (int)Y; if (x >= 0 && x < w && y >= r0 && y < r1 && z[(size_t)y * w + x] < iz) px[(size_t)y * w + x] = shade(c[1], light); return; }
        for (int y = std::max(r0, (int)(Y - R)); y < std::min(r1, (int)(Y + R) + 1); y++) for (int x = std::max(0, (int)(X - R)); x < std::min(w, (int)(X + R) + 1); x++) {
            const float u = (x + .5f - X) / R, v = (y + .5f - Y) / R; float q = hypotf(u, v); if (kind != 1 && kind != 4) q *= 1 + .22f * sinf(atan2f(v, u) * 3 + turn) + .10f * sinf(atan2f(v, u) * 7 + turn * 3); if (kind == 3 && q < .36f) continue;   // crumbs are not round, and a noodle has a hole
            if (q > 1 || z[(size_t)y * w + x] >= iz) continue; const float l = -.5f * u - .7f * v + .5f * sqrtf(std::max(0.f, 1 - q * q)); u32 e = l > .78f ? c[2] : l > .1f ? c[1] : c[0]; if (kind == 4 && bNoise(u * 9 + turn, v * 9, 63) > .7f) e = mixu(e, c[0], .5f);
            z[(size_t)y * w + x] = iz; px[(size_t)y * w + x] = shade(e, light);
        }
    }
    void things(const HvGame& G, const std::vector<HvSpr>* spr, int r0, int r1) {
        const HvKitchen& K = *G.k; for (auto& c : G.crumbs) ball(K, { c.x, c.y, c.z + c.r * .7f }, c.r, c.kind, c.turn, r0, r1); ball(K, { G.ox, G.oy, .038f }, .038f, 4, G.oturn, r0, r1);
        if (!spr) return; for (auto& s : G.socks) sprite(spr[HI_ALL][0], { s.x, s.y, 0 }, .17f, r0, r1, std::max(48, (int)K.light[K.cell(s.x, s.y)]));
        for (auto& i : G.items) { const auto& v = spr[i.what]; sprite(v[(int)(i.t * 9) % v.size()], { i.x, i.y, .035f + .015f * sinf(i.t * 3) }, .15f, r0, r1, 128); }
    }
    void paint(const HvGame& G, const HvEye& e, const std::vector<HvSpr>* spr, int parts) {
        look(G.k->quads, G.k->tex, e); const int n = parts; auto cut = [&](int i) { return h * i / n; };
        hvSplit(n, [&](int i) { walls(*G.k, cut(i), cut(i + 1)); }); const int top = (int)cy; auto low = [&](int i) { return top + (h - top) * i / n; };   // the floor is all in the lower half
        hvSplit(n, [&](int i) { floor_(G, low(i), low(i + 1), true); }); things(G, spr, 0, h);
    }
};
