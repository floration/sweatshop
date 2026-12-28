// sprpack.cpp - packs the rendered clay pictures into src/sprites.bin. build.bat builds and runs it when tools/clay_diver.py (pack) has
// left obj\pack.raw behind. Of the palette colors that are close enough to a pixel it takes the one that is cheap to write down:
// how much that may cost is turned up until everything fits.
//   sprpack in.raw out.bin [bytes it may take]
#include "../src/sprcodec.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>

typedef unsigned char u8;
struct Writer { std::vector<u8> out; uint32_t x1 = 0, x2 = 0xffffffffu; void bit(int p1, int b) { uint32_t m = x1 + (uint32_t)(((uint64_t)(x2 - x1) * (uint32_t)p1) >> 16); if (b) x2 = m; else x1 = m + 1; while (!((x1 ^ x2) >> 24)) { out.push_back(x2 >> 24); x1 <<= 8; x2 = x2 << 8 | 255; } } void end() { for (int i = 0; i < 4; i++) { out.push_back(x1 >> 24); x1 <<= 8; } } };
static float bitCost[4097]; static float tmaxf(float a, float b) { return a > b ? a : b; }

int main(int argc, char** argv) {
    if (argc < 3) return 1; FILE* f = fopen(argv[1], "rb"); if (!f) { printf("sprpack: no %s\n", argv[1]); return 1; } int32_t h[3]; static u8 pal[256][3]; if (fread(h, 4, 3, f) != 3 || fread(pal, 1, 768, f) != 768) return 1; const int poses = h[0], views = h[1], P = h[2]; const size_t one = (size_t)P * P, N = one * views * poses; std::vector<u8> rgb(N * 4); if (fread(rgb.data(), 1, N * 4, f) != N * 4) { printf("sprpack: the file is cut short\n"); return 1; } fclose(f);
    const size_t most = argc > 3 ? (size_t)atoll(argv[3]) : 6600000; for (int i = 0; i <= 4096; i++) bitCost[i] = -log2f(tmaxf(i, 0.5f) / 4096);
    // the closest colors for every color, by 5 bits a channel
    enum { K = 14 }; std::vector<u8> close((size_t)32768 * K); for (int c = 0; c < 32768; c++) { int r = (c >> 10) * 8 + 4, g = (c >> 5 & 31) * 8 + 4, b = (c & 31) * 8 + 4; int d[256]; for (int i = 1; i < 256; i++) { int x = r - pal[i][0], y = g - pal[i][1], z = b - pal[i][2]; d[i] = 2 * x * x + 4 * y * y + z * z; } for (int k = 0; k < K; k++) { int m = 0; for (int i = 1; i < 256; i++) if (d[i] >= 0 && (!m || d[i] < d[m])) m = i; close[(size_t)c * K + k] = (u8)m; d[m] = -1; } }
    const int parts = poses < 8 ? poses : 8; std::vector<u8> px(N); float lambda = 0;
    for (int go = 0; go < 12; go++) {
        std::vector<Writer> W(parts); std::vector<double> err(parts, 0), cnt(parts, 0); std::vector<std::thread> T; auto t0 = std::chrono::steady_clock::now();
        for (int k = 0; k < parts; k++) T.emplace_back([&, k] { SprModel* m = new SprModel(pal); Writer& w = W[k]; int a = poses * k / parts, e = poses * (k + 1) / parts; float seen[256]; int stamp[256] = {}, now = 0; double er = 0, n = 0;
            for (int p = a; p < e; p++) for (int v = 0; v < views; v++) { size_t at0 = ((size_t)p * views + v) * one; u8* c = &px[at0]; SprSpot s = { c, p > a ? c - (size_t)views * one : 0, P, 0, 0 };
                for (s.Y = 0; s.Y < P; s.Y++) for (s.X = 0; s.X < P; s.X++) { const size_t at = s.Y * P + s.X; const u8* q = &rgb[(at0 + at) * 4]; int o = s.outline(), b = q[3] > 127; w.bit(m->maskGuess(o), b); m->maskLearn(o, b); if (!b) { c[at] = 0; continue; }
                    m->around(s.at(-1, 0), s.at(0, -1), s.at(-1, -1), s.at(1, -1), s.at(-2, 0), s.at(0, -2), s.was(0, 0), s.was(1, 0)); now++; const u8* cl = &close[(size_t)(q[0] >> 3 << 10 | q[1] >> 3 << 5 | q[2] >> 3) * K]; int best = 0; float bc = 1e18f, be = 0;
                    for (int i = 0; i < K; i++) { int id = cl[i], x = q[0] - pal[id][0], y = q[1] - pal[id][1], z = q[2] - pal[id][2]; float d = (2 * x * x + 4 * y * y + z * z) / 7.0f, cost = d; if (cost >= bc) continue;
                        if (lambda > 0) for (int j = 7, node = 1; j >= 0; j--) { if (stamp[node] != now) { stamp[node] = now; seen[node] = m->guess(node) / 65536.0f; } int bit = id >> j & 1; cost += lambda * bitCost[(int)((bit ? seen[node] : 1 - seen[node]) * 4096)]; node = node * 2 + bit; }
                        if (cost < bc) { bc = cost; best = id; be = d; } }
                    er += be; n++; c[at] = (u8)best; for (int j = 7, node = 1; j >= 0; j--) { int bit = best >> j & 1; w.bit(m->guess(node), bit); m->learn(node, bit); node = node * 2 + bit; } } }
            w.end(); err[k] = er; cnt[k] = n; delete m; });
        for (auto& t : T) t.join(); size_t size = 8 + parts * 16; double er = 0, n = 0; for (int k = 0; k < parts; k++) { size += W[k].out.size(); er += err[k]; n += cnt[k]; }
        printf("sprpack: %d poses, %.0f pixels, thrift %.0f: %u bytes, %.2f bits a pixel, colors off by %.2f, %.0f s\n", poses, n, lambda, (unsigned)size, size * 8.0 / n, sqrt(er / n), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); fflush(stdout);
        if (size <= most || go == 11) {
            std::vector<u8> out(8 + parts * 16); memcpy(out.data(), "SPR1", 4); uint32_t np = parts; memcpy(&out[4], &np, 4); for (int k = 0; k < parts; k++) { uint32_t a = poses * k / parts, d[4] = { a, (uint32_t)(poses * (k + 1) / parts) - a, (uint32_t)out.size(), (uint32_t)W[k].out.size() }; memcpy(&out[8 + k * 16], d, 16); out.insert(out.end(), W[k].out.begin(), W[k].out.end()); }
            std::vector<u8> back(N); t0 = std::chrono::steady_clock::now(); if (!sprUnpack(out.data(), out.size(), back.data(), views, P, poses, pal) || back != px) { printf("sprpack: IT DOES NOT UNPACK TO THE SAME PICTURES\n"); return 1; }
            printf("sprpack: unpacks to the same in %.2f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); f = fopen(argv[2], "wb"); if (!f || fwrite(out.data(), 1, out.size(), f) != out.size()) return 1; fclose(f); return 0; }
        lambda = lambda < 1 ? 1 : lambda * 1.6f;
    }
    return 1;
}
