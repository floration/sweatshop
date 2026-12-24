// The 960 x 540 picture everything is painted on, the art it is painted with, and the font. Alpha = how much a pixel glows.
#pragma once
typedef uint32_t u32; typedef uint8_t u8;
static const int WW = 960, HH = 540;
static u32 PX[WW * HH];
struct Pic { int w = 0, h = 0; std::vector<u32> px; };      // 0xAARRGGBB, straight alpha
static std::map<std::string, Pic> ART;
static const Pic& art(const std::string& n) { auto i = ART.find(n); if (i == ART.end()) { static Pic none; return none; } return i->second; }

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
static bool loadArt() {
  u32 N; const u8* d = resource(1, N); if (!d || memcmp(d, "A69A", 4)) return false; u32 cnt; memcpy(&cnt, d + 4, 4); u32 lens = 0;
  for (u32 i = 0; i < cnt; i++) {
    const u8* e = d + 8 + 40 * i; char name[25] = {}; memcpy(name, e, 24); unsigned short w, h; memcpy(&w, e + 24, 2); memcpy(&h, e + 26, 2); u32 kind, at, raw; memcpy(&kind, e + 28, 4); memcpy(&at, e + 32, 4); memcpy(&raw, e + 36, 4);
    u32 end = N; if (i + 1 < cnt) memcpy(&end, e + 40 + 32, 4);
    std::vector<u8> o; o.reserve(raw); Inflate z(d + at, end - at, o); z.run(); if (z.bad || o.size() != raw) return false; lens += raw;
    Pic p; p.w = w; p.h = h; p.px.resize(w * h);
    if (kind == 1) { const u8* pal = o.data(); const u8* ix = pal + 768; for (int k = 0; k < w * h; k++) { const u8* c = pal + ix[k] * 3; p.px[k] = ix[k] ? 0xFF000000u | c[0] << 16 | c[1] << 8 | c[2] : 0; } }
    else { int S = w * h; for (int y = 0; y < h; y++) { u8 v[4] = {}; for (int x = 0; x < w; x++) { for (int c = 0; c < 4; c++) v[c] = (u8)(v[c] + o[c * S + y * w + x]); p.px[y * w + x] = (u32)v[3] << 24 | v[0] << 16 | v[1] << 8 | v[2]; } } }
    ART[name] = std::move(p);
  }
  return cnt > 0;
}

// ---------------------------------------------------------------- painting
struct Clip { int x0, y0, x1, y1; };
static Clip CL = {0, 0, WW, HH};
static void clipTo(const Box& b, int in = 0) { CL = {b.x + in, b.y + in, b.x + b.w - in, b.y + b.h - in}; }
static void noClip() { CL = {0, 0, WW, HH}; }
static inline u32 mixc(u32 a, u32 b, int t) { u32 rb = ((a & 0xFF00FF) * (256 - t) + (b & 0xFF00FF) * t) >> 8 & 0xFF00FF, g = ((a & 0xFF00) * (256 - t) + (b & 0xFF00) * t) >> 8 & 0xFF00; return rb | g; }
static inline void dot(int x, int y, u32 c, int a = 256, int glow = 0) { if (x < CL.x0 || y < CL.y0 || x >= CL.x1 || y >= CL.y1) return; u32& p = PX[y * WW + x]; int g = (int)(p >> 24); g += (glow - g) * a >> 8; p = mixc(p, c, a) | (u32)g << 24; }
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

// ---------------------------------------------------------------- Determination at 12 px
struct Font { bool ok = false; int top = 3, adv[95]; u32 rows[95][20]; } FT;
static void loadFont() {
  u32 N; const u8* d = resource(2, N); if (!d) return; DWORD nf = 0; if (!AddFontMemResourceEx((void*)d, N, 0, &nf)) return;
  auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; wchar_t face[64] = {};
  for (u32 i = 0; i < b16(4); i++) { size_t r = 12 + 16 * i; if (memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 so = b16(t + 4); for (u32 k = 0; k < b16(t + 2); k++) { size_t e = t + 6 + 12 * k; if (b16(e + 6) != 1) continue; size_t s = t + so + b16(e + 10); u32 ln = b16(e + 8); if (s + ln > N) continue; bool wide = b16(e) != 1; if (!wide && face[0]) continue; int m = 0; for (u32 q = 0; q < ln && m < 63; q += wide ? 2 : 1) face[m++] = (wchar_t)(wide ? b16(s + q) : d[s + q]); face[m] = 0; } }
  HFONT f = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 32; bi.bmiHeader.biHeight = -32; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
  HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0); wchar_t got[64] = {}; GetTextFaceW(dc, 64, got); FT.ok = !_wcsicmp(got, face);
  for (int c = 0; c < 95; c++) {
    memset(bits, 0, 32 * 32 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0, top = 99;
    for (int y = 0; y < 20; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (((u32*)bits)[y * 32 + x] & 0xFFFFFF) { m |= 1u << x; right = std::max(right, x + 1); top = std::min(top, y); } FT.rows[c][y] = m; }
    FT.adv[c] = right ? std::max((int)sz.cx, right + 1) : (int)sz.cx; if (c == 'H' - 32) FT.top = top;
  }
  SelectObject(dc, of); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}
static const int LH = 13;
static int textW(const char* s, int k = 1) { int w = 0; for (; *s; s++) if (*s >= 32 && *s < 127) w += FT.adv[*s - 32]; return w * k; }
static int text(int x, int y, const char* s, u32 c, int glow = 0, int k = 1, int a = 256) {      // y = top of the capitals
  for (; *s; s++) { int g = *s - 32; if (g < 0 || g > 94) continue; for (int r = 0; r < 20; r++) for (u32 m = FT.rows[g][r], i = 0; m; m >>= 1, i++) if (m & 1) { if (k == 1) dot(x + i, y + r - FT.top, c, a, glow); else rect(x + i * k, y + (r - FT.top) * k, k, k, c, a, glow); } x += FT.adv[g] * k; }
  return x;
}
static void textC(int cx, int y, const char* s, u32 c, int glow = 0, int k = 1, int a = 256) { text(cx - (textW(s, k) - k) / 2, y, s, c, glow, k, a); }
static std::vector<std::string> wrap(const std::string& s, int w) {
  std::vector<std::string> o; std::string ln; size_t i = 0;
  while (i <= s.size()) { size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size(); std::string wd = s.substr(i, j - i), t = ln.empty() ? wd : ln + " " + wd; if (!ln.empty() && textW(t.c_str()) > w) { o.push_back(ln); ln = wd; } else ln = t; i = j + 1; }
  o.push_back(ln); return o;
}
