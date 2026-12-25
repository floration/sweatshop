// zst.h - unpacks Zstandard files (RFC 8878). Cocaine Diesel ships its maps as .cdmap.zst and its textures as .dds.zst
#pragma once

struct ZBits {   // read from the end towards the start. Past the start there are only zeros
    const u8* p = nullptr; long long left = 0, size = 0;
    static int top(u32 v) { int n = -1; while (v) { v >>= 1; n++; } return n; }
    bool init(const u8* s, size_t n) { if (!n || !s[n - 1]) return false; p = s; size = (long long)n; left = (size - 1) * 8 + top(s[n - 1]); return true; }
    u32 peek(int n) const {
        if (n <= 0) return 0; long long at = left - n; int pad = 0; if (at < 0) { pad = (int)std::min<long long>(-at, n); at = 0; } if (pad >= n) return 0;
        u64 v = 0; const long long b = at >> 3; for (int i = 0; i < 8 && b + i < size; i++) v |= (u64)p[b + i] << (8 * i); v >>= at & 7; return (u32)((v & ((1ull << (n - pad)) - 1)) << pad);
    }
    u32 get(int n) { u32 v = peek(n); left -= n; return v; }
};
struct ZFse {   // a table of states: the symbol, and how to get to the next state
    struct E { u8 sym, bits; u16 base; }; std::vector<E> t; int log = 0;
    void one(u8 s) { log = 0; t.assign(1, E{ s, 0, 0 }); }
    bool make(const short* norm, int n, int lg) {
        log = lg; const int size = 1 << lg, step = (size >> 1) + (size >> 3) + 3; t.assign(size, E{ 0, 0, 0 }); u32 next[256] = {}; int high = size, pos = 0; for (int s = 0; s < n; s++) if (norm[s] == -1) { if (!high) return false; t[--high].sym = (u8)s; next[s] = 1; }
        for (int s = 0; s < n; s++) if (norm[s] > 0) { next[s] = norm[s]; for (int i = 0; i < norm[s]; i++) { t[pos].sym = (u8)s; do pos = (pos + step) & (size - 1); while (pos >= high); } } if (pos) return false;
        for (auto& e : t) { u32 k = next[e.sym]++; e.bits = (u8)(lg - ZBits::top(k)); e.base = (u16)((k << e.bits) - size); } return true;
    }
    bool read(const u8*& p, const u8* e, int maxSym, int maxLog) {   // the description in front of the data
        const long long all = (long long)(e - p) * 8; long long at = 0; auto bits = [&](int n) { u32 v = 0; for (int i = 0; i < n; i++, at++) if (at < all) v |= (u32)(p[at >> 3] >> (at & 7) & 1) << i; return v; };
        const int lg = (int)bits(4) + 5; if (lg > maxLog) return false; short norm[256] = {}; int n = 0, rest = 1 << lg;
        while (rest > 0 && n < maxSym) {
            const int b = ZBits::top(rest + 1) + 1; u32 v = bits(b); const u32 low = (1u << (b - 1)) - 1, lim = (1u << b) - 1 - (rest + 1); if ((v & low) < lim) { at--; v &= low; } else if (v > low) v -= lim; const int c = (int)v - 1; rest -= c < 0 ? 1 : c; norm[n++] = (short)c;
            if (!c) for (u32 r = 3; r == 3;) { r = bits(2); if (n + (int)r > maxSym) return false; n += r; }
        }
        if (rest || at > all) return false; p += (at + 7) >> 3; return make(norm, n, lg);
    }
};
struct ZHuf {
    std::vector<std::pair<u8, u8>> t; int log = 0;   // symbol, length
    bool read(const u8*& p, const u8* e) {
        if (p >= e) return false; u8 w[256] = {}; int n = 0; const int h = *p++;
        if (h >= 128) { n = h - 127; if (e - p < (n + 1) / 2) return false; for (int i = 0; i < n; i++) w[i] = i & 1 ? p[i / 2] & 15 : p[i / 2] >> 4; p += (n + 1) / 2; }
        else { if (e - p < h) return false; const u8 *q = p, *z = p + h; p = z; ZFse f; ZBits b; if (!f.read(q, z, 256, 6) || !b.init(q, z - q)) return false; u32 s[2]; s[0] = b.get(f.log); s[1] = b.get(f.log); if (b.left < 0) return false; for (int k = 0;; k ^= 1) { if (n > 253) return false; auto& x = f.t[s[k]]; w[n++] = x.sym; s[k] = x.base + b.get(x.bits); if (b.left < 0) { w[n++] = f.t[s[k ^ 1]].sym; break; } } }
        u32 sum = 0; for (int i = 0; i < n; i++) { if (w[i] > 11) return false; if (w[i]) sum += 1u << (w[i] - 1); } if (!sum) return false; log = ZBits::top(sum) + 1; const u32 gap = (1u << log) - sum; if (log > 11 || (gap & (gap - 1))) return false; w[n++] = (u8)(ZBits::top(gap) + 1);
        t.clear(); t.reserve((size_t)1 << log); for (int k = 1; k <= log; k++) for (int i = 0; i < n; i++) if (w[i] == k) t.insert(t.end(), (size_t)1 << (k - 1), { (u8)i, (u8)(log + 1 - k) }); return t.size() == (size_t)1 << log;
    }
    bool run(const u8* s, size_t n, u8* o, size_t want) const { ZBits b; if (!b.init(s, n)) return false; for (size_t i = 0; i < want; i++) { auto& x = t[b.peek(log)]; o[i] = x.first; b.left -= x.second; } return b.left == 0; }
};
static bool unzstd(const u8* d, size_t n, std::vector<u8>& out) {
    static const u32 LLB[36] = { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,18,20,22,24,28,32,40,48,64,128,256,512,1024,2048,4096,8192,16384,32768,65536 }, MLB[21] = { 35,37,39,41,43,47,51,59,67,83,99,131,259,515,1027,2051,4099,8195,16387,32771,65539 };
    static const u8 LLX[20] = { 1,1,1,1,2,2,3,3,4,6,7,8,9,10,11,12,13,14,15,16 }, MLX[21] = { 1,1,1,1,2,2,3,3,4,4,5,7,8,9,10,11,12,13,14,15,16 };
    static const short DLL[36] = { 4,3,2,2,2,2,2,2,2,2,2,2,2,1,1,1,2,2,2,2,2,2,2,2,2,3,2,1,1,1,1,1,-1,-1,-1,-1 }, DOF[29] = { 1,1,1,1,1,1,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,-1,-1,-1,-1,-1 }, DML[53] = { 1,4,3,2,2,2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,-1,-1,-1,-1,-1,-1,-1 };
    const size_t MOST = (size_t)1 << 30; const u8 *p = d, *e = d + n; out.clear(); bool any = false; auto le = [](const u8* q, int c) { u64 v = 0; for (int i = 0; i < c; i++) v |= (u64)q[i] << (8 * i); return v; };
    while (e - p >= 4) {
        const u32 magic = (u32)le(p, 4); p += 4; if ((magic & ~15u) == 0x184D2A50) { if (e - p < 4) return false; u64 s = le(p, 4); p += 4; if (s > (u64)(e - p)) return false; p += s; continue; } if (magic != 0xFD2FB528 || p >= e) return false;
        const int fh = *p++, dict = fh & 3, dn = dict == 3 ? 4 : dict, fs = fh >> 6, fn = fs ? 1 << fs : fh >> 5 & 1; if (fh & 8) return false; if (e - p < !(fh & 32) + dn + fn) return false; p += !(fh & 32); if (le(p, dn)) return false; /* packed against something we do not have */ p += dn; const u64 size = le(p, fn) + (fn == 2 ? 256 : 0); p += fn; if (size > MOST) return false; const size_t start = out.size(); if (fn) out.reserve(start + (size_t)size);
        ZHuf huf; ZFse tab[3]; u64 rep[3] = { 1, 4, 8 }; std::vector<u8> lit;
        for (bool last = false; !last;) {
            if (e - p < 3) return false; const u32 bh = (u32)le(p, 3); p += 3; last = bh & 1; const int kind = bh >> 1 & 3; const size_t bs = bh >> 3; if (out.size() + bs > MOST) return false;
            if (kind == 1) { if (p >= e) return false; out.insert(out.end(), bs, *p++); continue; } if (kind == 3 || bs > (size_t)(e - p)) return false; if (!kind) { out.insert(out.end(), p, p + bs); p += bs; continue; }
            const u8* z = p + bs; if (bs < 2) return false; const int lk = p[0] & 3, sf = p[0] >> 2 & 3; size_t ls;   // the bytes that are not repeated from before
            if (lk < 2) { const int hn = !(sf & 1) ? 1 : sf == 1 ? 2 : 3; if (z - p < hn) return false; ls = (size_t)le(p, hn) >> (hn == 1 ? 3 : 4); p += hn; if (ls > 1 << 17 || (lk ? 1 : ls) > (size_t)(z - p)) return false; if (lk) lit.assign(ls, *p++); else { lit.assign(p, p + ls); p += ls; } }
            else {
                const int hn = sf < 2 ? 3 : sf + 2, b = sf < 2 ? 10 : sf == 2 ? 14 : 18; if (z - p < hn) return false; const u64 v = le(p, hn); p += hn; ls = (size_t)(v >> 4 & ((1u << b) - 1)); size_t cs = (size_t)(v >> (4 + b) & ((1u << b) - 1)); if (ls > 1 << 17 || cs > (size_t)(z - p)) return false; const u8 *q = p, *c = p + cs; p = c; if (lk == 2 ? !huf.read(q, c) : huf.t.empty()) return false; lit.assign(ls, 0);
                if (!sf) { if (!huf.run(q, c - q, lit.data(), ls)) return false; } else { if (c - q < 6) return false; size_t part = (ls + 3) / 4, at = 0; size_t s[4] = { (size_t)le(q, 2), (size_t)le(q + 2, 2), (size_t)le(q + 4, 2), 0 }; q += 6; if (s[0] + s[1] + s[2] > (size_t)(c - q) || part * 3 > ls) return false; s[3] = (size_t)(c - q) - s[0] - s[1] - s[2]; for (int i = 0; i < 4; i++) { size_t w = i < 3 ? part : ls - at; if (!huf.run(q, s[i], lit.data() + at, w)) return false; q += s[i]; at += w; } }
            }
            if (p >= z) return false; size_t ns = *p++, la = 0; if (ns >= 128) { const int m = ns < 255 ? 1 : 2; if (z - p < m) return false; ns = m == 1 ? ((ns - 128) << 8) + p[0] : (size_t)le(p, 2) + 0x7F00; p += m; }
            if (ns) {
                if (p >= z) return false; const int modes = *p++; if (modes & 3) return false; for (int k = 0; k < 3; k++) { const int m = modes >> (6 - 2 * k) & 3; static const int MS[3] = { 36, 32, 53 }, ML[3] = { 9, 8, 9 }; if (m == 0) tab[k].make(k == 0 ? DLL : k == 1 ? DOF : DML, k == 0 ? 36 : k == 1 ? 29 : 53, k == 1 ? 5 : 6); else if (m == 1) { if (p >= z || *p >= MS[k]) return false; tab[k].one(*p++); } else if (m == 2) { if (!tab[k].read(p, z, MS[k], ML[k])) return false; } else if (tab[k].t.empty()) return false; }
                ZBits b; if (!b.init(p, z - p)) return false; u32 s[3]; for (int k = 0; k < 3; k++) s[k] = b.get(tab[k].log);
                for (size_t i = 0; i < ns; i++) {
                    const auto &L = tab[0].t[s[0]], &O = tab[1].t[s[1]], &M3 = tab[2].t[s[2]]; if (O.sym > 31) return false; const u64 ov = (1ull << O.sym) + b.get(O.sym); const size_t ml = M3.sym < 32 ? M3.sym + 3u : (size_t)MLB[M3.sym - 32] + b.get(MLX[M3.sym - 32]), ll = L.sym < 16 ? L.sym : (size_t)LLB[L.sym] + b.get(LLX[L.sym - 16]); u64 off;
                    if (ov > 3) { off = ov - 3; rep[2] = rep[1]; rep[1] = rep[0]; rep[0] = off; } else { const int k = (int)ov - 1 + (ll == 0); off = k < 3 ? rep[k] : rep[0] - 1; if (k) { if (k > 1) rep[2] = rep[1]; rep[1] = rep[0]; rep[0] = off; } }
                    if (b.left < 0 || la + ll > lit.size() || out.size() + ll + ml > MOST) return false; out.insert(out.end(), lit.begin() + la, lit.begin() + la + ll); la += ll; if (!off || off > out.size() - start) return false; size_t from = out.size() - (size_t)off, to = out.size(); out.resize(to + ml); for (size_t k = 0; k < ml; k++) out[to + k] = out[from + k];
                    if (i + 1 < ns) { s[0] = L.base + b.get(L.bits); s[2] = M3.base + b.get(M3.bits); s[1] = O.base + b.get(O.bits); }
                }
                if (b.left != 0) return false;
            }
            out.insert(out.end(), lit.begin() + la, lit.end()); p = z;
        }
        if (fn && out.size() - start != size) return false; if (fh & 4) { if (e - p < 4) return false; p += 4; } any = true;
    }
    return any && p == e;
}
