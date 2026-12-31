// pack.h - the fonts and the long texts are deflated inside the exe (tools\pack.ps1 does that). This unpacks them.
#pragma once
#include "gfx.h"

struct Huff {   // one table for the next 15 bits: symbol * 16 + length
    std::vector<u16> t = std::vector<u16>(1 << 15);
    void make(const u8* len, int n) {
        int count[16] = {}, next[16] = {};
        for (int i = 0; i < n; i++) count[len[i]]++;
        count[0] = 0;
        for (int i = 1, c = 0; i < 16; i++) next[i] = c = (c + count[i - 1]) << 1;
        std::fill(t.begin(), t.end(), (u16)0);
        for (int i = 0; i < n; i++) {
            const int l = len[i]; if (!l) continue;
            int code = next[l]++, rev = 0;
            for (int b = 0; b < l; b++) rev |= (code >> b & 1) << (l - 1 - b);
            for (int k = rev; k < 1 << 15; k += 1 << l) t[k] = (u16)(i << 4 | l);
        }
    }
};
// 4 bytes with the real size, then a deflate stream. Empty when something is wrong with it
static std::vector<u8> unpack(const u8* s, size_t n) {
    std::vector<u8> o; if (n < 5) return o;
    const size_t want = s[0] | s[1] << 8 | s[2] << 16 | (size_t)s[3] << 24; const u8 *p = s + 4, *e = s + n; o.reserve(want);
    u64 buf = 0; int have = 0;
    auto need = [&](int k) { while (have < k) { buf |= (u64)(p < e ? *p : 0) << have; p++; have += 8; } };
    auto bits = [&](int k) { need(k); const int v = (int)(buf & ((1ull << k) - 1)); buf >>= k; have -= k; return v; };
    auto sym = [&](const Huff& h) { need(15); const int v = h.t[buf & 32767], l = v & 15; if (!l) return -1; buf >>= l; have -= l; return v >> 4; };
    static const u16 LB[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const u8 LX[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 DB[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const u8 ORDER[] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    Huff lit, dist, lens; bool last = false;
    while (!last && p <= e + 8) {
        last = bits(1) != 0; const int kind = bits(2); u8 len[320] = {};
        if (kind == 0) {
            bits(have & 7); const int k = bits(16); bits(16);
            for (int i = 0; i < k; i++) o.push_back((u8)bits(8));
            continue;
        }
        if (kind == 1) {
            for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            lit.make(len, 288); std::fill(len, len + 30, (u8)5); dist.make(len, 30);
        } else if (kind == 2) {
            const int nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4;
            for (int i = 0; i < nc; i++) len[ORDER[i]] = (u8)bits(3);
            lens.make(len, 19); memset(len, 0, sizeof len);
            for (int i = 0; i < nl + nd;) {
                const int c = sym(lens); if (c < 0) return {};
                if (c < 16) { len[i++] = (u8)c; continue; }
                const u8 v = c == 16 && i ? len[i - 1] : 0; int k = c == 16 ? 3 + bits(2) : c == 17 ? 3 + bits(3) : 11 + bits(7);
                while (k-- && i < 320) len[i++] = v;
            }
            lit.make(len, nl); dist.make(len + nl, nd);
        } else return {};
        for (;;) {
            const int c = sym(lit); if (c < 0 || p > e + 8) return {};
            if (c < 256) { o.push_back((u8)c); continue; }
            if (c == 256) break;
            if (c > 285) return {};
            const int n2 = LB[c - 257] + bits(LX[c - 257]), d = sym(dist); if (d < 0 || d > 29) return {};
            const size_t back = DB[d] + bits(d < 4 ? 0 : d / 2 - 1); if (back > o.size()) return {};
            for (int i = 0; i < n2; i++) o.push_back(o[o.size() - back]);
        }
    }
    if (o.size() != want) o.clear();
    return o;
}
// a resource of several pieces: how many, how long each is, and the pieces. Only the wanted one is unpacked
static std::vector<u8> packedPiece(LPCWSTR name, LPCWSTR type, u32 which) {
    HRSRC r = FindResourceW(0, name, type); if (!r) return {};
    const u8* s = (const u8*)LockResource(LoadResource(0, r)); const size_t n = SizeofResource(0, r); auto at = [&](size_t p) { u32 v = 0; if (p + 4 <= n) memcpy(&v, s + p, 4); return v; };
    const u32 count = at(0); if (which >= count || 4 + 4 * (size_t)count > n) return {};
    size_t p = 4 + 4 * (size_t)count; for (u32 i = 0; i < which; i++) p += at(4 + 4 * (size_t)i);
    const size_t len = at(4 + 4 * (size_t)which); return p + len > n ? std::vector<u8>() : unpack(s + p, len);
}
static std::vector<u8> packed(LPCWSTR name, LPCWSTR type) {
    HRSRC r = FindResourceW(0, name, type); if (!r) return {};
    return unpack((const u8*)LockResource(LoadResource(0, r)), SizeofResource(0, r));
}
// Call it right after loadFonts. The lettering fonts come first and sorted: pictures in old save files know their font by its number
static void packedFonts() {
    static std::vector<FontDef> mine; mine.clear();
    const std::vector<u8> dos = packed(L"DOS", L"ZDOS"); DWORD one = 0;
    if (!dos.empty() && AddFontMemResourceEx((void*)dos.data(), (DWORD)dos.size(), 0, &one)) g_dosFont = widen(ttfFace(dos.data(), dos.size()));
    EnumResourceNamesW(0, L"ZFONT", [](HMODULE, LPCWSTR type, LPWSTR name, LONG_PTR) -> BOOL {
        const std::vector<u8> d = packed(name, type); DWORD n = 0; const str f = ttfFace(d.data(), d.size());
        if (f.empty() || !AddFontMemResourceEx((void*)d.data(), (DWORD)d.size(), 0, &n)) return TRUE;
        str key; for (const wchar_t* c = name; *c; c++) key += (char)tolower(*c);
        mine.push_back({ key, widen(f), FW_BOLD, false }); return TRUE;
    }, 0);
    std::sort(mine.begin(), mine.end(), [](const FontDef& a, const FontDef& b) { return a.name < b.name; });
    g_fonts.insert(g_fonts.begin(), mine.begin(), mine.end());
}
