// epen_view.h - paints the house of Epenstein3D the way it was done in 1992: one ray for every column, flat floors, and people who are flat, too.
#pragma once
#include "epen_art.h"

struct EpView {
    int w = 0, h = 0; float f = 1; std::vector<u32> px; std::vector<float> z;   // z: how far away the wall is in each column
    static constexpr float WIDE = .70f;                      // the tangent of half of what one sees
    void size(int W, int H) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); z.assign(W, 0); } f = w / 2.f / WIDE; }

    struct Hit { float t, u; int tex; bool dark; };
    // Along one ray, from cell to cell. A door is in the middle of its cell and slides into the wall beside it
    static Hit ray(const EpHouse& H, float x, float y, float dx, float dy) {
        int i = (int)x, j = (int)y; const int si = dx > 0 ? 1 : -1, sj = dy > 0 ? 1 : -1; const float ax = fabsf(dx) < 1e-6f ? 1e9f : fabsf(1 / dx), ay = fabsf(dy) < 1e-6f ? 1e9f : fabsf(1 / dy); float tx = (dx > 0 ? i + 1 - x : x - i) * ax, ty = (dy > 0 ? j + 1 - y : y - j) * ay; bool side = false; float t = 0;
        for (int n = 0; n < 200; n++) {
            if (i < 0 || j < 0 || i >= EN || j >= EN) break; const int c = EpHouse::at(i, j), d = H.door[c];
            if (d >= 0) {
                const EpDoor& q = H.doors[d]; const float m = q.tall ? (fabsf(dx) < 1e-6f ? -1 : (i + .5f - x) / dx) : (fabsf(dy) < 1e-6f ? -1 : (j + .5f - y) / dy), at = q.tall ? y + dy * m - j : x + dx * m - i;
                if (m > 0 && m >= t - 1e-4f && at >= q.open && at < 1 && m <= std::min(tx, ty) + 1e-4f) return { m, at - q.open, ET_DOOR, q.tall };
            } else if (H.wall[c] && n) {
                const int from = side ? EpHouse::at(i, j - sj) : EpHouse::at(i - si, j), e = H.door[from]; float u = side ? x + dx * t - i : y + dy * t - j; if (side ? sj < 0 : si > 0) {} else u = 1 - u;
                return { t, u, e >= 0 ? ET_JAMB : H.wall[c] - 1, !side };
            }
            if (tx < ty) { t = tx; tx += ax; i += si; side = false; } else { t = ty; ty += ay; j += sj; side = true; }
        }
        return { 60, 0, 0, false };
    }
    void walls(const EpGame& G, const EpWalls& W) {
        const float c = cosf(G.yaw), s = sinf(G.yaw); const u32 CEIL = 0x383838, FLOOR = 0x707070;
        for (int y = 0; y < h; y++) std::fill_n(&px[(size_t)y * w], w, y < h / 2 ? CEIL : FLOOR);
        for (int i = 0; i < w; i++) {
            const float a = (i + .5f - w / 2.f) / f; const Hit q = ray(G.h, G.x, G.y, c - s * a, s + c * a); z[i] = q.t; const float H = f / std::max(.02f, q.t), top = h / 2.f - H / 2; const std::vector<u32>& T = W.t[q.tex][q.dark]; const int u = clampv((int)(q.u * ET), 0, ET - 1);
            for (int y = std::max(0, (int)ceilf(top - .5f)); y < std::min(h, (int)ceilf(top + H - .5f)); y++) px[(size_t)y * w + i] = T[(size_t)clampv((int)((y + .5f - top) / H * ET), 0, ET - 1) * ET + u];
        }
    }
    struct Flat { const HvSpr* s; float x, y, low, tall; bool flip; float d; };   // low: how high above the floor its lower edge is, tall: how high it is. In cells
    void flats(const EpGame& G, std::vector<Flat>& v) {
        const float c = cosf(G.yaw), s = sinf(G.yaw); for (auto& q : v) q.d = (q.x - G.x) * c + (q.y - G.y) * s; std::sort(v.begin(), v.end(), [](const Flat& a, const Flat& b) { return a.d > b.d; });
        for (auto& q : v) {
            if (q.d < .16f || !q.s->n) continue; const float X = w / 2.f + ((q.y - G.y) * c - (q.x - G.x) * s) / q.d * f, R = q.tall * f / q.d, foot = h / 2.f + (.5f - q.low) * f / q.d; const int n = q.s->n;
            for (int i = std::max(0, (int)ceilf(X - R / 2 - .5f)); i < std::min(w, (int)ceilf(X + R / 2 - .5f)); i++) {
                if (z[i] < q.d) continue; int u = clampv((int)((i + .5f - X + R / 2) / R * n), 0, n - 1); if (q.flip) u = n - 1 - u;
                for (int y = std::max(0, (int)ceilf(foot - R - .5f)); y < std::min(h, (int)ceilf(foot - .5f)); y++) { const u32 k = q.s->c[(size_t)clampv((int)((y + .5f - foot + R) / R * n), 0, n - 1) * n + u]; if (k >> 24) px[(size_t)y * w + i] = k & 0xFFFFFF; }
            }
        }
    }
    void paint(const EpGame& G, const EpArt& A) {
        walls(G, A.walls); std::vector<Flat> v; const float C = EpArt::CELL, T = EpArt::TALL / C;
        for (auto& p : G.h.props) v.push_back({ &A.prop[p.kind], p.x, p.y, p.kind == EP_LAMP ? 1 - .62f / C : 0, p.kind == EP_LAMP ? .8f / C : T, false, 0 });
        for (auto& b : G.oil) if (!b.gone) v.push_back({ &A.oil[b.kind], b.x, b.y, 0, b.kind == EP_BABY ? .26f : .24f, false, 0 });   // larger than they are, or nobody would find them
        for (auto& p : G.who) { float r = atan2f(G.y - p.y, G.x - p.x) - p.yaw; int k = ((int)roundf(-r / (PI_ / 4)) + 64) & 7; const bool flip = k > 4; if (flip) k = 8 - k; const int step = p.moves ? 1 + ((int)(p.walked * 3.2f) & 1) : 0; v.push_back({ &A.who[p.kind][k][step], p.x, p.y, 0, T, flip, 0 }); }
        flats(G, v);
    }
};
