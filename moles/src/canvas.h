#pragma once
// What stands on the ground is drawn on a small canvas of its own, in shades, and then stamped into it as solid pixels.
// Every pixel also keeps which way it faces, for moonlight.h: x, y and how open it lies, a byte each. 0: unknown
static inline u32 packN(float nx, float ny, float ao) { return (u32)tclamp((int)(nx * 127 + 128.5f), 0, 255) << 16 | (u32)tclamp((int)(ny * 127 + 128.5f), 0, 255) << 8 | (u32)tclamp((int)(ao * 255), 1, 255); }
struct Canvas {
    int w, h; std::vector<u32> c, n;
    Canvas(int W_, int H_) : w(W_), h(H_), c(W_ * H_, 0), n(W_ * H_, 0) {}
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    void face(int x, int y, u32 v) { if (in(x, y)) n[y * w + x] = v; }
    void set(int x, int y, u32 col) { if (in(x, y)) c[y * w + x] = col; }
    // every empty pixel that touches a full one becomes the outline
    void outline(u32 col) {
        std::vector<int> add; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            if (c[y * w + x]) continue; bool t = false; for (int s = 0; s < 4; s++) { int u = x + (s == 0) - (s == 1), v = y + (s == 2) - (s == 3); if (in(u, v) && c[v * w + u]) t = true; }
            if (t) add.push_back(y * w + x);
        }
        for (int i : add) c[i] = col;
    }
    void stamp(int x0, int y0, bool standing) const {
        for (int x = 0; x < w; x++) {
            const int u = wrapX(x + x0), low = tmin(h, standing ? tmin(WH, g_surf[u] + (int)(hash2(u, 8) & 1)) - y0 : WH - y0);   // the grass grows in front of its foot
            for (int y = tmax(0, -y0); y < low; y++) {
                if (!c[y * w + x]) continue; int end = y; while (end < low && c[end * w + x]) g_solid.set(u, y0 + end++); if (g_headless) { y = end; continue; }
                auto& k = g_things.c[u]; k.cover(y0 + y, y0 + end - 1); u32* o = k.find(y0 + y); for (; y < end; y++) *o++ = (c[y * w + x] & 7) << 24 | n[y * w + x];
            }
        }
    }
};
