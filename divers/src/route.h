// route.h - where he could fly from here. The ground and the trees in one grid of heights, the lines down the paths flown as low as they go (the
// aggressive guide), and new lines from wherever he is to the left and right, each one checked all the way to the bottom before it is shown.
#pragma once
#include "world.h"
#include <vector>

struct Route { int line = 0; float a0 = 0, soon = 0; std::vector<float> b, y; };      // line: one of the paths. -1: its own points, every ROUTE_ST meters out from a0. soon: how high he has to be for the next few seconds of it alone
static const float ROUTE_ST = 6;

struct Routes {
    static const int HALF = 110, NB = 2 * HALF + 1; static constexpr float ST = ROUTE_ST;
    const World* w = 0; int NA = 0; std::vector<float> gnd, top; std::vector<float> lowB[LINES], lowY[LINES]; std::vector<signed char> flow[2]; std::vector<float> safe[2]; float windK() const { return 1 + dot(w->L->wind, w->out) / 44; }
    bool suit = false; float glide(float drop) const { return trackGlide(drop, suit); }      // what he wears decides how flat a way down can be
    struct Pin { float a, y; };      // a ring the low line still has to go through

    float G(int i, int j) const { return gnd[clampi(i, NA - 1) * NB + clampi(j, NB - 1)]; }
    float T(int i, int j) const { return top[clampi(i, NA - 1) * NB + clampi(j, NB - 1)]; }
    static int clampi(int v, int hi) { return v < 0 ? 0 : v > hi ? hi : v; }
    static float pick(const std::vector<float>& v, float a, float a0) { if (v.empty()) return 0; float x = clampf((a - a0) / ST, 0, (float)v.size() - 1.001f); int i = (int)x; if (i + 1 >= (int)v.size()) return v.back(); return lerpf(v[i], v[i + 1], x - i); }

    // what a place costs: high ground and trees are bad, and for the aggressive lines a rock wall right beside him is good
    bool wallBy(int i, int j) const { float g = G(i, j) + 14; for (int k = 2; k <= 3; k++) if (G(i, j - k) > g || G(i, j + k) > g) return true; return false; }
    float cost(int i, int j, float ref, bool low) const { float h = tmax(T(i, j), tmax(T(i, j - 1), T(i, j + 1))) - ref, c = clampf(h, -60, 90) / 20 + (low ? 0.0f : clampf(tmax(T(i, j - 3), T(i, j + 3)) - ref - 10, 0, 60) / 60); if (low && h < 34 && wallBy(i, j)) c -= 0.9f; return c; }
    float refAt(int i) const { return w->topY - w->drop(i * ST) - 7; }

    // the lowest line that clears all of it and never asks for a flatter glide than he has. b is given, y comes out
    void heights(const std::vector<float>& b, float a0, bool low, std::vector<float>& y, const std::vector<Pin>* pins = 0, float turn = -1, const std::vector<float>* floor = 0, float* soon = 0) const {      // turn: a line of his own, and how many meters of it he spends turning. floor: past the turn he is on a path with rings and has to be as high as they hang
        int n = (int)b.size(), i0 = (int)(a0 / ST + 0.5f); y.resize(n); std::vector<float> need(n); const bool own = turn >= 0; float clear = own ? (low ? 5.0f : 8.0f) : low ? 7.0f : 14.0f, over = own ? (low ? 3.0f : 5.0f) : low ? 6.0f : 9.0f, eff = own ? (low ? 0.94f : 0.93f) * windK() : w->tall ? 0.955f : 0.98f, end = w->D_LOW - 20;
        for (int i = 0; i < n; i++) { float x = b[i] / ST + HALF; int j0 = (int)floorf(x); float g = -1e9f, t = -1e9f; for (int p = -1; p <= 1; p++) for (int j = j0 - (low ? 0 : 1); j <= j0 + (low ? 1 : 2); j++) { g = tmax(g, G(i0 + i + p, j)); t = tmax(t, T(i0 + i + p, j)); }
            if (own) for (int j = j0 - 2; j <= j0 + 3; j++) { bool in = j >= j0 - 1 && j <= j0 + 2; float slack = in ? 4.0f : 11.0f; g = tmax(g, G(i0 + i, j) - slack); t = tmax(t, T(i0 + i, j) - slack * 0.7f); }      // nobody flies a new line to the meter, so what stands beside it counts too
            float d = w->topY - g; need[i] = tmax(g + clear, t + over) + (low ? 12.0f : 34.0f) * (1 - smooth(430, 700, d)) + 52 * smooth(end - 252, end, d); }
        if (own && w->tall) for (int i = 0; i < n; i++) { int j = (int)floorf(b[i] / ST) + HALF, q = clampi(i0 + i, NA - 1) * NB; const std::vector<float>& S = safe[low]; need[i] = tmax(S[q + clampi(j, NB - 1)], S[q + clampi(j + 1, NB - 1)]); }
        if (pins) for (const Pin& p : *pins) for (int i = tmax(0, (int)((p.a - a0) / ST) - 1); i < n && i * ST + a0 < p.a + 2 * ST; i++) need[i] = tmax(need[i], p.y - (i * ST + a0 - p.a) * 0.9f);
        if (floor) for (int i = 0; i < n; i++) if (i * ST > turn) need[i] = tmax(need[i], pick(*floor, a0 + i * ST, 0) - 5);
        if (soon) { int h = tmin(n - 1, (int)(330 / ST)); float v = need[h] - 1; for (int i = h - 1; i >= 0; i--) { float db = b[i + 1] - b[i]; v = tmax(need[i] - 1, v + sqrtf(ST * ST + db * db) / tmax(eff * glide(w->topY - v), 0.35f)); } *soon = v; }
        y = need; float stop = w->outAt(w->D_LOW + 60);
        for (int i = n - 2; i >= 0; i--) { float a = a0 + i * ST; if (a > stop || a < 120) continue; float db = b[i + 1] - b[i], ds = sqrtf(ST * ST + db * db), bend = i > 6 && i + 6 < n ? fabsf(b[i + 6] - 2 * b[i] + b[i - 6]) / (6 * ST) : 0; y[i] = tmax(y[i], y[i + 1] + ds / tmax((eff - tmin(0.25f * bend, 0.12f)) * glide(w->topY - y[i + 1]), 0.35f)); }
        for (int i = 1; i < n; i++) if (a0 + i * ST > 150) y[i] = tmax(y[i], y[i - 1] - ST / (own ? 0.62f : 0.42f));      // head down he hardly steers
        std::vector<float> S; auto blur = [&](std::vector<float>& v, int r) { S = v; for (int i = r; i + r < n; i++) { float t = 0; for (int k = -r; k <= r; k++) t += S[i + k]; v[i] = t / (2 * r + 1); } };
        blur(y, 3); std::vector<float> lack(n); for (int pass = 0; pass < 2; pass++) { for (int i = 0; i < n; i++) { float t = 0; for (int k = tmax(0, i - 3); k <= tmin(n - 1, i + 3); k++) t = tmax(t, need[k] - 1.5f - y[k]); lack[i] = t; } blur(lack, 3); for (int i = 0; i < n; i++) y[i] += lack[i]; }
    }

    void make(const World& W, const std::vector<Pin> (&pins)[LINES]) {
        w = &W; NA = (int)(W.aFoot / ST) + 30; gnd.resize(NA * NB); top.resize(NA * NB); for (int i = 0; i < NA; i++) for (int j = 0; j < NB; j++) gnd[i * NB + j] = W.heightAB(i * ST, (j - HALF) * ST); top = gnd; if (W.off()) return;
        for (const Tree& t : W.trees) { float a, b; W.toAB(t.x, t.z, a, b); float r = t.r + 1; if (fabsf(b) > HALF * ST) continue; for (int i = (int)ceilf((a - r) / ST - 0.5f); i <= (int)floorf((a + r) / ST + 0.5f); i++) for (int j = (int)ceilf((b - r) / ST - 0.5f); j <= (int)floorf((b + r) / ST + 0.5f); j++) if (i >= 0 && i < NA && j + HALF >= 0 && j + HALF < NB) { float& h = top[i * NB + j + HALF]; h = tmax(h, t.y + t.h); } }
        for (const Rock& r : W.rocks) { float a, b; W.toAB(r.p.x, r.p.z, a, b); int ci = (int)(a / ST + 0.5f), cj = (int)floorf(b / ST + 0.5f) + HALF; for (int i = ci - 1; i <= ci + 1; i++) for (int j = cj - 1; j <= cj + 1; j++) if (i >= 0 && i < NA && j >= 0 && j < NB) { float& h = top[i * NB + j]; h = tmax(h, r.p.y + r.r); } }      // over the arches, not through them
        // how high he has to be at every place to get down from there at all, found from the bottom up, and which way to go for it. One cell over in three rows: any sharper and turning costs him his glide
        for (int m = 0; m < 2; m++) { safe[m].clear(); flow[m].clear(); if (W.off()) return; if (!W.tall) continue; bool low = m == 1; safe[m].resize(NA * NB); flow[m].assign(NA * NB, 0); float clear = low ? 5.0f : 8.0f, over = low ? 3.0f : 5.0f, end = W.D_LOW - 20, wind = windK(); std::vector<float> N(NA * NB); int stop = (int)(W.outAt(W.D_LOW + 60) / ST);
            for (int i = 0; i < NA; i++) for (int j = 0; j < NB; j++) { float g = -1e9f, t = -1e9f; for (int p = -1; p <= 1; p++) for (int q = -1; q <= 1; q++) { g = tmax(g, G(i + p, j + q)); t = tmax(t, T(i + p, j + q)); } for (int q = -2; q <= 2; q += 4) { g = tmax(g, G(i, j + q) - 6); t = tmax(t, T(i, j + q) - 4); }      // nobody flies a new line to the meter, so what stands beside it counts too
                float d = W.topY - g; safe[m][i * NB + j] = tmax(g + clear, t + over) + (low ? 12.0f : 34.0f) * (1 - smooth(430, 700, d)) + 52 * smooth(end - 252, end, d); }
            for (int i = NA - 1; i >= 0; i--) for (int j = 0; j < NB; j++) { float& n = N[i * NB + j]; n = safe[m][i * NB + j]; if (i >= stop || i + 3 >= NA) continue; float best = 1e9f, take = 0; int go = 0;
                for (int k = -1; k <= 1; k++) { int q = j + k; if (q < 3 || q > NB - 4) continue; float y = N[(i + 3) * NB + q], y0 = y + ST * (k ? 3.17f : 3.0f) / tmax((low ? 0.94f : 0.93f) * wind * glide(W.topY - y), 0.35f), c = y0 + (k ? 0.6f : 0.0f) - (low && wallBy(i + 3, q) ? 5.0f : 0.0f) + 0.15f * tmax(0.0f, T(i + 3, q) - G(i + 3, q) - 2); if (c < best) { best = c; take = y0; go = k; } }
                if (best > 1e8f) { go = j < NB / 2 ? 1 : -1; take = n + 400; } n = tmax(n, take); flow[m][i * NB + j] = (signed char)go; } }
        // the paths again, for the aggressive guide: pulled over to the rocks beside them and as low as it goes
        for (int k = 0; k < LINES; k++) { int n = (int)((W.aLow + 150) / ST); std::vector<float>& B = lowB[k]; B.resize(n); for (int i = 0; i < n; i++) B[i] = W.pathB(k, i * ST);
            if (W.tall) { const int O = 8, NO = 2 * O + 1; std::vector<signed char> go(n * NO, 0); float P[NO] = {}, Q[NO] = {}, C[NO] = {}, N[NO];
                for (int i = n - 1; i >= 0; i--) { float ref = refAt(i), a = i * ST, free1 = smooth(330, 460, a) * (1 - smooth(W.aLow - 260, W.aLow - 140, a)); for (int o = 0; o < NO; o++) { float best = 1e9f; for (int q = -1; q <= 1; q++) { if (o + q < 0 || o + q >= NO) continue; float c = P[o + q] + 0.35f * abs(q); if (c < best) { best = c; go[i * NO + o] = (signed char)q; } }
                        float off = (float)(o - O); N[o] = best + cost(i, (int)floorf(B[i] / ST + off + HALF + 0.5f), ref, true) + 0.004f * off * off + (1 - free1) * 3 * off * off; } memcpy(P, Q, sizeof P); memcpy(Q, C, sizeof Q); memcpy(C, N, sizeof C); }
                std::vector<float> D(n); float o = O; for (int i = 0; i < n; i++) { D[i] = (o - O) * ST; o = clampf(o + 0.33f * go[i * NO + clampi((int)(o + 0.5f), NO - 1)], 0, NO - 1); }
                for (int p = 0; p < 2; p++) { std::vector<float> S = D; for (int i = 6; i + 6 < n; i++) { float t = 0; for (int q = -6; q <= 6; q++) t += S[i + q]; D[i] = t / 13; } } for (int i = 0; i < n; i++) B[i] += D[i]; }
            heights(B, 0, true, lowY[k], pins[k].empty() ? 0 : &pins[k]);
            float mean = 0, wall = 0, die = 0; int c = 0; for (int i = 90; i < n - 60; i++) { int j = (int)floorf(B[i] / ST + HALF + 0.5f); float h = lowY[k][i] - G(i, j), s = ST / tmax(lowY[k][i] - lowY[k][i + 1], 0.01f); mean += h; wall += wallBy(i, j); if (h < 40 && s > 0.9f * glide(W.topY - lowY[k][i])) die++; c++; }
            c = tmax(c, 1); LOG("  path %d, aggressive: %.0f m over the ground on average, a wall beside it for %.0f%% of the way, at full glide and under 40 m for %.0f%%", k, mean / c, wall * 100 / c, die * 100 / c); }
    }

    // a line from where he is, over to the side and down from there. to: a path to end up on, or -1 to go off meters over and take what the mountain offers. False: he can't make it
    bool from(Route& r, vec3 pos, vec3 vel, float a, float b, int to, float off, bool low, const std::vector<float>* pathY, float* lack = 0, float spare = 0) const {      // lack: how much higher he would have to be
        if (lack) *lack = 1e9f;
        float m0 = clampf(dot(vel, w->side) / tmax(dot(vel, w->out), 12.0f), -0.7f, 0.7f); auto ease = [&](float x, float L) { float u = clampf(x / L, 0, 1); return m0 * L * u * (1 - u) * (1 - u); };      // he is already going somewhere, the line starts out that way
        r.line = -1; r.a0 = ceilf(a / ST) * ST; int i0 = (int)(r.a0 / ST), n = (int)((w->aLow + 150) / ST) - i0; if (n < 30 || fabsf(b) > (HALF - 6) * ST) return false; r.b.resize(n); float over = fabsf(off);
        auto pathAt = [&](float x) { return low ? pick(lowB[to], x, 0) : w->pathB(to, x); };
        if (to >= 0) { over = fabsf(pathAt(r.a0 + 200) - b); float L = clampf(over * 3.4f, 110, 1200); if (L > n * ST * 0.7f) return false; for (int i = 0; i < n; i++) { float x = i * ST; r.b[i] = lerpf(b, pathAt(r.a0 + x), smooth(0, L, x)) + ease(x, L); }
            heights(r.b, r.a0, low, r.y, 0, L, pathY, &r.soon); }
        else { if (!w->tall) return false; float L = clampf(over * 3.4f, 60, 480); int m = (int)(L / ST); if (m > n - 20) return false; for (int i = 0; i <= m; i++) r.b[i] = b + off * smooth(0, L, i * ST) + ease(i * ST, L);
            float x = r.b[m]; const std::vector<signed char>& F = flow[low]; for (int i = m + 1; i < n; i++) { int j = clampi((int)floorf(x / ST + HALF + 0.5f), NB - 1); x += F[clampi(i0 + i, NA - 1) * NB + j] * ST * 0.33f; r.b[i] = x; }
            std::vector<float> S = r.b; for (int i = tmax(m - 6, 10); i + 10 < n; i++) { float t = 0; for (int q = -10; q <= 10; q++) t += S[i + q]; r.b[i] = t / 21; }
            heights(r.b, r.a0, low, r.y, 0, L, 0, &r.soon); }
        if (lack) *lack = tmax(r.y[0] - pos.y, r.y[tmin(n - 1, 8)] - pos.y + 12);
        return r.y[0] < pos.y + (over > 1 ? w->tall ? -spare : 0.0f : 5.0f) && r.y[tmin(n - 1, 8)] < pos.y - 12;
    }
    // how good it is for the mode: the aggressive one wants the ground and the rocks, the normal one wants room
    float score(const Route& r, vec3 pos, bool low) const { int i0 = (int)(r.a0 / ST), n = tmin((int)r.b.size(), 75), wall = 0; float h = 0, t = 0; for (int i = 0; i < n; i++) { int j = (int)floorf(r.b[i] / ST + HALF + 0.5f); h += r.y[i] - G(i0 + i, j); t += T(i0 + i, j) - G(i0 + i, j); wall += wallBy(i0 + i, j); }
        n = tmax(n, 1); return low ? 30.0f * wall / n - h / n : 0.4f * tmin(pos.y - r.y[0], 60.0f) - t / n; }
};
