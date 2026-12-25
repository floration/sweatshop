// The picture everything is painted on, the art it is painted with, and the font. Alpha = how much a pixel glows.
// 960 x 540 with letters twice as fine; the dates define A69_BIG and paint 1920 x 1080 with letters of the same size.
#pragma once
typedef uint32_t u32; typedef uint8_t u8;
#ifdef A69_BIG
static const int WW = 1920, HH = 1080, TS = 1;
#else
static const int WW = 960, HH = 540, TS = 2;      // TS = pixels of the letter layer per pixel
#endif
static u32 PX[WW * HH];
struct Pic { int w = 0, h = 0; std::vector<u32> px; };      // 0xAARRGGBB, straight alpha
static std::map<std::string, Pic> ART;

// ---------------------------------------------------------------- unpacking
struct Inflate {      // plain RFC 1951 behind a zlib header
  const u8* p; const u8* e; u32 b = 0; int n = 0; std::vector<u8>& o; bool bad = false;
  Inflate(const u8* s, size_t l, std::vector<u8>& out) : p(s + 2), e(s + l), o(out) {}
  int bits(int k) { while (n < k) { b |= (u32)(p < e ? *p++ : 0) << n; n += 8; } int v = b & ((1u << k) - 1); b >>= k; n -= k; return v; }
  struct Huff { short cnt[16], sym[288]; };
  static void make(Huff& h, const u8* len, int n) { memset(h.cnt, 0, sizeof h.cnt); for (int i = 0; i < n; i++) h.cnt[len[i]]++; h.cnt[0] = 0; short of[16]; of[1] = 0; for (int i = 1; i < 15; i++) of[i + 1] = of[i] + h.cnt[i]; for (int i = 0; i < n; i++) if (len[i]) h.sym[of[len[i]]++] = (short)i; }
  int sym(const Huff& h) { int code = 0, first = 0, idx = 0; for (int l = 1; l < 16; l++) { code |= bits(1); int c = h.cnt[l]; if (code - c < first) return h.sym[idx + (code - first)]; idx += c; first += c; first <<= 1; code <<= 1; } bad = true; return 256; }
  void run() {
    static const short LB[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}, LE[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const short DB[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}, DE[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    int last;
    do {
      last = bits(1); int t = bits(2);
      if (t == 0) { b = 0; n = 0; int l = p[0] | p[1] << 8; p += 4; if (p + l > e) { bad = true; return; } o.insert(o.end(), p, p + l); p += l; continue; }
      if (t == 3) { bad = true; return; }
      Huff L, D; u8 len[320];
      if (t == 1) { int i = 0; for (; i < 144; i++) len[i] = 8; for (; i < 256; i++) len[i] = 9; for (; i < 280; i++) len[i] = 7; for (; i < 288; i++) len[i] = 8; make(L, len, 288); for (i = 0; i < 30; i++) len[i] = 5; make(D, len, 30); }
      else {
        static const u8 ord[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15}; int nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4; memset(len, 0, sizeof len); for (int i = 0; i < nc; i++) len[ord[i]] = (u8)bits(3); make(L, len, 19);
        int i = 0; u8 out[320] = {}; while (i < nl + nd && !bad) { int s = sym(L); if (s < 16) out[i++] = (u8)s; else { int v = 0, r; if (s == 16) { v = i ? out[i - 1] : 0; r = 3 + bits(2); } else if (s == 17) r = 3 + bits(3); else r = 11 + bits(7); while (r-- && i < 320) out[i++] = (u8)v; } }
        make(L, out, nl); make(D, out + nl, nd);
      }
      while (!bad) { int s = sym(L); if (s < 256) o.push_back((u8)s); else if (s == 256) break; else { s -= 257; if (s > 28) { bad = true; break; } int l = LB[s] + bits(LE[s]), d = sym(D); if (d > 29) { bad = true; break; } int dist = DB[d] + bits(DE[d]); if ((size_t)dist > o.size()) { bad = true; break; } while (l--) o.push_back(o[o.size() - dist]); } }
    } while (!last && !bad);
  }
};
static const u8* resource(int id, u32& size) { HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10)); if (!r) { size = 0; return 0; } size = SizeofResource(0, r); return (const u8*)LockResource(LoadResource(0, r)); }
// The big pictures stay packed until somebody looks at them: with 48 beings in six moods that would be a lot of memory at once.
#include "jpeg.h"
struct Packed { const u8* d; u32 len, raw; int w, h, kind; }; static std::map<std::string, Packed> PACKED;
static bool unpack(const Packed& k, Pic& p) {
  if (k.kind == 2) {      // a JPEG and, unless it fills its frame, one bit a pixel for what is there
    u32 jl; memcpy(&jl, k.d, 4); if (jl + 4 > k.len || !jpeg().open(k.d + 4, jl, p) || p.w != k.w || p.h != k.h) return false; if (!k.raw) return true;
    std::vector<u8> o; o.reserve(k.raw); Inflate z(k.d + 4 + jl, k.len - 4 - jl, o); z.run(); if (z.bad || o.size() != k.raw) return false; const int row = (k.w + 7) / 8; for (int y = 0; y < k.h; y++) for (int x = 0; x < k.w; x++) if (!(o[y * row + (x >> 3)] >> (7 - (x & 7)) & 1)) p.px[y * k.w + x] = 0; return true;
  }
  std::vector<u8> o; o.reserve(k.raw); Inflate z(k.d, k.len, o); z.run(); if (z.bad || o.size() != k.raw) return false; const int S = k.w * k.h; if ((int)k.raw != S * 4) return false; p.w = k.w; p.h = k.h; p.px.resize(S);
  for (int y = 0; y < k.h; y++) { u8 v[4] = {}; for (int x = 0; x < k.w; x++) { for (int c = 0; c < 4; c++) v[c] = (u8)(v[c] + o[c * S + y * k.w + x]); p.px[y * k.w + x] = (u32)v[3] << 24 | v[0] << 16 | v[1] << 8 | v[2]; } } return true;
}
static const Pic& art(const std::string& n) {
  static Pic none; auto i = ART.find(n); if (i != ART.end()) return i->second; auto k = PACKED.find(n); if (k == PACKED.end()) return none; Pic p; if (!unpack(k->second, p)) p = Pic(); return ART[n] = std::move(p);
}
static bool loadArt() {
  u32 N; const u8* d = resource(1, N); if (!d || memcmp(d, "A69A", 4)) return false; u32 cnt; memcpy(&cnt, d + 4, 4);
  for (u32 i = 0; i < cnt; i++) {
    const u8* e = d + 8 + 40 * i; char name[25] = {}; memcpy(name, e, 24); unsigned short w, h; memcpy(&w, e + 24, 2); memcpy(&h, e + 26, 2); u32 kind, at, raw; memcpy(&kind, e + 28, 4); memcpy(&at, e + 32, 4); memcpy(&raw, e + 36, 4);
    u32 end = N; if (i + 1 < cnt) memcpy(&end, e + 40 + 32, 4); if (at > end || end > N) return false; PACKED[name] = {d + at, end - at, raw, w, h, (int)kind};
  }
  return cnt > 0 && art("skin").w == WW;
}

// ---------------------------------------------------------------- painting
struct Clip { int x0, y0, x1, y1; };
static Clip CL = {0, 0, WW, HH};
static void clipTo(const Box& b, int in = 0) { CL = {b.x + in, b.y + in, b.x + b.w - in, b.y + b.h - in}; }
static void noClip() { CL = {0, 0, WW, HH}; }
static inline u32 mixc(u32 a, u32 b, int t) { u32 rb = ((a & 0xFF00FF) * (256 - t) + (b & 0xFF00FF) * t) >> 8 & 0xFF00FF, g = ((a & 0xFF00) * (256 - t) + (b & 0xFF00) * t) >> 8 & 0xFF00; return rb | g; }
// Letters live on a layer of TS times the resolution (color already multiplied by alpha). Whatever is painted later covers them.
static u32 TXT[WW * TS * HH * TS]; static u8 TROW[HH];
static inline u32 fadeT(u32 t, u32 k) { return ((t & 0xFF00FF) * k >> 8 & 0xFF00FF) | ((t >> 8 & 0xFF00FF) * k & 0xFF00FF00); }
static void clearText() { for (int y = 0; y < HH; y++) if (TROW[y]) { memset(TXT + y * WW * TS * TS, 0, WW * TS * TS * sizeof(u32)); TROW[y] = 0; } }
static inline void cover(int x, int y, int a) { if (TS == 1) { u32& o = TXT[y * WW + x]; if (o) o = fadeT(o, 256 - a); return; } u32* t = TXT + y * WW * 4 + x * 2; u32* b = t + WW * 2; if (t[0] | t[1] | b[0] | b[1]) { t[0] = fadeT(t[0], 256 - a); t[1] = fadeT(t[1], 256 - a); b[0] = fadeT(b[0], 256 - a); b[1] = fadeT(b[1], 256 - a); } }
static inline void dot(int x, int y, u32 c, int a = 256, int glow = 0) { if (x < CL.x0 || y < CL.y0 || x >= CL.x1 || y >= CL.y1) return; if (TROW[y]) cover(x, y, a); u32& p = PX[y * WW + x]; int g = (int)(p >> 24); g += (glow - g) * a >> 8; p = mixc(p, c, a) | (u32)g << 24; }
static void rect(int x, int y, int w, int h, u32 c, int a = 256, int glow = 0) { for (int j = std::max(y, CL.y0); j < std::min(y + h, CL.y1); j++) for (int i = std::max(x, CL.x0); i < std::min(x + w, CL.x1); i++) dot(i, j, c, a, glow); }
static void frame(int x, int y, int w, int h, u32 c, int a = 256, int glow = 0) { rect(x + 1, y, w - 2, 1, c, a, glow); rect(x + 1, y + h - 1, w - 2, 1, c, a, glow); rect(x, y + 1, 1, h - 2, c, a, glow); rect(x + w - 1, y + 1, 1, h - 2, c, a, glow); }
static void line(float x0, float y0, float x1, float y1, u32 c, int a = 256, int glow = 0) { int n = (int)std::max(fabsf(x1 - x0), fabsf(y1 - y0)) + 1; for (int i = 0; i <= n; i++) dot((int)floorf(x0 + (x1 - x0) * i / n + .5f), (int)floorf(y0 + (y1 - y0) * i / n + .5f), c, a, glow); }
static void blit(const Pic& s, int x, int y, int sx = 0, int sy = 0, int w = -1, int h = -1, int bright = 256) {
  if (w < 0) { w = s.w; h = s.h; }
  for (int j = 0; j < h; j++) { int Y = y + j; if (Y < CL.y0 || Y >= CL.y1 || sy + j >= s.h) continue; for (int i = 0; i < w; i++) { int X = x + i; if (X < CL.x0 || X >= CL.x1 || sx + i >= s.w) continue; u32 c = s.px[(sy + j) * s.w + sx + i]; int a = c >> 24; if (!a) continue; if (bright != 256) c = mixc(0, c & 0xFFFFFF, std::min(bright, 256)); dot(X, Y, c & 0xFFFFFF, a + (a >> 7)); } }
}
// a shrunken copy, box filtered; part of the source from (sx, sy), size sw x sh, to w x h
static Pic shrink(const Pic& s, int sx, int sy, int sw, int sh, int w, int h) {
  Pic o; o.w = w; o.h = h; o.px.resize(w * h);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    int x0 = sx + x * sw / w, x1 = std::max(x0 + 1, sx + (x + 1) * sw / w), y0 = sy + y * sh / h, y1 = std::max(y0 + 1, sy + (y + 1) * sh / h); u32 r = 0, g = 0, b = 0, a = 0, n = 0;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { n++; if (i < 0 || j < 0 || i >= s.w || j >= s.h) continue; u32 c = s.px[j * s.w + i], k = c >> 24; a += k; r += (c >> 16 & 255) * k; g += (c >> 8 & 255) * k; b += (c & 255) * k; }
    o.px[y * w + x] = a ? (a / n) << 24 | (r / a) << 16 | (g / a) << 8 | (b / a) : 0;
  }
  return o;
}

// ---------------------------------------------------------------- letters, on the text layer
// Two faces: 256 Bytes with smooth edges for titles, cards and what is printed on the metal, and a TV font for everything on a display.
// The TV font is made of dots 1/32 em wide and 3/32 tall, so it is drawn at 32 pixels and whole multiples, dot for dot.
struct Glyph { int w = 0, h = 0, ox = 0, oy = 0, adv = 0; std::vector<u8> a; int pad = 0; std::vector<u8> halo; };      // halo: the letter blurred, pad pixels bigger on every side
#ifdef A69_BIG
static const int EM = 23;
#else
static const int EM = 26;
#endif
// of size 1, in pixels of the text layer: capitals are 10 canvas pixels tall, small letters 7
#ifdef A69_BIG
static const int NPREV = 24; enum { BYTES, TV, HEAD, NUMS, PREV, NFACE = PREV + NPREV, LENDER = PREV };      // the dates can have other fonts for titles and numbers, and try fonts on (src/dates/dev.h). PREV is always 256 Bytes
#else
enum { BYTES, TV, NFACE, LENDER = BYTES };
#endif
static struct Face {      // sizes 1 to 4. base: from the top of the capitals to the font's zero line; digit: from there to the middle of a number, twice
  bool ok = false; int lent = 0, base[4], digit[4]; Glyph g[4][95]; Face() { for (int k = 0; k < 4; k++) digit[k] = base[k] = EM * (k + 1) * 19 / 26; }
} FT[NFACE];
static int TYPE = BYTES;      // the face text() writes in
struct In { int was; In(int t) : was(TYPE) { TYPE = t; } ~In() { TYPE = was; } };      // for as long as this lives
static const int SCAN_DIM = 212;      // TV letters on the dark rows of a display, of 256
static const float HALO_NEAR = .42f, HALO_FAR = .60f;      // phosphor glow of TV letters: a tight one and a wide one
static void makeHalo(Glyph& g, int k) {
  const int P = g.pad = 9 + 3 * k, W = g.w + 2 * P, H = g.h + 2 * P; std::vector<float> sum(W * H), a(W * H), b(W * H);
  for (int pass = 0; pass < 2; pass++) {
    const float s = (pass ? 3.4f : 1.2f) * (1 + .35f * k), gain = pass ? HALO_FAR : HALO_NEAR; std::vector<float> f(P + 1); float t = 0; for (int i = 0; i <= P; i++) { f[i] = expf(-i * i / (2 * s * s)); t += i ? 2 * f[i] : f[i]; } for (auto& v : f) v /= t;
    std::fill(a.begin(), a.end(), 0.f); for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) a[(y + P) * W + x + P] = g.a[y * g.w + x];
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = 0; for (int i = -P; i <= P; i++) if (x + i >= 0 && x + i < W) v += a[y * W + x + i] * f[abs(i)]; b[y * W + x] = v; }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = 0; for (int i = -P; i <= P; i++) if (y + i >= 0 && y + i < H) v += b[(y + i) * W + x] * f[abs(i)]; sum[y * W + x] += v * gain; }
  }
  g.halo.resize(W * H); for (int i = 0; i < W * H; i++) g.halo[i] = (u8)std::min(255.f, sum[i] + .5f);
}
// a font file in memory for as long as this lives, and the family name Windows wants for it
struct Loaded {
  HANDLE h = 0; wchar_t face[64] = {}; bool bold = false, slant = false;
  Loaded(std::vector<u8>& own) {
    u8* d = own.data(); const u32 N = (u32)own.size(); auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); };
    for (u32 i = 0; i < b16(4); i++) { size_t r = 12 + 16 * i; if (r + 16 > N) break; if (!memcmp(d + r, "head", 4)) { u32 st = b16(b32(r + 8) + 44); bold = st & 1; slant = st >> 1 & 1; } if (memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 so = b16(t + 4); for (u32 k = 0; k < b16(t + 2); k++) { size_t e = t + 6 + 12 * k; if (b16(e + 6) != 1) continue; size_t s = t + so + b16(e + 10); u32 ln = b16(e + 8); if (s + ln > N) continue; bool wide = b16(e) != 1; u32 most = wide ? 48 : 24; if (ln > most) { ln = most; d[e + 8] = 0; d[e + 9] = (u8)ln; } if (!wide && face[0]) continue; int m = 0; for (u32 q = 0; q < ln && m < 63; q += wide ? 2 : 1) face[m++] = (wchar_t)(wide ? b16(s + q) : d[s + q]); face[m] = 0; } }      // Windows wants family names under 32 letters, so a longer one is cut short
    DWORD nf = 0; h = AddFontMemResourceEx(d, N, 0, &nf);
  }
  ~Loaded() { if (h) RemoveFontMemResourceEx(h); }
  HFONT make(int em, bool style) const { return CreateFontW(-em, 0, 0, 0, style && bold ? FW_BOLD : FW_NORMAL, style && slant, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); }
};
static const MAT2 STRAIGHT = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
// how tall the capitals of a font are and how much room its text takes, in ems: fonts are brought to the size of the first one with this
struct Measure { float cap = 0, wide = 0; }; static Measure REF;
static void measureHere(HDC dc, int em, Measure& m, bool caps = false) { GLYPHMETRICS g = {}; if (GetGlyphOutlineW(dc, 'H', GGO_METRICS, &g, 0, 0, &STRAIGHT) != GDI_ERROR) m.cap = (float)g.gmptGlyphOrigin.y / em; int w = 0; for (const char* s = "The quick brown fox says: small talk, 2 rounds left. Any card."; *s; s++) if (GetGlyphOutlineW(dc, caps && *s >= 'a' && *s <= 'z' ? *s - 32 : *s, GGO_METRICS, &g, 0, 0, &STRAIGHT) != GDI_ERROR) w += g.gmCellIncX; m.wide = (float)w / em; }
static void measureFace(std::vector<u8> own, Measure& m) { Loaded l(own); if (!l.h) return; HDC dc = CreateCompatibleDC(0); HFONT f = l.make(256, true); HGDIOBJ of = SelectObject(dc, f); measureHere(dc, 256, m); SelectObject(dc, of); DeleteObject(f); DeleteDC(dc); }
// pct 0: exactly em pixels. Otherwise em is what the font of REF would have, and this one gets as close to that size as its shape allows, times pct
static bool makeFace(Face& F, std::vector<u8> own, int em, int sizes, bool glow, int pct = 0, bool caps = false, bool byHeight = false) {      // caps: small letters look like capitals. byHeight: as tall as the font of REF, however wide that gets
  Loaded l(own); if (!l.h) return false; HDC dc = CreateCompatibleDC(0); F.ok = true; float e = (float)em; Measure me;
  if (pct) { HFONT f = l.make(256, true); HGDIOBJ of = SelectObject(dc, f); measureHere(dc, 256, me, caps); SelectObject(dc, of); DeleteObject(f); if (me.cap > 0 && me.wide > 0) { const float tall = REF.cap / me.cap; e *= byHeight ? tall : std::max(tall * .64f, std::min(tall * 1.12f, REF.wide / me.wide)); } e *= pct / 100.f; }
  for (int k = 0; k < sizes; k++) {
    HFONT f = l.make((int)(e * (k + 1) + .5f), pct != 0); HGDIOBJ of = SelectObject(dc, f); wchar_t got[64] = {}; GetTextFaceW(dc, 64, got); if (_wcsicmp(got, l.face)) F.ok = false;
    if (pct) F.base[k] = (int)((F.base[k] + me.cap * e * (k + 1)) / 2 + .5f);      // bigger or smaller letters stay centered on the same line
    for (int c = 0; c < 95; c++) {
      Glyph& g = F.g[k][c]; GLYPHMETRICS m = {}; const wchar_t w = (wchar_t)(c + 32); WORD id = 0; DWORD n = GDI_ERROR; const bool has = !pct || (GetGlyphIndicesW(dc, &w, 1, &id, GGI_MARK_NONEXISTING_GLYPHS) == 1 && id != 0xFFFF); if (has) n = GetGlyphOutlineW(dc, w, GGO_GRAY8_BITMAP | GGO_UNHINTED, &m, 0, 0, &STRAIGHT);
      if (pct && c && (!has || n == GDI_ERROR || !n)) { g = FT[LENDER].g[k][c]; F.lent++; continue; }      // a sign this font does not have
      if (n == GDI_ERROR) { F.ok = false; continue; } g.adv = m.gmCellIncX; if (!n || !c) continue;
      std::vector<u8> b(n); GetGlyphOutlineW(dc, w, GGO_GRAY8_BITMAP | GGO_UNHINTED, &m, n, b.data(), &STRAIGHT); g.w = m.gmBlackBoxX; g.h = m.gmBlackBoxY; g.ox = m.gmptGlyphOrigin.x; g.oy = m.gmptGlyphOrigin.y; g.a.resize(g.w * g.h); int row = (g.w + 3) & ~3;
      for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) if ((size_t)(y * row + x) < b.size()) g.a[y * g.w + x] = (u8)(255 * powf(std::min<int>(b[y * row + x], 64) / 64.f, .8f) + .5f);
      if (glow) makeHalo(g, k);
    }
    if (caps) for (int c = 'a'; c <= 'z'; c++) F.g[k][c - 32] = F.g[k][c - 64];
    if (pct) { const Glyph& z = F.g[k]['0' - 32]; F.digit[k] = 2 * z.oy - z.h; }
    SelectObject(dc, of); DeleteObject(f);
  }
  DeleteDC(dc); return F.ok;
}
static void loadFont(int which = BYTES) {
  u32 N; const u8* res = resource(2 + which, N); if (!res) return; std::vector<u8> own; if (res[0] == 0x78) { Inflate z(res, N, own); z.run(); if (z.bad) return; } else own.assign(res, res + N); makeFace(FT[which], own, which == TV ? 32 : EM, 4, which == TV);
}
static const int LH = 14;
static int textW(const char* s, int k = 1) { int w = 0; k = std::max(1, std::min(k, 4)); for (; *s; s++) if (*s >= 32 && *s < 127) w += FT[TYPE].g[k - 1][*s - 32].adv; return (w + TS - 1) / TS; }
static int text(int x, int y, const char* s, u32 c, int glow = 0, int k = 1, int a = 256) {      // y = top of the capitals
  k = std::max(1, std::min(k, 4)); int X = x * TS, base = y * TS + (TYPE == TV ? 27 * k : FT[TYPE].base[k - 1]);      // the TV font stands 6 dots above its own zero line
  u32 cr = c >> 16 & 255, cg = c >> 8 & 255, cb = c & 255; if (TYPE == TV) { u32 m = std::max(1u, std::max(cr, std::max(cg, cb))), to = std::min(255u, m * 21 / 16); cr = cr * to / m; cg = cg * to / m; cb = cb * to / m; }      // its strokes are hair thin, so they burn a bit brighter, in the same hue
  for (; *s; s++) {
    if (*s < 32 || *s > 126) continue; const Glyph& g = FT[TYPE].g[k - 1][*s - 32];
    if (!g.halo.empty()) {      // light only: it is added to what is there and covers nothing
      const int P = g.pad, W = g.w + 2 * P, H = g.h + 2 * P, x0 = X + g.ox - P, y0 = base - g.oy - P, i0 = std::max(0, CL.x0 * TS - x0), i1 = std::min(W, CL.x1 * TS - x0);
      for (int j = std::max(0, CL.y0 * TS - y0); j < std::min(H, CL.y1 * TS - y0); j++) { int py = y0 + j; TROW[py / TS] = 1; u32 dim = (py / TS & 1 ? SCAN_DIM : 256) * a >> 8; const u8* h = &g.halo[j * W]; u32* t = TXT + py * WW * TS + x0;
        for (int i = i0; i < i1; i++) { u32 v = h[i] * dim >> 8; if (!v) continue; u32 o = t[i], r = (o >> 16 & 255) + (cr * v >> 8), q = (o >> 8 & 255) + (cg * v >> 8), b = (o & 255) + (cb * v >> 8); t[i] = (o & 0xFF000000) | std::min(r, 255u) << 16 | std::min(q, 255u) << 8 | std::min(b, 255u); } }
    }
    for (int j = 0; j < g.h; j++) { int py = base - g.oy + j; if (py < CL.y0 * TS || py >= CL.y1 * TS) continue; TROW[py / TS] = 1; const u32 lit = TYPE == TV && (py / TS & 1) ? SCAN_DIM : 256;      // the dark rows of scan()
      for (int i = 0; i < g.w; i++) { int px = X + g.ox + i; if (px < CL.x0 * TS || px >= CL.x1 * TS) continue; u32 v = g.a[j * g.w + i]; if (!v) continue; v = (v + (v >> 7)) * a >> 8; u32& t = TXT[py * WW * TS + px]; t = fadeT(t, 256 - v) + ((v * 255 >> 8) << 24 | (cr * v * lit >> 16) << 16 | (cg * v * lit >> 16) << 8 | cb * v * lit >> 16);
        u32& p = PX[(py / TS) * WW + px / TS]; u32 gl = glow * v >> 8; if (gl > p >> 24) p = (p & 0xFFFFFF) | gl << 24; } }
    X += g.adv;
  }
  return (X + TS - 1) / TS;
}
static void textC(int cx, int y, const char* s, u32 c, int glow = 0, int k = 1, int a = 256) { text(cx - (textW(s, k) - k) / 2, y, s, c, glow, k, a); }
// a label on metal: cut in with a dark edge, so the shine behind it does not get in the way
static void plaque(int cx, int y, const char* s, u32 c, int glow = 0) { int was = TYPE; TYPE = BYTES; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) textC(cx + i, y + j, s, 0x08080C, 0, 1, 170); textC(cx, y, s, c, glow); TYPE = was; }
static std::vector<std::string> wrap(const std::string& s, int w) {
  std::vector<std::string> o; std::string ln; size_t i = 0;
  while (i <= s.size()) { size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size(); std::string wd = s.substr(i, j - i), t = ln.empty() ? wd : ln + " " + wd; if (!ln.empty() && textW(t.c_str()) > w) { o.push_back(ln); ln = wd; } else ln = t; i = j + 1; }
  o.push_back(ln); return o;
}
