// sprcodec.h - how the clay pictures are packed: every pixel is guessed from the ones around it and from the same spot in the pose
// before, and only what the guess got wrong costs anything (binary arithmetic coding, several guesses mixed). Whole numbers only,
// so every compiler unpacks exactly the same. tools/sprpack.cpp writes src/sprites.bin with this, sprites.h reads it.
#pragma once
#include <cstdint>
#include <cstring>
#include <thread>
#include <vector>
#include <xmmintrin.h>

struct SprTables {
    short stretch[4096]; int rate[64], trust[64];
    static int squash(int d) { static const short T[33] = { 1, 2, 3, 6, 10, 16, 27, 45, 73, 120, 194, 310, 488, 747, 1101, 1546, 2047, 2549, 2994, 3348, 3607, 3785, 3901, 3975, 4022, 4050, 4068, 4079, 4085, 4089, 4092, 4093, 4094 }; if (d > 2047) return 4095; if (d < -2047) return 0; int w = d & 127; d = (d >> 7) + 16; return (T[d] * (128 - w) + T[d + 1] * w + 64) >> 7; }
    SprTables() { int pi = 0; for (int x = -2047; x <= 2047; x++) { int v = squash(x); for (int i = pi; i <= v && i < 4096; i++) stretch[i] = (short)x; if (v + 1 > pi) pi = v + 1; } for (int i = pi; i < 4096; i++) stretch[i] = 2047;
        for (int i = 0; i < 64; i++) { int n = i < 40 ? i : 40; rate[i] = 65536 * 2 / (2 * n + 3); trust[i] = 256 * (2 * i + 1) / (2 * i + 5); } }
};
static const SprTables SPRT;

// what comes next, bit by bit. A color is 8 bits, the first ones say roughly which color it is
struct SprModel {
    // Each of the nine guesses has 4096 trees of 255 steps. A tree is 17 cache lines: the first four bits of a color in one, the last four in one of sixteen. So a pixel
    // costs two trips to the memory for each guess instead of sixteen, and that's nearly all the time this takes
    enum { C = 9, TREES = 4096, TREE = 17 * 16 }; struct Cell { uint16_t p; uint8_t n, pad; };
    struct Slots { uint16_t s[256]; Slots() { for (int k = 0; k < 256; k++) { int l = 0; while (k >> (l + 1)) l++; s[k] = (uint16_t)(l < 4 ? k : ((k >> (l - 4)) - 15) * 16 + (1 << (l - 4) | (k & ((1 << (l - 4)) - 1)))); } } };
    static const uint16_t* slots() { static const Slots S; return S.s; }
    std::vector<Cell> mem; Cell* tab; Cell* row[C]; const uint16_t* slot; int w[256][C]; uint16_t mask[4096]; const unsigned char (*pal)[3];
    int x[C], pr;
    SprModel(const unsigned char (*pal_)[3]) : slot(slots()), pal(pal_) { const Cell none = { 32768, 0, 0 }; mem.assign((size_t)C * TREES * TREE + 16, none); tab = mem.data(); while ((uintptr_t)tab & 63) tab++; for (Cell*& r : row) r = tab; for (auto& s : w) for (int& v : s) v = 65536 * 3 / 10; for (auto& m : mask) m = 32768; }
    static uint32_t mix32(uint32_t v) { v *= 0x9E3779B1u; return v ^ v >> 15; }
    // L left, U up, A up left, B up right, V two to the left, T two up, O the pose before at this spot, O2 one further along there
    void around(int L, int U, int A, int B, int V2, int T, int O, int O2) {
        int r = 0, g = 0, b = 0, k = 0; for (int q : { L, L, U, U, A, B }) if (q) { r += pal[q][0]; g += pal[q][1]; b += pal[q][2]; k++; } if (k) { r /= k; g /= k; b /= k; }
        int gr[3]; for (int i = 0; i < 3; i++) { int v = L && U && A ? pal[L][i] + pal[U][i] - pal[A][i] : L ? pal[L][i] : U ? pal[U][i] : 0; gr[i] = v < 0 ? 0 : v > 255 ? 255 : v; }
        const uint32_t c[C] = { 0, (uint32_t)L, (uint32_t)U, (uint32_t)(L >> 1 << 8 | U >> 1), (uint32_t)(r >> 4 << 8 | (g >> 4) << 4 | b >> 4), (uint32_t)(gr[0] >> 4 << 8 | (gr[1] >> 4) << 4 | gr[2] >> 4), (uint32_t)(L >> 3 << 10 | U >> 3 << 5 | B >> 3), (uint32_t)(O << 5 | (L ? L : U) >> 3), (uint32_t)((r + g + b) / 12 << 10 | V2 >> 3 << 5 | (O2 ? O2 : T) >> 3) };
        for (int i = 0; i < C; i++) { row[i] = tab + ((size_t)i * TREES + (mix32(c[i] + i * 77777u) & (TREES - 1))) * TREE; _mm_prefetch((const char*)row[i], _MM_HINT_T0); }
    }
    int guess(int node) {        // 0..65535, how likely the next bit is a one
        const int s = slot[node]; if ((node & ~15) == 16) for (int i = 0; i < C; i++) _mm_prefetch((const char*)(row[i] + s), _MM_HINT_T0);
        int64_t dot = 0; for (int i = 0; i < C; i++) { const Cell& c = row[i][s]; x[i] = SPRT.stretch[c.p >> 4] * SPRT.trust[c.n] >> 8; dot += (int64_t)x[i] * w[node][i]; }
        pr = SprTables::squash((int)(dot >> 16)); int q = pr * 16 + 8; return q < 48 ? 48 : q > 65488 ? 65488 : q;
    }
    void learn(int node, int bit) {
        const int err = ((bit << 12) - pr) * 10, s = slot[node], to = bit ? 65535 : 0; for (int i = 0; i < C; i++) { w[node][i] += (x[i] * err + 0x8000) >> 16; Cell& c = row[i][s]; c.p = (uint16_t)(c.p + ((to - (int)c.p) * (int64_t)SPRT.rate[c.n] >> 16)); if (c.n < 63) c.n++; }
    }
    int maskGuess(int c) const { int q = mask[c]; return q < 64 ? 64 : q > 65472 ? 65472 : q; }
    void maskLearn(int c, int bit) { mask[c] = (uint16_t)(mask[c] + ((bit ? 65535 : 0) - (int)mask[c]) / 24); }
};
struct SprReader { const uint8_t* s; const uint8_t* e; uint32_t x1 = 0, x2 = 0xffffffffu, x = 0; SprReader(const uint8_t* a, size_t n) : s(a), e(a + n) { for (int i = 0; i < 4; i++) x = x << 8 | next(); } uint32_t next() { return s < e ? *s++ : 0; }
    int bit(int p1) { uint32_t m = x1 + (uint32_t)(((uint64_t)(x2 - x1) * (uint32_t)p1) >> 16); int b = x <= m; if (b) x2 = m; else x1 = m + 1; while (!((x1 ^ x2) >> 24)) { x1 <<= 8; x2 = x2 << 8 | 255; x = x << 8 | next(); } return b; } };
// the pixels around one, read without leaving the picture
struct SprSpot { const uint8_t* c; const uint8_t* o; int P, X, Y; int at(int dx, int dy) const { int a = X + dx, b = Y + dy; return a < 0 || b < 0 || a >= P ? 0 : c[b * P + a]; } int was(int dx, int dy) const { int a = X + dx, b = Y + dy; return !o || a >= P || b >= P ? 0 : o[b * P + a]; }
    int outline() const { return !!at(-1, 0) | !!at(-2, 0) << 1 | !!at(0, -1) << 2 | !!at(0, -2) << 3 | !!at(-1, -1) << 4 | !!at(1, -1) << 5 | !!at(2, -1) << 6 | !!was(0, 0) << 7 | !!was(1, 0) << 8 | !!was(0, 1) << 9 | !!was(1, 1) << 10 | (Y > P / 2) << 11; } };

// the file: how many parts, and for each the first pose, how many poses, where it starts and how long it is. Every part stands alone, so they unpack side by side
struct SprPart { uint32_t first, poses, at, size; };
static bool sprParts(const uint8_t* bin, size_t size, int poses, std::vector<SprPart>& out) {
    if (size < 8 || memcmp(bin, "SPR1", 4)) return false; uint32_t n; memcpy(&n, bin + 4, 4); if (n > 64 || size < 8 + n * 16) return false;
    for (uint32_t k = 0; k < n; k++) { SprPart h; memcpy(&h, bin + 8 + k * 16, 16); if ((int)(h.first + h.poses) > poses || (size_t)h.at + h.size > size) return false; out.push_back(h); } return true;
}
template <class F> static void sprPart(const uint8_t* bin, SprPart h, uint8_t* px, int views, int P, const unsigned char (*pal)[3], F&& tick) {   // tick: called after every pose
    const size_t one = (size_t)P * P; SprModel* m = new SprModel(pal); SprReader in(bin + h.at, h.size);
    for (uint32_t f = h.first; f < h.first + h.poses; f++) { for (int v = 0; v < views; v++) { uint8_t* c = px + ((size_t)f * views + v) * one; SprSpot s = { c, f > h.first ? c - (size_t)views * one : 0, P, 0, 0 };
            for (s.Y = 0; s.Y < P; s.Y++) for (s.X = 0; s.X < P; s.X++) { int o = s.outline(), b = in.bit(m->maskGuess(o)); m->maskLearn(o, b); uint8_t& d = c[s.Y * P + s.X]; if (!b) { d = 0; continue; }
                m->around(s.at(-1, 0), s.at(0, -1), s.at(-1, -1), s.at(1, -1), s.at(-2, 0), s.at(0, -2), s.was(0, 0), s.was(1, 0)); int node = 1; while (node < 256) { int q = in.bit(m->guess(node)); m->learn(node, q); node = node * 2 + q; } d = (uint8_t)node; } }
        tick(); }
    delete m;
}
static bool sprUnpack(const uint8_t* bin, size_t size, uint8_t* px, int views, int P, int poses, const unsigned char (*pal)[3]) {
    std::vector<SprPart> parts; if (!sprParts(bin, size, poses, parts)) return false; std::vector<std::thread> T;   // all of it at once, for the tools
    for (const SprPart& h : parts) T.emplace_back([=] { sprPart(bin, h, px, views, P, pal, [] {}); }); for (auto& t : T) t.join(); return true;
}
