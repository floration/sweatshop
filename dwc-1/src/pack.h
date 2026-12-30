// pack.h - reads data\pack.bin, which sits inside the exe as a resource: every model that tools\models.py made in Blender.
#pragma once
#include <windows.h>
#include <map>
#include "mesh.h"

// plain deflate, the way it comes out of zlib with no header
struct Inflate {
    const u8* s; size_t n, at = 0; u32 buf = 0; int cnt = 0; std::vector<u8>& o; bool bad = false; struct Huf { u16 count[16], sym[288]; };
    Inflate(const u8* d, size_t k, std::vector<u8>& out) : s(d), n(k), o(out) {}
    u32 bits(int k) { while (cnt < k) { if (at >= n) { bad = true; return 0; } buf |= (u32)s[at++] << cnt; cnt += 8; } u32 v = buf & ((1u << k) - 1); buf >>= k; cnt -= k; return v; }
    static void make(Huf& h, const u8* l, int k) { memset(h.count, 0, sizeof h.count); for (int i = 0; i < k; i++) h.count[l[i]]++; h.count[0] = 0; u16 of[16]; of[1] = 0; for (int i = 1; i < 15; i++) of[i + 1] = of[i] + h.count[i]; for (int i = 0; i < k; i++) if (l[i]) h.sym[of[l[i]]++] = (u16)i; }
    int sym(const Huf& h) { int code = 0, first = 0, index = 0; for (int l = 1; l < 16; l++) { code |= (int)bits(1); int c = h.count[l]; if (code - c < first) return h.sym[index + (code - first)]; index += c; first += c; first <<= 1; code <<= 1; if (bad) return 256; } bad = true; return 256; }
    bool run() {
        static const u16 LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, LE[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 }, DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 }, DE[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 }; static const u8 OR[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
        for (u32 last = 0; !last && !bad;) {
            last = bits(1); u32 ty = bits(2); if (ty == 0) { buf = 0; cnt = 0; if (at + 4 > n) return false; u32 k = s[at] | s[at + 1] << 8; at += 4; if (at + k > n) return false; o.insert(o.end(), s + at, s + at + k); at += k; continue; } if (ty == 3) return false; Huf a, b; u8 l[320];
            if (ty == 1) { for (int i = 0; i < 288; i++) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; make(a, l, 288); for (int i = 0; i < 30; i++) l[i] = 5; make(b, l, 30); }
            else { int nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4; memset(l, 0, sizeof l); for (int i = 0; i < nc; i++) l[OR[i]] = (u8)bits(3); make(a, l, 19); memset(l, 0, sizeof l); int i = 0; while (i < nl + nd && !bad) { int q = sym(a); if (q < 16) l[i++] = (u8)q; else { u8 v = 0; int r; if (q == 16) { if (!i) return false; v = l[i - 1]; r = 3 + bits(2); } else if (q == 17) r = 3 + bits(3); else r = 11 + bits(7); if (i + r > nl + nd) return false; while (r--) l[i++] = v; } } u8 d[32] = {}; memcpy(d, l + nl, nd); make(a, l, nl); make(b, d, nd); }
            for (;;) { int q = sym(a); if (bad) return false; if (q < 256) o.push_back((u8)q); else if (q == 256) break; else { q -= 257; if (q > 28) return false; u32 k = LB[q] + bits(LE[q]); int e = sym(b); if (e > 29) return false; size_t d = DB[e] + bits(DE[e]); if (d > o.size()) return false; size_t p = o.size() - d; for (u32 i = 0; i < k; i++) o.push_back(o[p + i]); } }
        }
        return !bad;
    }
};

struct Pack {
    struct Mesh { std::vector<MV> v; std::vector<u32> ix; u32 solid = 0; }; std::map<std::string, Mesh> m; std::map<std::string, std::vector<float>> x;
    bool load() {
        HRSRC h = FindResourceA(0, MAKEINTRESOURCEA(100), MAKEINTRESOURCEA(10)); if (!h) return false; const u8* d = (const u8*)LockResource(LoadResource(0, h)); size_t n = SizeofResource(0, h); if (!d || n < 16) return false; u32 raw; memcpy(&raw, d, 4); std::vector<u8> b; b.reserve(raw); Inflate z(d + 4, n - 4, b); if (!z.run() || b.size() != raw) return false;
        const u8* p = b.data(), *end = p + b.size(); auto rd = [&](void* to, size_t k) { if (p + k > end) { memset(to, 0, k); p = end; return; } memcpy(to, p, k); p += k; }; char id[4]; u32 nm, nx; rd(id, 4); rd(&nm, 4); rd(&nx, 4); if (memcmp(id, "TOPK", 4)) return false;
        for (u32 q = 0; q < nm; q++) {
            char name[17] = {}; u32 c[3]; float f[6]; rd(name, 16); rd(c, 12); rd(f, 24); u32 nv = c[0], ni = c[1]; if (p + (size_t)nv * 26 + (size_t)ni * 3 > end) return false; Mesh& M = m[name]; M.v.resize(nv); M.ix.resize(ni); M.solid = c[2];
            auto col16 = [&](int comps, auto put) { size_t k = (size_t)nv * comps; for (int a = 0; a < comps; a++) { u32 s = 0; for (u32 i = 0; i < nv; i++) { size_t j = (size_t)a * nv + i; s += p[j] | (u32)p[j + k] << 8; put(M.v[i], a, (u16)s); } } p += k * 2; };
            col16(3, [&](MV& v, int a, u16 s) { (&v.p.x)[a] = f[a] + s * f[3 + a]; }); col16(2, [&](MV& v, int a, u16 s) { (&v.n.x)[a] = (i16)s / 32767.0f; }); col16(2, [&](MV& v, int a, u16 s) { v.uv[a] = (i16)s; });
            for (MV& v : M.v) { float ax = v.n.x, ay = v.n.y, az = 1 - fabsf(ax) - fabsf(ay); if (az < 0) { float bx = (1 - fabsf(ay)) * (ax >= 0 ? 1 : -1), by = (1 - fabsf(ax)) * (ay >= 0 ? 1 : -1); ax = bx; ay = by; } v.n = norm(V(ax, ay, az)); }
            for (int a = 0; a < 12; a++) { u8 s = 0; for (u32 i = 0; i < nv; i++) { s = (u8)(s + *p++); MV& v = M.v[i]; if (a < 4) ((u8*)&v.c)[a] = s; else if (a == 4) v.ro = s; else if (a == 5) v.me = s; else if (a == 6) v.ki = s; else if (a == 7) v.em = s; else v.bn[a - 8] = s; } }
            i64 top = -1; for (u32 i = 0; i < ni; i++) { i64 v = top + 1 - (p[i] | p[i + ni] << 8 | p[i + ni * 2] << 16); if (v < 0 || v >= nv) return false; M.ix[i] = (u32)v; if (v > top) top = v; } p += (size_t)ni * 3;
        }
        for (u32 q = 0; q < nx; q++) { char name[17] = {}; u32 k; rd(name, 16); rd(&k, 4); std::vector<float>& f = x[name]; if (k > 4096) return false; f.resize(k); rd(f.data(), k * 4); } return true;
    }
};
