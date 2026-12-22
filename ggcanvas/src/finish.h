// finish.h - packs a painting that has dried through. What light can still tell about it is the height of its surface, how glossy and
// porous it is, and its color in 8 bands. That is all these files keep, rounded to what the eye can see: about a hundredth of the
// size of a painting saved while it can still change. Every value is guessed from its neighbors, and an adaptive range coder stores
// how far off the guess was. Strips of rows are packed on their own, so all processor cores can help.
#pragma once
#include "base.h"

namespace fin {
enum { NCH = 12, ROWS = 64 };
// one yes-or-no choice, and how likely it has been so far, over the short and the long run
struct Odds { u16 a = 32768, b = 32768; u32 zero() const { return (u32)clampv(((int)a + b) >> 1, 64, 65472); } void saw(int bit) { if (bit) { a -= a >> 4; b -= b >> 7; } else { a += (65535 - a) >> 4; b += (65535 - b) >> 7; } } };
struct Coder {
    const bool enc; std::vector<u8> out; const u8* in = 0; size_t n = 0, at = 0; u64 low = 0; u32 range = ~0u, code = 0; u8 hold = 0; u64 held = 1;
    Coder() : enc(true) {} Coder(const u8* d, size_t len) : enc(false), in(d), n(len) { for (int i = 0; i < 5; i++) code = code << 8 | next(); }
    u8 next() { return at < n ? in[at++] : (at++, (u8)0); } bool ranOut() const { return at > n + 8; }
    void shift() { if (low < 0xff000000ull || low >> 32) { u8 c = hold; do { out.push_back((u8)(c + (u8)(low >> 32))); c = 0xff; } while (--held); hold = (u8)(low >> 24); } held++; low = (low & 0x00ffffffull) << 8; }
    void bit(Odds& q, int& v) {
        const u32 bound = (range >> 16) * q.zero(); if (enc) { if (v) { low += bound; range -= bound; } else range = bound; } else { v = code >= bound; if (v) { code -= bound; range -= bound; } else range = bound; }
        q.saw(v); while (range < 1u << 24) { range <<= 8; if (enc) shift(); else code = code << 8 | next(); }
    }
    void end() { for (int i = 0; i < 5; i++) shift(); }
};
struct Num {
    Odds none, sign, more[16], top[16], low[16];
    void code(Coder& c, int& r) {
        int some = r != 0; c.bit(none, some); if (!some) { r = 0; return; } int neg = r < 0; c.bit(sign, neg); int v = abs(r), k = 0; if (c.enc) while (v >> (k + 1)) k++;
        int len_ = 0; for (; len_ < 15; len_++) { int go = len_ < k; c.bit(more[len_], go); if (!go) break; } int got = 1; for (int i = len_ - 1; i >= 0; i--) { int b = v >> i & 1; c.bit(i == len_ - 1 ? top[len_] : low[i], b); got = got << 1 | b; } r = neg ? -got : got;
    }
};
// The same walk packs and unpacks: values are 12 to a cell, row by row
static void walk(Coder& c, short* px, int W, int H) {
    std::vector<Num> ctx(NCH * 8); for (int y = 0; y < H; y++) { if (!c.enc && c.ranOut()) return; for (int x = 0; x < W; x++) {
        short* p = px + ((size_t)y * W + x) * NCH; int last = 0; for (int k = 0; k < NCH; k++) {
            // the first four stand alone; each band of color is told by how it differs from the band before
            const bool rel = k > 4; auto d = [&](const short* q) { return rel ? q[k] - q[k - 1] : (int)q[k]; }; const int up = W * NCH; int L, U, C; if (x && y) { L = d(p - NCH); U = d(p - up); C = d(p - up - NCH); } else L = U = C = x ? d(p - NCH) : y ? d(p - up) : 0;
            const int hi = tmax(L, U), lo = tmin(L, U), g = (C >= hi ? lo : C <= lo ? hi : L + U - C) + (rel ? p[k - 1] : 0), act = abs(L - C) + abs(U - C) + (rel ? 2 * abs(last) : 0), b = act < 3 ? act : act < 5 ? 3 : act < 8 ? 4 : act < 13 ? 5 : act < 22 ? 6 : 7;
            int r = p[k] - g; ctx[k * 8 + b].code(c, r); if (!c.enc) p[k] = (short)clampv(g + r, -32000, 32000); last = r;
        } } }
}
static short round_(float f) { return (short)clampv((int)floorf(f + .5f), -32000, 32000); }
static const float STEP[4] = { 1, 32, 64, 64 }, SHADES = 90;
static short keep(int k, float f) { return round_(k < 4 ? f * STEP[k] : sqrtf(tmax(f, 0.0f)) * SHADES); }
static float back(int k, int v) { return k < 4 ? v / STEP[k] : v * v / (SHADES * SHADES); }
}
