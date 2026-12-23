// assets.h - files packed into the exe, a PNG reader, and the letter sheet.
#pragma once
#include "tilepack.h"
#include <windows.h>

struct Blob { const u8* p; size_t n; };
static Blob resBlob(const char* name) { HRSRC r = FindResourceA(0, name, MAKEINTRESOURCEA(10)); if (!r) fatal("Missing resource %s", name); Blob b = { (const u8*)LockResource(LoadResource(0, r)), SizeofResource(0, r) }; return b; }

// ---- inflate and PNG (8-bit RGB or RGBA, not interlaced)
struct Inflate {
    const u8* p; size_t n, pos = 0; u32 bit = 0; int nb = 0; std::vector<u8> out; struct Huff { u16 cnt[16], sym[320]; };
    int bits(int k) { while (nb < k) { bit |= (u32)(pos < n ? p[pos] : 0) << nb; pos++; nb += 8; } int v = (int)(bit & ((1u << k) - 1)); bit >>= k; nb -= k; return v; }
    static void build(Huff& h, const u8* l, int m) { memset(h.cnt, 0, sizeof h.cnt); for (int i = 0; i < m; i++) h.cnt[l[i]]++; h.cnt[0] = 0; u16 o[16]; o[1] = 0; for (int i = 1; i < 15; i++) o[i + 1] = o[i] + h.cnt[i]; for (int i = 0; i < m; i++) if (l[i]) h.sym[o[l[i]]++] = (u16)i; }
    int sym(const Huff& h) { int code = 0, first = 0, idx = 0; for (int i = 1; i < 16; i++) { code |= bits(1); int c = h.cnt[i]; if (code - c < first) return h.sym[idx + code - first]; idx += c; first = (first + c) << 1; code <<= 1; } return -1; }
    bool run() {
        static const u16 LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
        static const u8 LE[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 }, DE_[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 }, OR[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
        for (;;) { if (pos > n + 8) return false; int last = bits(1), ty = bits(2); if (ty == 0) { bit = 0; nb = 0; if (pos + 4 > n) return false; size_t l = p[pos] | p[pos + 1] << 8; pos += 4; if (pos + l > n) return false; out.insert(out.end(), p + pos, p + pos + l); pos += l; }
            else if (ty < 3) { Huff a, b; u8 l[320] = {}; if (ty == 1) { for (int i = 0; i < 288; i++) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; build(a, l, 288); for (int i = 0; i < 30; i++) l[i] = 5; build(b, l, 30); }
                else { int hl = bits(5) + 257, hd = bits(5) + 1, hc = bits(4) + 4; u8 c[19] = {}; for (int i = 0; i < hc; i++) c[OR[i]] = (u8)bits(3); build(a, c, 19); int i = 0; while (i < hl + hd) { int s = sym(a); if (s < 0) return false; if (s < 16) l[i++] = (u8)s; else { int v = 0, r; if (s == 16) { v = i ? l[i - 1] : 0; r = 3 + bits(2); } else if (s == 17) r = 3 + bits(3); else r = 11 + bits(7); while (r-- && i < 320) l[i++] = (u8)v; } } build(a, l, hl); build(b, l + hl, hd); }
                for (;;) { int s = sym(a); if (s < 0 || pos > n + 8) return false; if (s < 256) out.push_back((u8)s); else if (s == 256) break; else { s -= 257; if (s > 28) return false; int le = LB[s] + bits(LE[s]); int d = sym(b); if (d < 0 || d > 29) return false; size_t ds = DB[d] + bits(DE_[d]); if (ds > out.size()) return false; size_t f = out.size() - ds; for (int k = 0; k < le; k++) out.push_back(out[f + k]); } } }
            else return false; if (last) return true; }
    }
};
static std::vector<u8> readPng(Blob b, int& w, int& h) {
    std::vector<u8> z, px; size_t i = 8; int ch = 4; auto be = [&](size_t a) { return (u32)b.p[a] << 24 | b.p[a + 1] << 16 | b.p[a + 2] << 8 | b.p[a + 3]; };
    while (i + 12 <= b.n) { u32 l = be(i); const char* t = (const char*)b.p + i + 4; if (!memcmp(t, "IHDR", 4)) { w = be(i + 8); h = be(i + 12); ch = b.p[i + 17] == 6 ? 4 : 3; } if (!memcmp(t, "IDAT", 4)) z.insert(z.end(), b.p + i + 8, b.p + i + 8 + l); i += l + 12; }
    if (z.size() < 6) fatal("Bad picture in the exe"); Inflate f; f.p = z.data() + 2; f.n = z.size() - 2; f.out.reserve((size_t)w * h * ch + h); size_t st = (size_t)w * ch; if (!f.run() || f.out.size() < (st + 1) * h) fatal("Bad picture in the exe");
    std::vector<u8> cur(st * h); for (int y = 0; y < h; y++) { const u8* s = &f.out[(st + 1) * y]; int ft = *s++; u8* d = &cur[st * y]; const u8* u = y ? d - st : 0; for (size_t x = 0; x < st; x++) { int a = x >= (size_t)ch ? d[x - ch] : 0, B = u ? u[x] : 0, c = u && x >= (size_t)ch ? u[x - ch] : 0, p = 0; if (ft == 1) p = a; if (ft == 2) p = B; if (ft == 3) p = (a + B) / 2; if (ft == 4) { int q = a + B - c, pa = abs(q - a), pb = abs(q - B), pc = abs(q - c); p = pa <= pb && pa <= pc ? a : pb <= pc ? B : c; } d[x] = (u8)(s[x] + p); } }
    px.resize((size_t)w * h * 4); for (size_t k = 0; k < (size_t)w * h; k++) { px[k * 4] = cur[k * ch]; px[k * 4 + 1] = cur[k * ch + 1]; px[k * 4 + 2] = cur[k * ch + 2]; px[k * 4 + 3] = ch == 4 ? cur[k * ch + 3] : 255; } return px;
}

// ---- mip chains
static std::vector<u8> halve(const std::vector<u8>& s, int w, int h, int ch) { std::vector<u8> d((size_t)(w / 2) * (h / 2) * ch); for (int y = 0; y < h / 2; y++) for (int x = 0; x < w / 2; x++) for (int c = 0; c < ch; c++) d[((size_t)y * (w / 2) + x) * ch + c] = (u8)((s[((size_t)y * 2 * w + x * 2) * ch + c] + s[((size_t)y * 2 * w + x * 2 + 1) * ch + c] + s[(((size_t)y * 2 + 1) * w + x * 2) * ch + c] + s[(((size_t)y * 2 + 1) * w + x * 2 + 1) * ch + c] + 2) / 4); return d; }

static const int THEMES = 10, TILE = 128, LAYERS = THEMES * 32;
struct SheetJob { const u8* p; size_t n; u8* out; };
static DWORD WINAPI sheetThread(LPVOID a) { SheetJob& j = *(SheetJob*)a; const int w = 1024, h = 512; std::vector<u8> p((size_t)w * h * 4); TileCoder::unpack(j.p, j.n, p.data(), w, h); for (int k = 0; k < 32; k++) for (int y = 0; y < TILE; y++) memcpy(j.out + ((size_t)k * TILE + y) * TILE * 4, &p[((size_t)(k / 8 * TILE + y) * w + k % 8 * TILE) * 4], TILE * 4); return 0; }
static std::vector<u8> loadTiles() { // every sheet unpacks on its own thread
    const size_t one = (size_t)32 * TILE * TILE * 4; std::vector<u8> all(one * THEMES); Blob b = resBlob("TILES"); SheetJob j[THEMES]; HANDLE th[THEMES]; size_t at = THEMES * 4;
    for (int t = 0; t < THEMES; t++) { u32 n; memcpy(&n, b.p + t * 4, 4); if (at + n > b.n) fatal("The tiles in the exe are damaged"); j[t].p = b.p + at; j[t].n = n; j[t].out = &all[one * t]; at += n; th[t] = CreateThread(0, 0, sheetThread, &j[t], 0, 0); if (!th[t]) sheetThread(&j[t]); }
    for (HANDLE h : th) if (h) { WaitForSingleObject(h, INFINITE); CloseHandle(h); } return all;
}

// ---- letters: Windows draws the three embedded fonts into one gray sheet
enum { F_BIG, F_HEAD, F_TEXT };
struct Glyph { float u0, v0, u1, v1, x, y, w, h, adv; };   // sizes in units of the font height
static Glyph g_gl[3][96]; static const int FW = 2048, FH = 1024;
static std::vector<u8> bakeFonts() {
    std::vector<u8> sheet((size_t)FW * FH, 0); static const char* FACE[3] = { "Crazy Meter", "Rocket Skate", "Net Lobby" }; int X = 6, Y = 6, rowH = 0; const int EM = 72; HDC dc = CreateCompatibleDC(0); MAT2 m = {}; m.eM11.value = m.eM22.value = 1;
    for (int f = 0; f < 3; f++) { char n[4] = { 'F', (char)('0' + f), 0 }; Blob b = resBlob(n); DWORD got = 0; AddFontMemResourceEx((void*)b.p, (DWORD)b.n, 0, &got); HFONT h = CreateFontA(-EM, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, FACE[f]); SelectObject(dc, h); char face[64] = ""; GetTextFaceA(dc, 64, face); if (_stricmp(face, FACE[f])) LOG("font %s came back as %s", FACE[f], face); TEXTMETRICA tm; GetTextMetricsA(dc, &tm);
        for (int c = 32; c < 127; c++) { GLYPHMETRICS g; DWORD sz = GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &g, 0, 0, &m); std::vector<u8> bm(sz == GDI_ERROR ? 0 : sz); if (!bm.empty()) GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &g, sz, bm.data(), &m); int w = bm.empty() ? 0 : g.gmBlackBoxX, hh = bm.empty() ? 0 : g.gmBlackBoxY, pitch = (w + 3) & ~3; if (X + w + 8 > FW) { X = 6; Y += rowH + 8; rowH = 0; } if (Y + hh + 8 > FH) fatal("The letter sheet is full");
            for (int y = 0; y < hh; y++) for (int x = 0; x < w; x++) sheet[(size_t)(Y + y) * FW + X + x] = (u8)tmin(255, bm[y * pitch + x] * 255 / 64);
            Glyph& q = g_gl[f][c - 32]; float e = 1.0f / EM; q.u0 = (X - 1.0f) / FW; q.v0 = (Y - 1.0f) / FH; q.u1 = (X + w + 1.0f) / FW; q.v1 = (Y + hh + 1.0f) / FH; q.x = (g.gmptGlyphOrigin.x - 1) * e; q.y = (EM * 0.80f - g.gmptGlyphOrigin.y - 1) * e; q.w = w ? (w + 2) * e : 0; q.h = (hh + 2) * e; q.adv = g.gmCellIncX * e; X += w + 8; rowH = tmax(rowH, hh); }
        DeleteObject(h); X = 6; Y += rowH + 8; rowH = 0; }
    DeleteDC(dc); return sheet;
}
