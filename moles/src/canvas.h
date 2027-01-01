#pragma once
// What stands on the ground is drawn on a small canvas of its own and then stamped into it as solid pixels.
// The ground also keeps which way every pixel of such things faces, for moonlight.h: x, y and how open it lies, a byte each. 0: unknown
static Grid<u32, AREA> g_nrm;
static inline u32 packN(float nx, float ny, float ao) { return (u32)tclamp((int)(nx * 127 + 128.5f), 0, 255) << 16 | (u32)tclamp((int)(ny * 127 + 128.5f), 0, 255) << 8 | (u32)tclamp((int)(ao * 255), 1, 255); }
struct Canvas {
    int w, h; std::vector<u32> c, n; std::vector<u8> lay;
    Canvas(int W_, int H_) : w(W_), h(H_), c(W_ * H_, 0), n(W_ * H_, 0), lay(W_ * H_, 0) {}
    void face(int x, int y, u32 v) { if (in(x, y)) n[y * w + x] = v; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    void set(int x, int y, u32 col, int l) { if (in(x, y)) { c[y * w + x] = col; lay[y * w + x] = (u8)l; } }
    // every empty pixel touching one of layer l becomes the outline
    void outline(int l, u32 col) {
        std::vector<int> add; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            if (c[y * w + x]) continue; bool t = false; for (int s = 0; s < 4; s++) { int u = x + (s == 0) - (s == 1), v = y + (s == 2) - (s == 3); if (in(u, v) && c[v * w + u] && lay[v * w + u] == l) t = true; }
            if (t) add.push_back(y * w + x);
        }
        for (int i : add) { c[i] = col; lay[i] = (u8)l; }
    }
    void stamp(int x0, int y0, bool standing) const {
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (c[y * w + x]) {
            int u = wrapX(x + x0), v = y + y0; if ((unsigned)v >= (unsigned)WH) continue;
            if (standing && v >= g_surf[u] + (int)(hash2(u, 8) & 1)) continue;   // the grass grows in front of its foot
            g_solid.set(u, v); if (g_headless) continue; g_col[v][u] = c[y * w + x]; g_lay[v][u] = lay[y * w + x]; g_nrm[v][u] = n[y * w + x];
        }
    }
};
