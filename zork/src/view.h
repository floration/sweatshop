// view.h - everything you see: the pool of firelight and what it has found, the zorks, the fire itself, the HUD and
// the side panel with its five pages. All of it is flat-coloured triangles pushed through ui.h.
#pragma once
#include "base.h"
#include "game.h"
#include "ui.h"

enum { T_FIRE, T_ZORKS, T_BUILD, T_IDEAS, T_STARS, N_TAB };
static const char* TAB_NAMES[N_TAB] = { "Fire", "Zorks", "Build", "Ideas", "Stars" };
static const float SY = 0.70f;
static const int PW = 236;

struct Particle { float x, y, vx, vy, life, max; u32 col; int type; std::string s; };
struct Walker { int job, target; float p, spd, off, sit; };

struct App {
    Game g; UI ui; int tab; float scroll[N_TAB], contentH[N_TAB]; float autosave; char savePath[600];
    float zoom, time, loftT; bool loftDone; std::vector<Particle> parts; std::vector<Walker> walkers; float sparkAcc, smokeAcc;
    int Ww; float cx, cy; int hoverF, hoverW; bool hoverFire;
    u32 vr;

    void init() { ui.initFont(); tab = 0; for (int i = 0; i < N_TAB; i++) scroll[i] = contentH[i] = 0; autosave = 0; zoom = 0; time = 0; loftT = 0; loftDone = false; sparkAcc = smokeAcc = 0; vr = 12345; ui.mx = ui.my = -100; }

    // ------------------------------------------------------------------ helpers
    float sxOf(float x) const { return cx + x * zoom; }
    float syOf(float y) const { return cy + y * zoom * SY; }
    float lightAt(float d) const { float t = d / (float)g.R; return clampf(1.3f - t * t * 0.95f, 0, 1); }
    static u32 warm(u32 c) { return RGBA(tmin(255, (int)(CR(c) * 1.18f)), (int)(CG(c) * 0.96f), (int)(CB(c) * 0.74f), CA(c)); }
    u32 lit(u32 c, float L) const { return cmix(COL_NIGHT, warm(c), L); }
    void addText(float x, float y, const char* s, u32 col) { Particle p = {}; p.x = x; p.y = y; p.vy = -14; p.life = 0; p.max = 1.3f; p.col = col; p.type = 2; p.s = s; parts.push_back(p); }
    void burst(float x, float y, int n, u32 col, float spd) { for (int i = 0; i < n; i++) { Particle p = {}; float a = rnd(0, 6.283f), v = rnd(0.3f, 1) * spd; p.x = x; p.y = y; p.vx = cosf(a) * v; p.vy = sinf(a) * v - spd * 0.4f; p.max = rnd(0.4f, 0.9f); p.col = col; p.type = 0; parts.push_back(p); } }
    float fireSize() const { return tmin(30.0f, 8.0f + 3.2f * log2f(2.0f + g.P.blaze)) * (0.55f + 0.45f * (float)g.P.heat); }

    // ------------------------------------------------------------------ zork sprite
    void zork(float x, float y, float t, int face, bool tame, u32 carry, bool eyesOnly, float blink, float light) {
        x = floorf(x); y = floorf(y); bool shut = fmodf(blink, 3.7f) < 0.13f;
        u32 eye = shut ? HEX(0x3a3020) : HEX(0xfff2a0); int ex = face < 0 ? -1 : face > 0 ? 1 : 0;
        if (eyesOnly) { if (!shut) { ui.px(x - 1 + ex, y - 3, calpha(eye, 200)); ui.px(x + 1 + ex, y - 3, calpha(eye, 200)); } return; }
        ui.blob(x + 0.5f, y + 0.5f, 3.5f, 1.2f, calpha(COL_INK, 90));
        u32 body = cmix(HEX(0x0b0910), HEX(0x2a2236), light * 0.3f); u32 rim = cmix(body, HEX(0xffa050), light * 0.35f);
        ui.blob(x + 0.5f, y - 2, 3.4f, 2.8f, body); ui.px(x - 2, y - 5, body); ui.px(x + 2, y - 5, body); ui.px(x - 2, y - 6, body);
        ui.px(x - 3 + (face > 0), y - 3, rim);
        bool st = fmodf(t * 6, 2) < 1; ui.px(x - 1, y + (st ? 0 : -1) + 1, body); ui.px(x + 1, y + (st ? -1 : 0) + 1, body);
        ui.px(x - 1 + ex, y - 3, eye); ui.px(x + 1 + ex, y - 3, eye);
        if (tame) { bool f = fmodf(t * 5 + x, 1) < 0.5f; ui.px(x, y - 6, f ? HEX(0xffb040) : HEX(0xff6a20)); if (f) ui.px(x, y - 7, HEX(0xffe080)); }
        if (carry) { ui.rect(x - 2 + 3 * (face >= 0), y - 3, 3, 2, carry); ui.px(x - 2 + 3 * (face >= 0), y - 3, cmix(carry, HEX(0xffffff), 0.4f)); }
    }

    // ------------------------------------------------------------------ features
    void pine(float x, float y, float h, u32 c, u32 dark, u32 trunk) {
        float w = h * 0.42f; ui.rect(floorf(x - tmax(1.0f, h * 0.06f)), floorf(y - h * 0.18f), tmax(1.0f, floorf(h * 0.12f)), floorf(h * 0.18f) + 1, trunk);
        for (int k = 0; k < 3; k++) { float ty = y - h * 0.15f - k * h * 0.25f, tw = w * (1 - k * 0.25f), th = h * 0.42f; ui.tri(x, ty - th, x - tw, ty, x + tw, ty, dark); ui.tri(x, ty - th, x - tw * 0.2f, ty, x + tw, ty, c); }
    }
    void drawFeature(int i, float sx, float sy, float s, float L, bool seen, bool hov) {
        const Feature& f = F(i); u32 h = f.h; float t = time;
        auto C = [&](u32 c) { return seen ? lit(c, L) : cmix(COL_NIGHT, HEX(0x16131c), 0.8f); };
        if (s < 5 && f.kind != F_OBELISK) { u32 dc = f.kind == F_GROVE ? 0x2f5a34 : f.kind == F_POND ? 0x1a3444 : f.kind == F_CRYSTAL ? 0x5cc0d8 : f.kind == F_VEIN ? 0x7a4a3a : f.kind == F_BURROW ? 0x4a3424 : 0x7a7068; ui.rect(floorf(sx) - 1, floorf(sy) - 1, 2, 2, C(HEX(dc))); return; }
        switch (f.kind) {
        case F_GROVE: { int n = 3 + (h & 3); for (int k = 0; k < n; k++) { float ox = (hashf(i, k, 1) - 0.5f) * s * 1.1f, oy = (hashf(i, k, 2) - 0.5f) * s * 0.5f; float th = s * (0.7f + 0.5f * hashf(i, k, 3));
                pine(sx + ox, sy + oy, th, C(HEX(0x3a6e3c)), C(HEX(0x1f4428)), C(HEX(0x5a3a22))); } break; }
        case F_BURROW: { ui.blob(sx, sy, s * 0.5f, s * 0.26f, C(HEX(0x4a3424))); ui.blob(sx, sy - s * 0.05f, s * 0.42f, s * 0.2f, C(HEX(0x5e4430))); ui.blob(sx, sy + s * 0.02f, s * 0.2f, s * 0.12f, HEX(0x050307));
                if (seen && fmodf(t * 0.7f + hashf(i, 0, 4) * 9, 4) > 1.0f) { ui.px(sx - 1, sy, HEX(0xfff2a0)); ui.px(sx + 1, sy, HEX(0xfff2a0)); } break; }
        case F_RUIN: { int n = 3; for (int k = 0; k < n; k++) { float ox = (k - 1) * s * 0.36f, ph = s * (0.4f + 0.6f * hashf(i, k, 5)); float pw = tmax(2.0f, s * 0.16f);
                ui.rect(floorf(sx + ox - pw / 2), floorf(sy - ph), floorf(pw), floorf(ph), C(HEX(0x8a7e72))); ui.rect(floorf(sx + ox + pw / 2 - 1), floorf(sy - ph), 1, floorf(ph), C(HEX(0x5a5048))); ui.rect(floorf(sx + ox - pw / 2) - 1, floorf(sy - ph), floorf(pw) + 2, 1, C(HEX(0xa89a8a))); }
                for (int k = 0; k < 5; k++) ui.px(sx + (hashf(i, k, 6) - 0.5f) * s, sy + (hashf(i, k, 7) - 0.3f) * s * 0.3f, C(HEX(0x6a6058)));
                if (seen && !g.P.used[i]) { float gl = fmodf(t * 0.8f + hashf(i, 1, 8) * 5, 2.2f); if (gl < 0.5f) { float a = sinf(gl / 0.5f * PI); u32 c = calpha(HEX(0xffe080), (int)(255 * a)); float gx = sx + s * 0.2f, gy = sy - s * 0.5f; ui.px(gx, gy, c); ui.px(gx - 1, gy, c); ui.px(gx + 1, gy, c); ui.px(gx, gy - 1, c); ui.px(gx, gy + 1, c); } } break; }
        case F_POND: { ui.blob(sx, sy, s * 0.7f, s * 0.3f, C(HEX(0x26404c))); ui.blob(sx, sy, s * 0.62f, s * 0.24f, C(HEX(0x0e1c26)));
                if (seen) { float dx = -sx + cx, dy = -sy + cy; float d = sqrtf(dx * dx + dy * dy) + 1; for (int k = 0; k < 3; k++) { float w = s * (0.3f - k * 0.08f); float wy = sy - 1 + k * 2 + sinf(t * 2 + k) * 0.5f; ui.rect(floorf(sx + dx / d * s * 0.15f - w / 2), floorf(wy), floorf(w), 1, calpha(HEX(0xff9a40), (int)(160 * L / (1 + k)))); } } break; }
        case F_OUTCROP: { for (int k = 0; k < 3; k++) { float ox = (k - 1) * s * 0.3f + (hashf(i, k, 9) - 0.5f) * s * 0.2f, r = s * (0.22f + 0.15f * hashf(i, k, 10)); ui.blob(sx + ox, sy - r * 0.6f, r, r * 0.8f, C(HEX(0x7c7876))); ui.blob(sx + ox - r * 0.2f, sy - r * 0.85f, r * 0.55f, r * 0.4f, C(HEX(0xb4b0aa))); } break; }
        case F_VEIN: { for (int k = 0; k < 3; k++) { float ox = (k - 1) * s * 0.3f, r = s * (0.2f + 0.14f * hashf(i, k, 11)); ui.blob(sx + ox, sy - r * 0.6f, r, r * 0.8f, C(HEX(0x3e3638))); }
                for (int k = 0; k < 7; k++) ui.px(sx + (hashf(i, k, 12) - 0.5f) * s * 0.8f, sy - hashf(i, k, 13) * s * 0.4f, C(HEX(0xd8784a))); break; }
        case F_CRYSTAL: { if (seen) ui.ring(sx, sy - s * 0.3f, 0, s * 0.9f, 0.8f, calpha(HEX(0x60e0ff), (int)(50 * L)), calpha(HEX(0x60e0ff), 0), 16);
                for (int k = 0; k < 4; k++) { float ox = (k - 1.5f) * s * 0.22f, hh = s * (0.5f + 0.5f * hashf(i, k, 14)), w = s * 0.11f; float lean = (k - 1.5f) * s * 0.08f;
                    ui.tri(sx + ox + lean, sy - hh, sx + ox - w, sy, sx + ox + w, sy, C(HEX(0x4ab0d0))); ui.tri(sx + ox + lean, sy - hh, sx + ox, sy, sx + ox + w, sy, C(HEX(0x9cf4ff))); } break; }
        case F_OBELISK: { float w = tmax(3.0f, s * 0.26f), hh = tmax(8.0f, s * 1.3f); static const u32 RUNE[6] = { 0xffc060, 0xff7a4a, 0x8cf0ff, 0xd0a0ff, 0x9ce07a, 0xff5050 };
                ui.blob(sx, sy, w * 1.4f, w * 0.4f, seen ? calpha(COL_INK, 120) : 0); ui.tri(sx - w / 2, sy - hh, sx + w / 2, sy - hh, sx, sy - hh - w * 0.7f, C(HEX(0x3a3440)));
                ui.rect(floorf(sx - w / 2), floorf(sy - hh), floorf(w), floorf(hh), C(HEX(0x2e2a34))); ui.rect(floorf(sx - w / 2), floorf(sy - hh), tmax(1.0f, floorf(w * 0.3f)), floorf(hh), C(HEX(0x4e4656)));
                if (seen) { u32 rc = HEX(RUNE[f.sub % 6]); float pulse = 0.6f + 0.4f * sinf(t * 2 + f.sub); for (int k = 0; k < (int)(hh / 4); k++) if (hashf(i, k, 15) < 0.7f) ui.rect(floorf(sx - 1 + (hashf(i, k, 16) < 0.5f ? 1 : 0)), floorf(sy - hh + 3 + k * 4), 1 + (hashf(i, k, 17) < 0.4f), 2, calpha(rc, (int)(255 * pulse)));
                    ui.ring(sx, sy - hh * 0.5f, 0, w * 2.5f, 1.4f, calpha(rc, 30), calpha(rc, 0), 16); } break; }
        case F_EDGE: { float w = s * 0.6f, hh = s * 0.9f; ui.rect(floorf(sx - w), floorf(sy - hh), floorf(w * 0.25f), floorf(hh), C(HEX(0xe8e0ff))); ui.rect(floorf(sx + w * 0.75f), floorf(sy - hh), floorf(w * 0.25f), floorf(hh), C(HEX(0xe8e0ff)));
                ui.rect(floorf(sx - w), floorf(sy - hh - w * 0.25f), floorf(w * 2), floorf(w * 0.25f), C(HEX(0xffffff))); ui.rect(floorf(sx - w * 0.75f), floorf(sy - hh), floorf(w * 1.5f), floorf(hh), calpha(HEX(0xfff4d0), 120)); break; }
        }
        if (hov) { float r = tmax(6.0f, s * 0.7f); ui.ring(sx, sy - s * 0.3f, r, r + 1, 0.8f, calpha(HEX(0xffe0a0), 140), calpha(HEX(0xffe0a0), 140), 24); }
    }
    const Feature& F(int i) const { return g.F[i]; }

    // ------------------------------------------------------------------ the world
    void drawWorld(float dt) {
        Ww = ui.W - PW; cx = Ww * 0.5f; cy = ui.H * 0.5f + 8;
        float zt = tmin((Ww * 0.5f - 8) / (float)g.Rbase, (ui.H * 0.5f - 22) / ((float)g.Rbase * SY)); zt = tmin(zt, 4.0f);
        if (zoom <= 0) zoom = zt; else zoom = expf(lerpf(logf(zoom), logf(zt), 1 - expf(-dt * 2.5f)));
        ui.clip(0, 0, Ww, ui.H);
        ui.vgrad(0, 0, (float)Ww, (float)ui.H, HEX(0x0a0812), HEX(0x050407));
        // stars thrown up by earlier fires, and a zork constellation once there are seven
        { static const float SP[7][2] = { {0.10f,0.62f},{0.0f,0.25f},{0.22f,0.0f},{0.62f,0.02f},{0.86f,0.3f},{0.74f,0.66f},{0.42f,0.32f} };
          float bx = Ww - 74.0f, by = 10, sc = 58; int ns = g.P.stars;
          if (ns >= 7) { u32 lc = calpha(HEX(0x8cb8ff), 60); for (int k = 0; k < 6; k++) { int a = k, b = (k + 1) % 6; float x0 = bx + SP[a][0] * sc, y0 = by + SP[a][1] * sc * 0.8f, x1 = bx + SP[b][0] * sc, y1 = by + SP[b][1] * sc * 0.8f; int n = (int)(fabsf(x1 - x0) + fabsf(y1 - y0)); for (int q = 0; q < n; q += 2) ui.px(lerpf(x0, x1, q / (float)n), lerpf(y0, y1, q / (float)n), lc); } }
          for (int k = 0; k < ns && k < 40; k++) { float x, y; if (k < 7) { x = bx + SP[k][0] * sc; y = by + SP[k][1] * sc * 0.8f; } else { x = 8 + hashf(k, 1, 77) * (Ww - 16); y = 6 + hashf(k, 2, 77) * 40; }
              float tw = 0.7f + 0.3f * sinf(time * (1.5f + k * 0.3f) + k); u32 c = calpha(HEX(0xfff4d8), (int)(255 * tw)); ui.px(x, y, c); if (k < 7 || tw > 0.85f) { u32 c2 = calpha(HEX(0xffd8a0), (int)(110 * tw)); ui.px(x - 1, y, c2); ui.px(x + 1, y, c2); ui.px(x, y - 1, c2); ui.px(x, y + 1, c2); } } }
        // motes drifting in the dark
        for (int k = 0; k < 40; k++) { float x = fmodf(hashf(k, 3, 9) * Ww + time * (2 + hashf(k, 4, 9) * 4), (float)Ww), y = fmodf(hashf(k, 5, 9) * ui.H + sinf(time * 0.5f + k) * 6 + ui.H, (float)ui.H); float a = 0.5f + 0.5f * sinf(time * 1.3f + k * 2);
            ui.px(x, y, calpha(HEX(0x7a6aa0), (int)(40 * a))); }
        // the pool of light
        float R = (float)g.R * zoom, fl = 1 + 0.012f * sinf(time * 7.3f) + 0.008f * sinf(time * 13.1f); R *= fl;
        { static const float T[7] = { 0, 0.12f, 0.3f, 0.52f, 0.72f, 0.88f, 1.0f }; u32 hc = cmix(HEX(0x6a3c20), HEX(0x8a5228), (float)g.flare * 3);
          u32 C[7] = { hc, HEX(0x5a3420), HEX(0x42281a), HEX(0x2e1d15), HEX(0x1d1411), HEX(0x110d0e), COL_NIGHT };
          float hk = 0.45f + 0.55f * (float)g.P.heat; for (int k = 0; k < 6; k++) C[k] = cmix(COL_NIGHT, C[k], hk);
          for (int k = 0; k < 6; k++) ui.ring(cx, cy, R * T[k], R * T[k + 1], SY, C[k], C[k + 1], 72);
          for (int k = 0; k < 90; k++) { float a = hashf(k, (int)(time * 2), 31) * 6.283f, d = R * (0.86f + 0.16f * hashf(k, (int)(time * 2), 32)); ui.px(cx + cosf(a) * d, cy + sinf(a) * d * SY, (k & 1) ? HEX(0x15100f) : HEX(0x0d0a0c)); } }
        // grass and pebbles: a grid whose cell size follows the zoom so the density on screen stays the same
        { float cs = 1; while (cs * zoom < 11) cs *= 2; int lv = (int)log2f(cs) + 40; int n = (int)ceilf((float)g.R / cs) + 1;
          for (int iy = -n; iy <= n; iy++) for (int ix = -n; ix <= n; ix++) { u32 h = hash2(ix, iy, (u32)lv * 977u + g.P.seed); float wx = (ix + ((h >> 8) & 255) / 255.0f) * cs, wy = (iy + ((h >> 16) & 255) / 255.0f) * cs;
              float d = sqrtf(wx * wx + wy * wy); if (d > g.R * fl) continue; float L = lightAt(d); if (L < 0.04f) continue; float sx = floorf(sxOf(wx)), sy = floorf(syOf(wy)); if ((sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) / (SY * SY) < 14 * 14) continue;
              int k = h & 15; if (k < 5) { u32 c = lit(HEX(k < 2 ? 0x3e5a2a : 0x52683a), L); float sway = sinf(time * 1.7f + wx * 0.05f) * 0.6f; ui.px(sx, sy, c); ui.px(sx - 1 + (sway > 0.3f), sy - 1, c); ui.px(sx + 1, sy - 1 - (k & 1), c); if (k == 0) ui.px(sx, sy - 2, c); }
              else if (k < 7) { ui.rect(sx, sy, 2, 1, lit(HEX(0x6a625a), L)); ui.px(sx, sy - 1, lit(HEX(0x8a827a), L)); }
              else if (k == 7 && (h >> 24) < 40) { ui.px(sx, sy - 1, lit(HEX(0xd8c060), L)); ui.px(sx, sy, lit(HEX(0x3e5a2a), L)); } } }
        // features, drawn back to front
        hoverF = -1; std::vector<std::pair<float, int>> order; float best = 1e9;
        bool inWorld = ui.mx >= 0 && ui.mx < Ww && ui.my >= 0 && ui.my < ui.H;
        for (int i = 0; i < g.nF; i++) { const Feature& f = F(i); bool seen = g.P.seen[i]; float lim = f.kind == F_OBELISK || f.kind == F_EDGE ? 2.2f : 1.3f; if (!seen && f.r > g.R * lim) continue;
            float sx = sxOf(f.x), sy = syOf(f.y); if (sx < -40 || sx > Ww + 40 || sy < -60 || sy > ui.H + 40) continue; float s = f.size * zoom; if (seen && (sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) < 18 * 18) continue;
            order.push_back(std::make_pair(sy, i));
            if (seen && inWorld) { float hs = tmax(6.0f, s * 0.7f); float dx = ui.mx - sx, dy = ui.my - (sy - s * 0.3f); float dd = dx * dx + dy * dy; if (dd < hs * hs && dd < best) { best = dd; hoverF = i; } } }
        std::sort(order.begin(), order.end());
        for (auto& o : order) { int i = o.second; const Feature& f = F(i); float d = sqrtf(f.x * f.x + f.y * f.y); drawFeature(i, sxOf(f.x), syOf(f.y), tmax(4.0f, f.size * zoom), lightAt(d), g.P.seen[i] != 0, i == hoverF); }
        drawWalkers(dt);
        drawWild();
        drawFire(dt);
        drawParticles(dt);
        ui.noClip();
    }

    // ------------------------------------------------------------------ tamed zorks going about their jobs
    int pickTarget(int job) {
        int kind = job == J_GATHER ? F_GROVE : job == J_MASON ? F_OUTCROP : job == J_DELVE ? F_VEIN : job == J_GLAZE ? F_CRYSTAL : -1; if (kind < 0) return -1;
        int n = 0; for (int i = 0; i < g.nF; i++) if (g.P.seen[i] && F(i).kind == kind) n++; if (!n) return -1; int k = (int)(rnd() * n); for (int i = 0; i < g.nF; i++) if (g.P.seen[i] && F(i).kind == kind && k-- == 0) return i; return -1;
    }
    void drawWalkers(float dt) {
        static const int CAPS[N_JOB + 1] = { 14, 10, 9, 9, 7, 8 }; int want[N_JOB + 1], have[N_JOB + 1] = {};
        for (int j = 0; j < N_JOB; j++) want[j] = tmin(g.P.job[j], CAPS[j]); want[N_JOB] = tmin(tmax(0, g.idle()), CAPS[N_JOB]);
        for (size_t k = 0; k < walkers.size();) { Walker& w = walkers[k]; if (have[w.job] >= want[w.job] || (w.target >= 0 && !g.P.seen[w.target])) { walkers.erase(walkers.begin() + k); continue; } have[w.job]++; k++; }
        for (int j = 0; j <= N_JOB; j++) while (have[j] < want[j]) { Walker w; w.job = j; w.target = j < N_JOB ? pickTarget(j) : -1; w.p = rnd(0, 2); w.spd = rnd(0.13f, 0.2f); w.off = rnd(0, 6.283f); w.sit = 0; walkers.push_back(w); have[j]++; }
        float fs = fireSize(); int stokeN = 0, idleN = 0;
        for (Walker& w : walkers) {
            if (w.job == J_STOKE) { int k = stokeN++; float a = PI * 0.15f + k * (PI * 0.7f / tmax(1, want[J_STOKE] - 1)) + PI; if (want[J_STOKE] == 1) a = PI * 1.5f; a = -a; float r = fs + 7;
                float x = cx + cosf(a) * r, y = cy + 3 + sinf(a) * r * 0.55f + 4; bool fan = fmodf(time * 3 + k, 1) < 0.5f; zork(x, y - (fan ? 1 : 0), time + k, x < cx ? 1 : -1, true, 0, false, time + k * 1.7f, 1);
                if (fan) ui.px(x + (x < cx ? 3 : -3), y - 3, HEX(0x0b0910)); continue; }
            if (w.job == N_JOB) { int k = idleN++; w.off += dt * (0.2f + 0.05f * (k % 3)); float r = fs + 16 + (k % 3) * 6; float x = cx + cosf(w.off) * r, y = cy + 4 + sinf(w.off) * r * 0.5f;
                zork(x, y, time + k, -sinf(w.off) > 0 ? 1 : -1, true, 0, false, time + k * 2.3f, 1); continue; }
            if (w.target < 0) { w.target = pickTarget(w.job); if (w.target < 0) continue; }
            const Feature& f = F(w.target); float tx = sxOf(f.x), ty = syOf(f.y) + 2; float d = sqrtf((tx - cx) * (tx - cx) + (ty - cy) * (ty - cy)) + 1;
            w.p += dt * w.spd * tmin(3.0f, 90.0f / d) * 1.4f; if (w.p >= 2) { w.p -= 2; w.target = pickTarget(w.job); continue; }
            float sx0 = cx + cosf(w.off) * (fs + 6), sy0 = cy + 4 + sinf(w.off) * (fs + 6) * 0.5f; float q = w.p < 1 ? w.p : 2 - w.p; q = q * q * (3 - 2 * q);
            float x = lerpf(sx0, tx, q), y = lerpf(sy0, ty, q); if (q > 0.97f) y += (fmodf(time * 6, 1) < 0.5f) ? -1 : 0;
            static const u32 CARRY[N_JOB] = { 0x8a5a32, 0, 0x9a9690, 0xc87a5a, 0x8ce8f0 }; u32 carry = w.p > 1 ? HEX(CARRY[w.job]) : 0;
            int face = (w.p < 1) == (tx > sx0) ? 1 : -1; float L = lightAt(sqrtf(((x - cx) / zoom) * ((x - cx) / zoom) + ((y - cy) / zoom / SY) * ((y - cy) / zoom / SY)));
            zork(x, y, time * 1.3f + w.off, face, true, carry, false, time + w.off, L);
        }
    }
    void drawWild() {
        hoverW = -1; float best = 1e9;
        for (size_t k = 0; k < g.wild.size(); k++) { const Wild& z = g.wild[k]; float sx = sxOf(z.x), sy = syOf(z.y); float d = sqrtf(z.x * z.x + z.y * z.y); bool inLight = d <= g.R * 1.02;
            if (z.state == 2) { float t = z.blink / 0.6f; float hop = sinf(t * PI) * 8; zork(sx, sy - hop, time, 0, true, 0, false, 1, 1); if (z.group > 1) ui.text(sx + 4, sy - hop - 10, ("x" + std::to_string(z.group)).c_str(), COL_GOLD); continue; }
            int face = z.state == 1 ? (z.x > 0 ? 1 : -1) : (z.x > 0 ? -1 : 1);
            zork(sx, sy, time * (z.state == 1 ? 2.0f : 1.2f) + z.wob, face, false, z.state == 1 ? HEX(0xffa040) : 0, !inLight, z.blink, lightAt(d));
            if (inLight && z.group > 1) ui.text(sx + 4, sy - 11, ("x" + std::to_string(z.group)).c_str(), calpha(COL_DIM, 200));
            if (z.state == 1 && fmodf(time * 4, 1) < 0.5f) ui.px(sx + face * 3, sy - 6, HEX(0xffe080));
            if (inLight && ui.mx < Ww) { float dx = ui.mx - sx, dy = ui.my - (sy - 3); float dd = dx * dx + dy * dy; if (dd < 9 * 9 && dd < best) { best = dd; hoverW = (int)k; } } }
        if (hoverW >= 0) { const Wild& z = g.wild[hoverW]; float sx = sxOf(z.x), sy = syOf(z.y); ui.box(floorf(sx) - 5, floorf(sy) - 8, 11, 11, calpha(HEX(0xfff2a0), 160)); }
    }

    // ------------------------------------------------------------------ the fire
    void drawFire(float dt) {
        float fs = fireSize(), x = cx, y = cy + 2; float lift = 0;
        if (loftT > 0) { float t = tmin(loftT, 1.2f); lift = t * t * ui.H * 0.9f; }
        float heat = (float)g.P.heat; float k = 1 + 0.25f * g.flare;
        ui.ring(x, y - lift - fs * 0.3f, 0, fs * 2.6f * k, 0.8f, calpha(HEX(0xff9a40), (int)(55 * heat)), calpha(HEX(0xff6a20), 0), 24);
        if (lift < 1) { u32 lg = HEX(0x5a3a22), ld = HEX(0x3a2416); float lw = fs * 0.9f; ui.quadP(x - lw, y - 1, x + lw * 0.8f, y + 2, x + lw * 0.8f, y + 4, x - lw, y + 1, lg, lg, ld, ld); ui.quadP(x - lw * 0.8f, y + 2, x + lw, y - 1, x + lw, y + 1, x - lw * 0.8f, y + 4, ld, ld, lg, lg);
            for (int i = 0; i < 6; i++) ui.px(x - lw * 0.6f + i * lw * 0.25f, y + 1 + (i & 1), (fmodf(time * 3 + i, 1) < 0.5f) ? HEX(0xff6a20) : HEX(0xc03a10)); }
        float by = y - lift;
        static const u32 FC[4] = { 0xc8381a, 0xff7a26, 0xffc04a, 0xfff2c0 };
        for (int layer = 0; layer < 4; layer++) { float lf = 1 - layer * 0.22f; int n = 5 - layer;
            for (int i = 0; i < n; i++) { float u = n == 1 ? 0 : (i / (float)(n - 1) - 0.5f); float bx = x + u * fs * 1.1f * lf; float hh = fs * (1.5f - fabsf(u) * 1.3f) * lf * (0.75f + 0.25f * sinf(time * (9 + i * 2.3f) + layer * 1.7f + i)) * (0.5f + 0.5f * heat) * k;
                float sway = sinf(time * 4.3f + i * 1.9f + layer) * fs * 0.12f; float w = fs * 0.32f * lf;
                ui.tri(bx + sway, by - hh, bx - w, by, bx + w, by, HEX(FC[layer])); } }
        // sparks and smoke
        sparkAcc += dt * (4 + 10 * heat + 30 * g.flare); while (sparkAcc > 1) { sparkAcc -= 1; Particle p = {}; p.x = x + rnd(-fs * 0.5f, fs * 0.5f); p.y = by - fs * 0.6f; p.vx = rnd(-6, 6); p.vy = rnd(-26, -12); p.max = rnd(0.7f, 1.6f); p.col = rnd() < 0.5f ? HEX(0xffc050) : HEX(0xff7a2a); p.type = 1; parts.push_back(p); }
        smokeAcc += dt * 3; while (smokeAcc > 1) { smokeAcc -= 1; Particle p = {}; p.x = x + rnd(-fs * 0.3f, fs * 0.3f); p.y = by - fs * 1.2f; p.vx = rnd(-2, 4); p.vy = rnd(-12, -7); p.max = rnd(2, 3.5f); p.col = HEX(0x2a2430); p.type = 3; parts.push_back(p); }
        hoverFire = ui.mx < Ww && fabsf(ui.mx - x) < fs * 0.9f + 3 && ui.my > by - fs * 1.6f && ui.my < y + 5;
    }
    void drawParticles(float dt) {
        for (size_t k = 0; k < parts.size();) { Particle& p = parts[k]; p.life += dt; if (p.life >= p.max) { parts[k] = parts.back(); parts.pop_back(); continue; } float t = p.life / p.max;
            p.x += p.vx * dt; p.y += p.vy * dt;
            if (p.type == 0) { p.vy += 60 * dt; ui.px(p.x, p.y, calpha(p.col, (int)(255 * (1 - t)))); }
            else if (p.type == 1) { p.vx += sinf(time * 5 + k) * 20 * dt; ui.px(p.x, p.y, cmix(p.col, HEX(0x801808), t)); if (t < 0.3f) ui.px(p.x, p.y + 1, calpha(p.col, 90)); }
            else if (p.type == 3) { float r = 1.5f + t * 4; ui.blob(p.x, p.y, r, r * 0.8f, calpha(p.col, (int)(70 * (1 - t) * tmin(1.0f, t * 4)))); }
            else if (p.type == 2) { p.vy *= 1 - dt * 1.5f; int a = (int)(255 * tmin(1.0f, (1 - t) * 2.5f)); ui.textC(p.x, p.y, p.s.c_str(), calpha(p.col, a), 1, 0); }
            k++; }
    }

    // ------------------------------------------------------------------ react to what the simulation did
    void eat() {
        for (const Event& e : g.ev) {
            float sx = sxOf(e.x), sy = syOf(e.y);
            switch (e.type) {
            case EV_STOKE: { float fs = fireSize(); addText(cx + rnd(-6, 6), cy - fs * 1.5f, ("+" + std::string(fmtN(e.v))).c_str(), COL_GOLD); burst(cx, cy - fs * 0.5f, 6, HEX(0xffb040), 40); break; }
            case EV_CHOP: addText(sx, sy - 12, ("+" + std::string(fmtN(e.v)) + " wood").c_str(), HEX(0xd8a878)); burst(sx, sy - 6, 5, HEX(0x8a6a3a), 30); break;
            case EV_SEARCH: addText(sx, sy - 14, ("+" + std::string(fmtN(e.v))).c_str(), COL_GOLD); burst(sx, sy - 8, 12, HEX(0xffe080), 45); break;
            case EV_TAME: burst(sx, sy - 4, 10, HEX(0xfff2a0), 40); addText(sx, sy - 14, e.idx > 1 ? ("+" + std::to_string(e.idx) + " zorks").c_str() : "+1 zork", COL_BLUE); break;
            case EV_SNARE: addText(sxOf(e.x * 0.95f), syOf(e.y * 0.95f), e.idx > 1 ? ("snared x" + std::to_string(e.idx)).c_str() : "snared!", calpha(COL_BLUE, 200)); break;
            case EV_STEAL: addText(sx, sy - 12, ("-" + std::string(fmtN(e.v))).c_str(), COL_BAD); break;
            case EV_RECOVER: addText(sx, sy - 12, ("+" + std::string(fmtN(e.v))).c_str(), COL_GOLD); burst(sx, sy - 4, 12, HEX(0xffa040), 50); break;
            case EV_SHOO: addText(sx, sy - 12, ("+" + std::string(fmtN(e.v))).c_str(), COL_GOLD); break;
            case EV_REVEAL: { const Feature& f = F(e.idx); if (f.kind == F_OBELISK || f.kind == F_EDGE) burst(sx, sy - f.size * zoom, 30, HEX(0xfff0c0), 60); else burst(sx, sy - 4, 6, HEX(0xffd890), 25); break; }
            }
        }
        g.ev.clear();
    }

    // ------------------------------------------------------------------ world input
    void worldInput() {
        if (!ui.pressed || ui.consumed || ui.mx >= Ww || loftT > 0) return;
        if (hoverW >= 0) { ui.consumed = true; g.tame(hoverW); return; }
        if (hoverFire) { ui.consumed = true; g.stoke(true); return; }
        if (hoverF >= 0) { const Feature& f = F(hoverF); if (f.kind == F_GROVE) { ui.consumed = true; g.chop(hoverF); } else if (f.kind == F_RUIN && !g.P.used[hoverF]) { ui.consumed = true; g.search(hoverF); } }
    }
    void worldTips() {
        if (ui.mx >= Ww || !ui.tip.empty()) return; char b[400];
        if (hoverW >= 0) { const Wild& z = g.wild[hoverW]; if (z.state == 1) ui.setTip("A thief with your embers! Click it to get them back, twice over."); else if (g.P.zorks >= g.housing) ui.setTip("A wild zork. The huts are full: click to shoo it off (it drops a few embers). Build huts to keep them."); else { snprintf(b, sizeof b, "A wild zork%s. Click it before it reaches the fire and it's yours.", z.group > 1 ? " band" : ""); ui.setTip(b); } return; }
        if (hoverFire) { snprintf(b, sizeof b, "The fire. Click to stoke it: +%s embers and a flare of light.", fmtN(g.clickVal)); ui.setTip(b); return; }
        if (hoverF >= 0) { const Feature& f = F(hoverF);
            switch (f.kind) {
            case F_GROVE: snprintf(b, sizeof b, "A grove. Click to gather wood by hand (+%d). Room for 4 gatherers.", g.has(I_BUNDLES) ? 3 : 1); break;
            case F_BURROW: snprintf(b, sizeof b, "A zork burrow. Every burrow the light finds brings zorks to the fire more often."); break;
            case F_RUIN: if (g.P.used[hoverF]) snprintf(b, sizeof b, "A ruin. Already searched."); else snprintf(b, sizeof b, "A ruin. Something glints. Click to search it."); break;
            case F_POND: snprintf(b, sizeof b, "A black pond. It throws the firelight back: light reaches 2%% further for each pond found."); break;
            case F_OUTCROP: snprintf(b, sizeof b, "A stone outcrop. Room for 3 masons."); break;
            case F_VEIN: snprintf(b, sizeof b, "An iron vein. Room for 3 delvers."); break;
            case F_CRYSTAL: snprintf(b, sizeof b, "A crystal bed. Room for 2 glaziers."); break;
            case F_OBELISK: snprintf(b, sizeof b, "%s. %s", OB_NAME[f.sub], OB_LORE[f.sub]); break;
            case F_EDGE: snprintf(b, sizeof b, "The Rim of the World. Everything is found."); break;
            }
            ui.setTip(b); }
    }

    // ------------------------------------------------------------------ HUD over the world
    void drawHud() {
        ui.text(8, 7, "ZORKFIRE", COL_FIRE, 2, 3);
        char b[200]; snprintf(b, sizeof b, "Light reaches %s paces", fmtN(g.R)); ui.text(9, 28, b, cmix(COL_TEXT, COL_FIRE, 0.3f));
        if (g.P.heat < 0.97) { ui.text(9, 39, g.P.res[R_WOOD] <= 0 ? "The fire is starving for wood!" : "The fire is catching again...", g.P.res[R_WOOD] <= 0 ? COL_BAD : COL_DIM); ui.bar(9, 49, 80, 4, g.P.heat, COL_FIRE); }
        // the next landmark
        { double nr = 0; const char* nm = 0; for (int k = 0; k < 6; k++) if (!g.ob[k]) { nr = OB_R[k]; nm = "Something tall stands in the dark"; break; } if (!nm && !g.ob[6]) { nr = EDGE_R; nm = "The dark has an edge, somewhere"; }
          if (nm) { float y = (float)ui.H - 14; snprintf(b, sizeof b, "%s: %s paces", nm, fmtN(nr)); double fr = log(tmax(1.0, g.R / 36)) / log(nr / 36); ui.text(9, y - 9, b, COL_DIM); ui.bar(9, y, 140, 4, fr, HEX(0xc8a0ff)); } }
        // messages
        { float y = (float)ui.H - 30; int shown = 0; for (int k = (int)g.log.size() - 1; k >= 0 && shown < 5; k--) { const Msg& m = g.log[k]; float a = clampf((16 - m.t) / 3, 0, 1); if (a <= 0) break; int h = ui.wrapH((float)Ww - 20, m.s.c_str()); y -= h; if (y < 60) break;
              u32 c = calpha(m.col, (int)(255 * a)); ui.wrap(10, y, (float)Ww - 20, m.s.c_str(), c); y -= 2; shown++; } }
    }

    // ------------------------------------------------------------------ the side panel
    void resRow(float x, float y, int r) {
        ui.icon(x, y + 1, r); ui.text(x + 8, y, RES_NAME[r], COL_DIM); char b[80];
        snprintf(b, sizeof b, "%s / %s", fmtI(g.P.res[r]), fmtN(g.cap[r])); bool full = g.P.res[r] >= g.cap[r] - 1e-6; ui.text(x + 50, y, b, full ? COL_GOLD : COL_TEXT);
        double rt = r == R_WOOD ? g.netWood : g.rate[r]; if (rt != 0 || r == R_WOOD) { snprintf(b, sizeof b, "%s%s/s", rt >= 0 ? "+" : "", fmtN(rt)); ui.textR(x + PW - 14, y, b, rt >= 0 ? COL_GOOD : COL_BAD); }
        if (ui.hover(x, y - 1, PW - 10, 10)) { char t[300]; if (r == R_WOOD) snprintf(t, sizeof t, "Wood. Gatherers bring %s/s and the fire burns %s/s. If it runs out the fire shrinks. Caches raise the limit.", fmtN(g.rate[R_WOOD]), fmtN(g.burn)); else snprintf(t, sizeof t, "%s. Caches raise the limit.", RES_NAME[r]); ui.setTip(t); }
    }
    bool rowButton(float x, float y, float w, float h, bool enabled, bool can) {
        bool hv = ui.hover(x, y, w, h); u32 fill = !enabled ? HEX(0x140f0e) : hv ? HEX(0x2c1f1a) : HEX(0x1d1614); ui.panel(x, y, w, h, fill, can && enabled ? HEX(0x8a5a36) : COL_EDGE);
        if (hv && ui.pressed && !ui.consumed) { ui.consumed = true; if (enabled && can) return true; sfx(S_ERR, 0.25f); } return false;
    }
    void drawPanel() {
        float x0 = (float)(ui.W - PW); ui.noClip(); ui.rect(x0, 0, (float)PW, (float)ui.H, COL_PANEL); ui.rect(x0, 0, 1, (float)ui.H, COL_EDGE); ui.rect(x0 + 1, 0, 1, (float)ui.H, HEX(0x0a0807));
        float x = x0 + 7, y = 6; char b[200];
        ui.icon(x, y + 4, R_EMBER); ui.text(x + 9, y, fmtI(g.P.res[R_EMBER]), COL_GOLD, 2, 2); snprintf(b, sizeof b, "+%s/s", fmtN(g.eps)); ui.textR(x0 + PW - 7, y + 4, b, COL_GOOD);
        if (ui.hover(x0, y, PW, 16)) { snprintf(b, sizeof b, "Embers: the fire's currency. The fire makes %s a second; stoking it by hand gives %s.", fmtN(g.eps), fmtN(g.clickVal)); ui.setTip(b); }
        y += 20; resRow(x, y, R_WOOD); y += 10;
        if (g.P.everStone) { resRow(x, y, R_STONE); y += 10; } if (g.P.everIron) { resRow(x, y, R_IRON); y += 10; } if (g.P.everGlass) { resRow(x, y, R_GLASS); y += 10; }
        { int idle = g.idle(); snprintf(b, sizeof b, "%d / %d", g.P.zorks, g.housing); ui.blob(x + 2.5f, y + 4, 2.5f, 2.2f, HEX(0x2a2236)); ui.px(x + 1, y + 3, HEX(0xfff2a0)); ui.px(x + 3, y + 3, HEX(0xfff2a0)); ui.text(x + 8, y, "Zorks", COL_DIM); ui.text(x + 50, y, b, g.P.zorks >= g.housing ? COL_GOLD : COL_TEXT);
          if (idle > 0) { snprintf(b, sizeof b, "%d idle", idle); ui.textR(x0 + PW - 7, y, b, fmodf(time, 1) < 0.6f ? COL_BLUE : COL_DIM); } if (ui.hover(x0, y - 1, PW, 10)) ui.setTip("Tamed zorks and the room in your huts. Idle zorks want jobs: see the Zorks page."); }
        y += 13;
        // tabs
        int nt = (g.canLoft() || g.P.stars > 0) ? N_TAB : N_TAB - 1; float tw = (PW - 12) / (float)nt;
        for (int t = 0; t < nt; t++) { float tx = x0 + 6 + t * tw; bool on = tab == t; bool hv = ui.hover(tx, y, tw - 2, 13); bool dot = false;
            if (t == T_IDEAS) for (int i = 0; i < N_IDEA; i++) if (!g.P.idea[i] && g.ideaReady(i) && g.afford(g.ideaCost(i))) dot = true;
            if (t == T_ZORKS && g.idle() > 0) for (int j = 0; j < N_JOB; j++) if (g.P.job[j] < g.slots[j]) dot = true;
            if (t == T_STARS && g.canLoft() && g.loftGain() >= 1 && g.P.stars == 0) dot = true;
            ui.panel(tx, y, tw - 2, 13, on ? HEX(0x3a2418) : hv ? HEX(0x261a15) : HEX(0x1a1311), on ? COL_FIRE : COL_EDGE); ui.textC(tx + (tw - 2) / 2, y + 3, TAB_NAMES[t], on ? COL_GOLD : COL_TEXT, 1, 1);
            if (dot) { u32 dc = fmodf(time * 2, 1) < 0.5f ? COL_GOLD : COL_FIRE; ui.rect(tx + tw - 7, y + 2, 2, 2, dc); }
            if (hv && ui.pressed && !ui.consumed) { ui.consumed = true; tab = t; sfx(S_CLICK, 0.4f); } }
        if (tab >= nt) tab = 0;
        y += 16; float top = y, bot = (float)ui.H - 4;
        if (ui.hover(x0, top, PW, bot - top) && ui.wheel) { scroll[tab] -= ui.wheel * 24; }
        scroll[tab] = clampf(scroll[tab], 0, tmax(0.0f, contentH[tab] - (bot - top)));
        ui.clip((int)x0 + 2, (int)top, (int)(x0 + PW), (int)bot);
        float cy0 = top - scroll[tab]; float yy = cy0;
        switch (tab) { case T_FIRE: yy = pageFire(x0 + 6, yy); break; case T_ZORKS: yy = pageZorks(x0 + 6, yy); break; case T_BUILD: yy = pageBuild(x0 + 6, yy); break; case T_IDEAS: yy = pageIdeas(x0 + 6, yy); break; case T_STARS: yy = pageStars(x0 + 6, yy); break; }
        contentH[tab] = yy - cy0 + 4; ui.noClip();
        if (contentH[tab] > bot - top) { float h = (bot - top) * (bot - top) / contentH[tab], p = scroll[tab] / (contentH[tab] - (bot - top)); ui.rect(x0 + PW - 3, top + p * (bot - top - h), 2, h, COL_EDGE_HI); }
    }
    float W_() const { return (float)PW - 12; }

    float pageFire(float x, float y) {
        char b[300]; float w = W_();
        ui.text(x, y, "The Fire", COL_FIRE, 1, 2); snprintf(b, sizeof b, "blaze %d", g.P.blaze); ui.textR(x + w, y, b, COL_GOLD); y += 12;
        { Game::Cost c = g.blazeCost(); bool can = g.afford(c), fit = g.fits(c); float h = 26; bool clicked = rowButton(x, y, w, h, fit, can);
          ui.text(x + 5, y + 4, "Feed the fire", can ? COL_TEXT : COL_DIM); ui.textR(x + w - 5, y + 4, "+1 blaze", COL_DIM); ui.costLine(x + 5, y + 15, g, c.c);
          if (ui.hover(x, y, w, h)) { snprintf(b, sizeof b, "Bigger fire: more embers, and the light reaches %d%% further. A bigger fire also burns more wood.%s", g.has(I_BONFIRE) ? 11 : 9, fit ? "" : " (Costs more wood than you can store: build Caches.)"); ui.setTip(b); }
          if (clicked) g.buyBlaze(); y += h + 5; }
        auto stat = [&](const char* k, const char* v, u32 c) { ui.text(x + 2, y, k, COL_DIM); ui.textR(x + w, y, v, c); y += 10; };
        stat("Embers a second", fmtN(g.eps), COL_GOLD);
        stat("Stoke by hand", ("+" + std::string(fmtN(g.clickVal))).c_str(), COL_GOLD);
        stat("Wood burned a second", fmtN(g.burn), HEX(0xd8a878));
        stat("Light", (std::string(fmtN(g.R)) + " paces").c_str(), COL_TEXT);
        snprintf(b, sizeof b, "%.0f%%", g.P.heat * 100); stat("Heat", b, g.P.heat > 0.95 ? COL_GOOD : COL_BAD);
        y += 2; y += ui.wrap(x + 2, y, w - 4, "Click the fire to stoke it. Click groves for wood and glinting ruins to search them. Catch the zorks that creep in from the dark before they reach the fire.", COL_DIM, 10) + 4;
        int nr = 0; for (int r = 0; r < N_RELIC; r++) nr += g.P.relic[r];
        if (nr) { ui.text(x, y, "Relics", COL_FIRE, 1, 2); y += 12; for (int r = 0; r < N_RELIC; r++) if (g.P.relic[r]) { snprintf(b, sizeof b, "%s%s", RELIC_NAME[r], g.P.relic[r] > 1 ? (" x" + std::to_string(g.P.relic[r])).c_str() : ""); ui.text(x + 2, y, b, COL_GOLD); y += 10; ui.text(x + 8, y, RELIC_DESC[r], COL_DIM); y += 11; } y += 3; }
        ui.text(x, y, "Landmarks", COL_FIRE, 1, 2); y += 12;
        for (int k = 0; k < 6; k++) { if (g.ob[k]) { ui.text(x + 2, y, OB_NAME[k], HEX(0xe8d8ff)); } else { snprintf(b, sizeof b, "??? at %s paces", fmtN(OB_R[k])); ui.text(x + 2, y, b, COL_DIM); } y += 10; if (!g.ob[k]) break; }
        y += 4; ui.text(x, y, "Settings", COL_FIRE, 1, 2); y += 12;
        if (ui.button(x, y, 60, 13, g.P.sound ? "Sound on" : "Sound off", true, g.P.sound ? 3 : 0)) g.P.sound ^= 1;
        if (ui.button(x + 64, y, 60, 13, g.P.music ? "Music on" : "Music off", true, g.P.music ? 3 : 0)) g.P.music ^= 1;
        y += 17; snprintf(b, sizeof b, "Played %s. Zorks tamed %d. Stars %d.", fmtT(g.P.playTime), g.P.tamedAll, g.P.stars); y += ui.wrap(x + 2, y, w - 4, b, COL_DIM, 10);
        y += ui.wrap(x + 2, y, w - 4, "Saves itself every 30 seconds and on exit; the fire keeps burning while you're away. F11 fullscreen, 1-5 pages, Space stokes.", COL_DIM, 10);
        return y;
    }
    float pageZorks(float x, float y) {
        char b[300]; float w = W_(); int idle = g.idle();
        snprintf(b, sizeof b, "%d zorks, %d idle", g.P.zorks, idle); ui.text(x, y, b, idle ? COL_BLUE : COL_TEXT, 1, 2); snprintf(b, sizeof b, "room %d", g.housing); ui.textR(x + w, y, b, COL_DIM); y += 13;
        if (g.has(I_FOREMAN)) { if (ui.button(x, y, w, 13, g.P.autoAssign ? "Foreman: idle zorks pick jobs (on)" : "Foreman: off, you assign jobs", true, g.P.autoAssign ? 3 : 0, "The zork in the paper hat sends idle zorks to whatever job needs hands.")) { g.P.autoAssign ^= 1; g.autoAssign(); } y += 17; }
        for (int j = 0; j < N_JOB; j++) {
            if (g.slots[j] == 0 && g.P.job[j] == 0) { if (j == J_MASON && !g.ob[0]) continue; if (j == J_DELVE && !g.ob[1]) continue; if (j == J_GLAZE && !g.ob[2]) continue; }
            float h = 27; ui.panel(x, y, w, h, HEX(0x1d1614)); bool hv = ui.hover(x, y, w, h);
            ui.text(x + 5, y + 4, JOB_NAME[j], COL_TEXT); snprintf(b, sizeof b, "%d / %d", g.P.job[j], g.slots[j]); ui.text(x + 64, y + 4, b, g.P.job[j] >= g.slots[j] && g.slots[j] ? COL_GOLD : COL_TEXT);
            if (j == J_STOKE) snprintf(b, sizeof b, "embers x%.2f", 1 + 0.08 * g.P.job[j] * sqrt(g.jmAll));
            else { int r = j == J_GATHER ? R_WOOD : j == J_MASON ? R_STONE : j == J_DELVE ? R_IRON : R_GLASS; snprintf(b, sizeof b, "+%s %s/s", fmtN(g.rate[r]), RES_NAME[r]); }
            ui.text(x + 5, y + 15, b, COL_DIM);
            float bx = x + w - 66; if (ui.button(bx, y + 7, 20, 13, "-", g.P.job[j] > 0)) g.unassign(j, ui.shift ? 1000000 : 1);
            if (ui.button(bx + 22, y + 7, 20, 13, "+", idle > 0 && g.P.job[j] < g.slots[j])) g.assign(j, ui.shift ? 1000000 : 1);
            if (ui.button(bx + 44, y + 7, 20, 13, "max", idle > 0 && g.P.job[j] < g.slots[j])) g.assign(j, 1000000);
            if (hv && ui.tip.empty()) { std::string t = JOB_DESC[j]; if (g.slots[j] == 0) t += " Find one in the dark first."; t += " (Shift-click +/- moves them all.)"; ui.setTip(t); }
            y += h + 3;
        }
        y += 3; ui.text(x, y, "From the dark", COL_FIRE, 1, 2); y += 12;
        snprintf(b, sizeof b, "A zork %s every %s. Burrows: %d.", g.group > 1 ? (std::string("band of ") + std::to_string(g.group) + " arrives").c_str() : "arrives", fmtT(1 / g.arrive), g.nk[F_BURROW]); y += ui.wrap(x + 2, y, w - 4, b, COL_TEXT, 10);
        if (g.P.bld[B_SNARE]) { snprintf(b, sizeof b, "Snares catch %.0f%% of them for you.", g.snareP * 100); y += ui.wrap(x + 2, y, w - 4, b, COL_TEXT, 10); }
        y += ui.wrap(x + 2, y, w - 4, "Wild zorks walk toward the fire. Click one in the light to tame it. If one reaches the fire it grabs embers and runs: click it on the way out to get them back twice over.", COL_DIM, 10);
        return y;
    }
    std::string bldEffect(int b) {
        char s[200]; switch (b) {
        case B_HUT: snprintf(s, sizeof s, "Room for %d zorks.", g.housing); break;
        case B_CACHE: snprintf(s, sizeof s, "Holds %s wood, %s stone.", fmtN(g.cap[R_WOOD]), fmtN(g.cap[R_STONE])); break;
        case B_LANTERN: snprintf(s, sizeof s, "Light x%.2f from lanterns.", pow(g.lanternStep(), g.P.bld[B_LANTERN])); break;
        case B_BELLOWS: snprintf(s, sizeof s, "Embers x%.2f from bellows.", 1 + 0.25 * g.P.bld[B_BELLOWS] * (g.has(I_LEATHER) ? 2 : 1)); break;
        case B_SNARE: snprintf(s, sizeof s, "Catching %.0f%% of arrivals.", g.snareP * 100); break;
        case B_HEARTH: snprintf(s, sizeof s, "Wood burn x%.2f, %d stoker places.", pow(0.92, g.P.bld[B_HEARTH]), g.slots[J_STOKE]); break;
        case B_FORGE: snprintf(s, sizeof s, "Jobs x%.1f from forges.", 1 + 0.4 * g.P.bld[B_FORGE]); break;
        case B_DRUM: snprintf(s, sizeof s, "%d zorks arrive at a time.", g.group); break;
        case B_LENS: snprintf(s, sizeof s, "Light x%.2f from lenses.", pow(g.lensStep(), g.P.bld[B_LENS])); break;
        case B_BEACON: snprintf(s, sizeof s, "Embers x%s, light x%s.", fmtN(pow(2.0, g.P.bld[B_BEACON])), fmtN(pow(1.5, g.P.bld[B_BEACON]))); break;
        } return s;
    }
    float pageBuild(float x, float y) {
        char b[300]; float w = W_(); int shown = 0;
        for (int k = 0; k < N_BLD; k++) { if (!g.bldUnlocked(k)) continue; shown++; Game::Cost c = g.bldCost(k); bool can = g.afford(c), fit = g.fits(c); float h = 26;
            bool clicked = rowButton(x, y, w, h, fit, can); ui.text(x + 5, y + 4, BLDS[k].name, can ? COL_TEXT : COL_DIM); snprintf(b, sizeof b, "%d", g.P.bld[k]); ui.textR(x + w - 5, y + 4, b, COL_GOLD); ui.costLine(x + 5, y + 15, g, c.c);
            if (ui.hover(x, y, w, h)) { std::string t = std::string(BLDS[k].desc) + " " + bldEffect(k); if (!fit) t += " Costs more than you can store: build Caches."; ui.setTip(t); }
            if (clicked) g.buyBld(k); y += h + 3; }
        int locked = 0; for (int k = 0; k < N_BLD; k++) if (!g.bldUnlocked(k)) locked++;
        if (locked) { y += 2; snprintf(b, sizeof b, "%d more to find. The landmarks in the dark teach new things.", locked); y += ui.wrap(x + 2, y, w - 4, b, COL_DIM, 10); }
        (void)shown; return y;
    }
    float pageIdeas(float x, float y) {
        char b[300]; float w = W_(); int shown = 0;
        std::vector<int> ready; for (int i = 0; i < N_IDEA; i++) if (!g.P.idea[i] && g.ideaReady(i)) ready.push_back(i);
        std::sort(ready.begin(), ready.end(), [&](int a, int c) { return IDEAS[a].cost[0] < IDEAS[c].cost[0]; });
        for (int i : ready) { Game::Cost c = g.ideaCost(i); bool can = g.afford(c), fit = g.fits(c); float h = 26; bool clicked = rowButton(x, y, w, h, fit, can);
            ui.text(x + 5, y + 4, IDEAS[i].name, can ? COL_TEXT : COL_DIM); ui.costLine(x + 5, y + 15, g, c.c);
            if (ui.hover(x, y, w, h)) ui.setTip(std::string(IDEAS[i].desc) + (fit ? "" : " Costs more than you can store: build Caches."));
            if (clicked) g.buyIdea(i); y += h + 3; shown++; }
        if (!shown) { y += ui.wrap(x + 2, y, w - 4, "No new ideas yet. Keep the fire going; ideas come as you stoke, tame zorks and find things.", COL_DIM, 10) + 4; }
        int had = 0; for (int i = 0; i < N_IDEA; i++) had += g.P.idea[i];
        if (had) { y += 4; snprintf(b, sizeof b, "Had (%d)", had); ui.text(x, y, b, COL_FIRE, 1, 2); y += 12; for (int i = 0; i < N_IDEA; i++) if (g.P.idea[i]) { bool hv = ui.hover(x, y - 1, w, 10); ui.text(x + 2, y, IDEAS[i].name, hv ? COL_TEXT : COL_DIM); if (hv) ui.setTip(IDEAS[i].desc); y += 10; } }
        return y;
    }
    float pageStars(float x, float y) {
        char b[300]; float w = W_();
        snprintf(b, sizeof b, "%s starlight", fmtN(g.P.starlight)); ui.text(x, y, b, HEX(0xfff0c0), 1, 2); snprintf(b, sizeof b, "%d stars", g.P.stars); ui.textR(x + w, y, b, COL_DIM); y += 12;
        snprintf(b, sizeof b, "Every unspent starlight: +2%% embers (now x%.2f).", 1 + 0.02 * g.P.starlight); y += ui.wrap(x + 2, y, w - 4, b, COL_DIM, 10) + 3;
        if (g.canLoft()) { double gain = g.loftGain(); snprintf(b, sizeof b, "Throw the fire into the sky (+%s)", fmtN(gain));
            if (ui.button(x, y, w, 18, b, gain >= 1 && loftT <= 0, 1, "Climb the Sky Stair and throw the fire up into the dark. It becomes a star forever, and you get starlight. Everything else starts over: a new world, a new small fire. Starlight grows with the embers this fire made and how far its light reached.")) { loftT = 0.0001f; loftDone = false; }
            y += 22; snprintf(b, sizeof b, "This fire: %s embers made, light reached %s. The starlight it would give grows about %s a minute right now.", fmtN(g.P.lifeEmbers), fmtN(g.P.bestR), fmtN(gainRate * 60)); y += ui.wrap(x + 2, y, w - 4, b, COL_DIM, 10) + 4; }
        else { y += ui.wrap(x + 2, y, w - 4, "Find the Sky Stair again (10K paces) to throw this fire into the sky.", COL_DIM, 10) + 4; }
        for (int i = 0; i < N_SUP; i++) { double c = g.supCost(i); bool maxed = g.P.sup[i] >= SUPS[i].max; bool can = !maxed && g.P.starlight >= c; float h = 26; bool clicked = rowButton(x, y, w, h, !maxed, can);
            ui.text(x + 5, y + 4, SUPS[i].name, can ? COL_TEXT : COL_DIM); snprintf(b, sizeof b, "%d/%d", g.P.sup[i], SUPS[i].max); ui.textR(x + w - 5, y + 4, b, COL_GOLD);
            if (maxed) ui.text(x + 5, y + 15, "done", COL_DIM); else { snprintf(b, sizeof b, "%s starlight", fmtN(c)); ui.text(x + 5, y + 15, b, can ? HEX(0xfff0c0) : COL_BAD); }
            if (ui.hover(x, y, w, h)) ui.setTip(SUPS[i].desc); if (clicked) g.buySup(i); y += h + 3; }
        return y;
    }

    // ------------------------------------------------------------------ overlays
    void drawLoft(float dt) {
        if (loftT <= 0) return; loftT += dt;
        if (loftT > 1.2f && !loftDone) { loftDone = true; g.loft(); walkers.clear(); zoom = 0; parts.clear(); }
        float a = loftT < 1.2f ? smooth(0.5f, 1.2f, loftT) : 1 - smooth(1.2f, 2.6f, loftT); ui.rect(0, 0, (float)ui.W, (float)ui.H, calpha(HEX(0xfff6e0), (int)(255 * a)));
        if (loftT > 2.6f) loftT = 0;
    }
    void drawEnding() {
        if (!g.P.won || g.P.endSeen) return; ui.noClip(); ui.rect(0, 0, (float)ui.W, (float)ui.H, calpha(COL_INK, 215)); float x = ui.W * 0.5f, y = ui.H * 0.22f;
        ui.textC(x, y, "THE RIM OF THE WORLD", HEX(0xffe0a0), 2, 3); y += 30;
        const char* t = "The light has reached every corner of the dark. There is nothing left out there that the fire hasn't seen: no more burrows, no more ruins, only zorks, warm and fed, asleep in a ring around the fire with their lamp eyes closed.\n\nThe stars you threw up are still watching.\n\nThank you for keeping it burning.";
        float w = tmin(420.0f, ui.W - 40.0f); ui.wrap(x - w / 2, y, w, t, COL_TEXT); y += ui.wrapH(w, t) + 14;
        for (int k = 0; k < 9; k++) zork(x - 48 + k * 12, y + 6, time + k, k < 4 ? 1 : -1, true, 0, false, k < 4 || k > 5 ? 0.05f : time, 1);
        y += 22; if (ui.button(x - 50, y, 100, 16, "Keep burning", true, 1)) g.P.endSeen = 1;
        char b[120]; snprintf(b, sizeof b, "Played %s, %d stars, %d zorks tamed.", fmtT(g.P.playTime), g.P.stars, g.P.tamedAll); ui.textC(x, y + 22, b, COL_DIM);
    }

    double gainSample = 0, gainSampleT = -1, gainRate = 0;
    void frame(float dt) {
        time += dt; ui.time = time;
        if (g.canLoft()) { double gn = g.P.runTime; if (gainSampleT < 0 || gn < gainSampleT) { gainSampleT = gn; gainSample = g.loftGain(); } else if (gn - gainSampleT >= 10) { double gv = g.loftGain(); gainRate = gainRate * 0.6 + 0.4 * tmax(0.0, gv - gainSample) / (gn - gainSampleT); gainSample = gv; gainSampleT = gn; } } else { gainSampleT = -1; gainRate = 0; }
        drawWorld(dt); eat(); drawHud(); worldTips(); drawPanel(); worldInput(); drawLoft(dt); drawEnding(); ui.drawTip();
        if (ui.pressed && !ui.consumed && ui.mx < Ww && hoverW < 0 && !hoverFire && hoverF < 0) {}
    }
};
