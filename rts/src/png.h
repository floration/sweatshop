// PNG reading (zlib inflate written out by hand) and a tiny uncompressed PNG writer for the test screenshots.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <vector>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

// pixels are stored as 0xAABBGGRR (R in the low byte), which is VK_FORMAT_R8G8B8A8_UNORM in memory
static inline u32 rgba(int r, int g, int b, int a = 255) { return (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)a << 24; }

struct Inflater {
  const u8* p; size_t n, pos = 0; u32 bitbuf = 0; int bitcnt = 0; bool err = false;
  int bits(int k) {
    while (bitcnt < k) { if (pos >= n) { err = true; return 0; } bitbuf |= (u32)p[pos++] << bitcnt; bitcnt += 8; }
    int v = (int)(bitbuf & ((1u << k) - 1)); bitbuf >>= k; bitcnt -= k; return v;
  }
  struct Huff { u16 count[16]; u16 sym[320]; };
  static void build(Huff& h, const u8* len, int n) {
    memset(h.count, 0, sizeof h.count);
    for (int i = 0; i < n; i++) h.count[len[i]]++;
    h.count[0] = 0;
    u16 offs[16]; offs[1] = 0;
    for (int i = 1; i < 15; i++) offs[i + 1] = offs[i] + h.count[i];
    for (int i = 0; i < n; i++) if (len[i]) h.sym[offs[len[i]]++] = (u16)i;
  }
  int decode(const Huff& h) {
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; l++) {
      code |= bits(1); int c = h.count[l];
      if (code - c < first) return h.sym[index + (code - first)];
      index += c; first += c; first <<= 1; code <<= 1;
      if (err) return -1;
    }
    err = true; return -1;
  }
};

static bool zinflate(const u8* src, size_t n, std::vector<u8>& out) {
  static const u16 LB[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static const u8 LE[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  static const u16 DB[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static const u8 DE[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
  Inflater z; z.p = src; z.n = n;
  if (n < 2) return false;
  z.pos = 2;
  int fin = 0;
  do {
    fin = z.bits(1); int type = z.bits(2);
    if (z.err) return false;
    if (type == 0) {
      z.bitbuf = 0; z.bitcnt = 0;
      if (z.pos + 4 > n) return false;
      u32 len = z.p[z.pos] | z.p[z.pos + 1] << 8; z.pos += 4;
      if (z.pos + len > n) return false;
      out.insert(out.end(), z.p + z.pos, z.p + z.pos + len); z.pos += len;
      continue;
    }
    Inflater::Huff lit, dist;
    if (type == 1) {
      u8 l[288];
      for (int i = 0; i < 144; i++) l[i] = 8;
      for (int i = 144; i < 256; i++) l[i] = 9;
      for (int i = 256; i < 280; i++) l[i] = 7;
      for (int i = 280; i < 288; i++) l[i] = 8;
      Inflater::build(lit, l, 288);
      u8 d[30]; for (int i = 0; i < 30; i++) d[i] = 5;
      Inflater::build(dist, d, 30);
    } else if (type == 2) {
      int hl = z.bits(5) + 257, hd = z.bits(5) + 1, hc = z.bits(4) + 4;
      static const u8 ord[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
      u8 cl[19] = {0};
      for (int i = 0; i < hc; i++) cl[ord[i]] = (u8)z.bits(3);
      Inflater::Huff ch; Inflater::build(ch, cl, 19);
      u8 lens[320] = {0}; int i = 0;
      while (i < hl + hd) {
        int s = z.decode(ch); if (s < 0 || z.err) return false;
        if (s < 16) lens[i++] = (u8)s;
        else {
          int rep, v = 0;
          if (s == 16) { if (!i) return false; v = lens[i - 1]; rep = 3 + z.bits(2); }
          else if (s == 17) rep = 3 + z.bits(3);
          else rep = 11 + z.bits(7);
          if (i + rep > hl + hd) return false;
          while (rep--) lens[i++] = (u8)v;
        }
      }
      Inflater::build(lit, lens, hl); Inflater::build(dist, lens + hl, hd);
    } else return false;
    for (;;) {
      int s = z.decode(lit); if (s < 0 || z.err) return false;
      if (s < 256) { out.push_back((u8)s); continue; }
      if (s == 256) break;
      s -= 257; if (s >= 29) return false;
      int len = LB[s] + z.bits(LE[s]);
      int ds = z.decode(dist); if (ds < 0 || ds >= 30) return false;
      size_t d = DB[ds] + z.bits(DE[ds]); if (d > out.size()) return false;
      size_t st = out.size() - d;
      for (int k = 0; k < len; k++) out.push_back(out[st + k]);
    }
  } while (!fin);
  return true;
}

static inline u32 be32(const u8* p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

// Decodes 8-bit RGB/RGBA/grey/palette PNGs (and 1/2/4-bit palette/grey), non-interlaced or Adam7.
static bool pngDecode(const u8* f, size_t fn, std::vector<u32>& px, int& w, int& h) {
  static const u8 SIG[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (fn < 33 || memcmp(f, SIG, 8)) return false;
  size_t p = 8; int bd = 0, ct = 0, il = 0; std::vector<u8> idat; u32 pal[256]; w = h = 0;
  for (int i = 0; i < 256; i++) pal[i] = 0xff000000u;
  bool trnsKey = false; int tk[3] = {0, 0, 0};
  while (p + 8 <= fn) {
    u32 len = be32(f + p); const u8* t = f + p + 4; const u8* d = f + p + 8;
    if (p + 12 + len > fn) break;
    if (!memcmp(t, "IHDR", 4)) { w = (int)be32(d); h = (int)be32(d + 4); bd = d[8]; ct = d[9]; il = d[12]; }
    else if (!memcmp(t, "PLTE", 4)) { int np = len / 3 > 256 ? 256 : len / 3; for (int i = 0; i < np; i++) pal[i] = rgba(d[i * 3], d[i * 3 + 1], d[i * 3 + 2]); }
    else if (!memcmp(t, "tRNS", 4)) {
      if (ct == 3) { for (u32 i = 0; i < len && i < 256; i++) pal[i] = (pal[i] & 0xffffff) | (u32)d[i] << 24; }
      else if (ct == 0 && len >= 2) { trnsKey = true; tk[0] = tk[1] = tk[2] = d[0] << 8 | d[1]; }
      else if (ct == 2 && len >= 6) { trnsKey = true; tk[0] = d[0] << 8 | d[1]; tk[1] = d[2] << 8 | d[3]; tk[2] = d[4] << 8 | d[5]; }
    }
    else if (!memcmp(t, "IDAT", 4)) idat.insert(idat.end(), d, d + len);
    else if (!memcmp(t, "IEND", 4)) break;
    p += 12 + len;
  }
  if (w <= 0 || h <= 0 || w > 16384 || h > 16384) return false;
  int ch = ct == 0 ? 1 : ct == 2 ? 3 : ct == 3 ? 1 : ct == 4 ? 2 : ct == 6 ? 4 : 0;
  if (!ch || !(bd == 1 || bd == 2 || bd == 4 || bd == 8 || bd == 16)) return false;
  std::vector<u8> raw;
  if (!zinflate(idat.data(), idat.size(), raw)) return false;
  int bpp = ch * bd / 8; if (bpp < 1) bpp = 1;
  px.assign((size_t)w * h, 0);
  size_t off = 0;
  auto unpack = [&](int pw, int ph, int X0, int Y0, int DX, int DY) -> bool {
    if (pw <= 0 || ph <= 0) return true;
    size_t stride = ((size_t)pw * ch * bd + 7) / 8;
    if (off + (stride + 1) * ph > raw.size()) return false;
    std::vector<u8> prev(stride, 0), cur(stride);
    for (int y = 0; y < ph; y++) {
      int ft = raw[off++]; memcpy(cur.data(), &raw[off], stride); off += stride;
      for (size_t i = 0; i < stride; i++) {
        int a = i >= (size_t)bpp ? cur[i - bpp] : 0, b = prev[i], c = i >= (size_t)bpp ? prev[i - bpp] : 0, v = cur[i];
        switch (ft) {
          case 1: v += a; break;
          case 2: v += b; break;
          case 3: v += (a + b) / 2; break;
          case 4: { int pp = a + b - c, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - c); v += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : c; break; }
        }
        cur[i] = (u8)v;
      }
      for (int x = 0; x < pw; x++) {
        auto sample = [&](int k) -> int {
          if (bd == 8) return cur[(size_t)x * ch + k];
          if (bd == 16) return cur[((size_t)x * ch + k) * 2];
          size_t bit = ((size_t)x * ch + k) * bd;
          return cur[bit / 8] >> (8 - bd - (int)(bit % 8)) & ((1 << bd) - 1);
        };
        auto s16 = [&](int k) -> int { if (bd == 16) return cur[((size_t)x * ch + k) * 2] << 8 | cur[((size_t)x * ch + k) * 2 + 1]; return sample(k); };
        u32 c;
        if (ct == 3) c = pal[sample(0) & 255];
        else {
          int sc = bd < 8 ? 255 / ((1 << bd) - 1) : 1;
          if (ct == 0) { int g = sample(0) * sc; c = rgba(g, g, g); if (trnsKey && s16(0) == tk[0]) c = 0; }
          else if (ct == 4) { int g = sample(0); c = rgba(g, g, g, sample(1)); }
          else if (ct == 2) { c = rgba(sample(0), sample(1), sample(2)); if (trnsKey && s16(0) == tk[0] && s16(1) == tk[1] && s16(2) == tk[2]) c = 0; }
          else c = rgba(sample(0), sample(1), sample(2), sample(3));
        }
        px[(size_t)(Y0 + y * DY) * w + X0 + x * DX] = c;
      }
      prev.swap(cur);
    }
    return true;
  };
  if (!il) return unpack(w, h, 0, 0, 1, 1);
  static const int X0[7] = {0, 4, 0, 2, 0, 1, 0}, Y0[7] = {0, 0, 4, 0, 2, 0, 1}, DX[7] = {8, 8, 4, 4, 2, 2, 1}, DY[7] = {8, 8, 8, 4, 4, 2, 2};
  for (int pass = 0; pass < 7; pass++) {
    int pw = w > X0[pass] ? (w - X0[pass] + DX[pass] - 1) / DX[pass] : 0;
    int ph = h > Y0[pass] ? (h - Y0[pass] + DY[pass] - 1) / DY[pass] : 0;
    if (!unpack(pw, ph, X0[pass], Y0[pass], DX[pass], DY[pass])) return false;
  }
  return true;
}

// Uncompressed (stored-block) PNG writer, only used by the --shots test mode.
static u32 crc32(const u8* d, size_t n, u32 c) {
  static u32 tab[256]; static bool init = false;
  if (!init) { for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; tab[i] = k; } init = true; }
  c = ~c; for (size_t i = 0; i < n; i++) c = tab[(c ^ d[i]) & 255] ^ (c >> 8); return ~c;
}
static void pngWrite(const char* path, const u32* px, int w, int h) {
  std::vector<u8> raw;
  for (int y = 0; y < h; y++) {
    raw.push_back(0);
    for (int x = 0; x < w; x++) { u32 c = px[y * w + x]; raw.push_back(c & 255); raw.push_back(c >> 8 & 255); raw.push_back(c >> 16 & 255); }
  }
  std::vector<u8> z; z.push_back(0x78); z.push_back(0x01);
  size_t i = 0;
  while (i < raw.size()) {
    size_t n = raw.size() - i; if (n > 65535) n = 65535;
    z.push_back(i + n == raw.size() ? 1 : 0);
    z.push_back(n & 255); z.push_back(n >> 8 & 255); z.push_back(~n & 255); z.push_back(~n >> 8 & 255);
    z.insert(z.end(), raw.begin() + i, raw.begin() + i + n); i += n;
  }
  u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
  u32 ad = b << 16 | a; z.push_back(ad >> 24); z.push_back(ad >> 16 & 255); z.push_back(ad >> 8 & 255); z.push_back(ad & 255);
  FILE* f = fopen(path, "wb"); if (!f) return;
  static const u8 SIG[8] = {137, 80, 78, 71, 13, 10, 26, 10}; fwrite(SIG, 1, 8, f);
  auto chunk = [&](const char* t, const u8* d, u32 n) {
    u8 hd[8] = {(u8)(n >> 24), (u8)(n >> 16), (u8)(n >> 8), (u8)n, (u8)t[0], (u8)t[1], (u8)t[2], (u8)t[3]};
    fwrite(hd, 1, 8, f); if (n) fwrite(d, 1, n, f);
    u32 c = crc32(hd + 4, 4, 0); c = crc32(d, n, c);
    u8 cb[4] = {(u8)(c >> 24), (u8)(c >> 16), (u8)(c >> 8), (u8)c}; fwrite(cb, 1, 4, f);
  };
  u8 ih[13] = {(u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0};
  chunk("IHDR", ih, 13); chunk("IDAT", z.data(), (u32)z.size()); chunk("IEND", 0, 0);
  fclose(f);
}
