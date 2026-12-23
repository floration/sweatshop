// tilepack.h - lossless packing for the tile sheets, smaller than PNG: guess each pixel from its neighbors, then code the error one bit at a time with odds that learn.
#pragma once
#include "base.h"

struct TileCoder {
    struct Odds { u16 a = 32768, b = 32768; }; std::vector<u8> out; const u8* in = 0; const u8* end = 0; u32 lo = 0, hi = 0xffffffffu, x = 0; bool enc = true; std::vector<Odds> t;
    int bit(Odds& o, int b) {
        const u32 p = tmax(64u, tmin(65472u, ((u32)o.a + o.b) >> 1)), mid = lo + (u32)(((u64)(hi - lo) * p) >> 16); if (!enc) b = x <= mid; if (b) hi = mid; else lo = mid + 1;
        if (b) { o.a += (65535 - o.a) >> 4; o.b += (65535 - o.b) >> 7; } else { o.a -= o.a >> 4; o.b -= o.b >> 7; }
        while (!((lo ^ hi) >> 24)) { if (enc) out.push_back((u8)(hi >> 24)); else x = x << 8 | (in < end ? *in++ : 0); lo <<= 8; hi = hi << 8 | 255; } return b;
    }
    int byte(int ctx, int v) { Odds* o = &t[(size_t)ctx * 256]; int n = 1; for (int i = 7; i >= 0; i--) n = n * 2 + bit(o[n], v >> i & 1); return n & 255; }
    static int level(int d) { return d < 1 ? 0 : d < 3 ? 1 : d < 6 ? 2 : d < 11 ? 3 : d < 19 ? 4 : d < 34 ? 5 : d < 64 ? 6 : 7; }
    void sheet(u8* px, int w, int h) { // RGBA. Reads px when packing, writes it when unpacking
        t.assign((size_t)(8 * 6 * 3 + 9) * 256, Odds()); std::vector<int> pl((size_t)(w + 2) * 3), cu((size_t)(w + 2) * 3);   // planes: green, red - green, blue - green
        for (int y = 0; y < h; y++) { std::fill(cu.begin(), cu.end(), 0); for (int k = 0; k < 3; k++) cu[k] = pl[3 + k];
            for (int i = 0; i < w; i++) {
                u8* p = px + ((size_t)y * w + i) * 4; const int aw = i ? p[-1] : 255, an = y ? p[3 - w * 4] : 255; p[3] = (u8)byte(8 * 6 * 3 + (aw > 127) * 2 + (an > 127), p[3]); int e = 0; const int src[3] = { p[1], (p[0] - p[1]) & 255, (p[2] - p[1]) & 255 }; int got[3];
                for (int k = 0; k < 3; k++) {
                    const int W = cu[(size_t)(i) * 3 + k], N = pl[(size_t)(i + 1) * 3 + k], NW = pl[(size_t)i * 3 + k], NE = i + 1 < w ? pl[(size_t)(i + 2) * 3 + k] : N; int g = W + N - NW; if (NW >= tmax(W, N)) g = tmin(W, N); else if (NW <= tmin(W, N)) g = tmax(W, N); const int act = abs(W - NW) + abs(N - NW) + abs(N - NE);
                    const int ctx = (k * 8 + level(act / 2)) * 6 + (k ? tmin(5, level(e)) : i & 0); const int r = (signed char)byte(ctx, (src[k] - g) & 255); int v = g + r; if (k) v = (signed char)v; else v &= 255; got[k] = v & 255; cu[(size_t)(i + 1) * 3 + k] = v; e = abs(r);
                }
                if (!enc) { p[1] = (u8)got[0]; p[0] = (u8)(got[1] + got[0]); p[2] = (u8)(got[2] + got[0]); }
            } pl = cu; }
    }
    static std::vector<u8> pack(std::vector<u8> px, int w, int h) { TileCoder c; c.sheet(px.data(), w, h); for (int i = 0; i < 4; i++) c.out.push_back((u8)(c.hi >> (24 - i * 8))); return c.out; }
    static void unpack(const u8* p, size_t n, u8* px, int w, int h) { TileCoder c; c.enc = false; c.in = p; c.end = p + n; for (int i = 0; i < 4; i++) c.x = c.x << 8 | (c.in < c.end ? *c.in++ : 0); c.sheet(px, w, h); }
};
