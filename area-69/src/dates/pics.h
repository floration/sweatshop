// The pictures of the table: JPEGs in the exe, opened with GDI+, which every Windows has. "name_a" is the alpha of "name".
#pragma once
static bool loadPics() {
  struct In { UINT32 v; void* cb; BOOL a, b; } in = {1, 0, 0, 0}; struct Bits { UINT w, h; INT stride, fmt; void* p; UINT_PTR r; };
  HMODULE g = LoadLibraryA("gdiplus.dll"), s = LoadLibraryA("shlwapi.dll"); if (!g || !s) return false;
#define FN(r, n, ...) auto n = (r(WINAPI*)(__VA_ARGS__))(void*)GetProcAddress(g, #n); if (!n) return false;
  FN(int, GdiplusStartup, ULONG_PTR*, const In*, void*) FN(int, GdipCreateBitmapFromStream, IStream*, void**) FN(int, GdipGetImageWidth, void*, UINT*) FN(int, GdipGetImageHeight, void*, UINT*)
  FN(int, GdipBitmapLockBits, void*, const int*, UINT, INT, Bits*) FN(int, GdipBitmapUnlockBits, void*, Bits*) FN(int, GdipDisposeImage, void*)
#undef FN
  auto mem = (IStream*(WINAPI*)(const BYTE*, UINT))(void*)GetProcAddress(s, "SHCreateMemStream"); ULONG_PTR tok; if (!mem || GdiplusStartup(&tok, &in, 0)) return false;
  u32 N; const u8* d = resource(1, N); if (!d || N < 8 || memcmp(d, "A69J", 4)) return false; u32 cnt; memcpy(&cnt, d + 4, 4);
  for (u32 i = 0; i < cnt; i++) {
    const u8* e = d + 8 + 32 * i; char name[25] = {}; memcpy(name, e, 24); u32 at, len; memcpy(&at, e + 24, 4); memcpy(&len, e + 28, 4); if (at + len > N) return false;
    IStream* st = mem(d + at, len); void* b = 0; if (!st || GdipCreateBitmapFromStream(st, &b)) return false; UINT w = 0, h = 0; GdipGetImageWidth(b, &w); GdipGetImageHeight(b, &h); int r[4] = {0, 0, (int)w, (int)h}; Bits bd = {}; if (GdipBitmapLockBits(b, r, 1, 0x22009, &bd)) return false;
    Pic p; p.w = w; p.h = h; p.px.resize(w * h); for (UINT y = 0; y < h; y++) { const u32* q = (const u32*)((const u8*)bd.p + (ptrdiff_t)bd.stride * y); for (UINT x = 0; x < w; x++) p.px[y * w + x] = q[x] | 0xFF000000u; } GdipBitmapUnlockBits(b, &bd); GdipDisposeImage(b); st->Release();
    std::string n = name; size_t l = n.size(); if (l > 2 && !n.compare(l - 2, 2, "_a")) { Pic& c = ART[n.substr(0, l - 2)]; if (c.px.size() != p.px.size()) return false; for (size_t k = 0; k < c.px.size(); k++) { u32 a = p.px[k] >> 8 & 255; a = a < 6 ? 0 : a > 249 ? 255 : a; c.px[k] = (c.px[k] & 0xFFFFFF) | a << 24; } } else ART[n] = std::move(p);
  }
  return cnt > 0;
}
