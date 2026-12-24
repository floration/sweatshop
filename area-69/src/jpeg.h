// JPEGs, opened with GDI+, which every Windows has.
#pragma once
struct Jpeg {
  struct In { UINT32 v; void* cb; BOOL a, b; }; struct Bits { UINT w, h; INT stride, fmt; void* p; UINT_PTR r; };
  int(WINAPI* load)(IStream*, void**) = 0; int(WINAPI* width)(void*, UINT*) = 0; int(WINAPI* height)(void*, UINT*) = 0; int(WINAPI* lock)(void*, const int*, UINT, INT, Bits*) = 0; int(WINAPI* unlock)(void*, Bits*) = 0; int(WINAPI* dispose)(void*) = 0; IStream*(WINAPI* mem)(const BYTE*, UINT) = 0; bool ok = false;
  Jpeg() {
    HMODULE g = LoadLibraryA("gdiplus.dll"), s = LoadLibraryA("shlwapi.dll"); if (!g || !s) return; int(WINAPI* go)(ULONG_PTR*, const In*, void*) = 0;
    auto get = [&](auto& f, HMODULE m, const char* n) { f = (std::remove_reference_t<decltype(f)>)(void*)GetProcAddress(m, n); return f != 0; };
    if (!get(go, g, "GdiplusStartup") || !get(load, g, "GdipCreateBitmapFromStream") || !get(width, g, "GdipGetImageWidth") || !get(height, g, "GdipGetImageHeight") || !get(lock, g, "GdipBitmapLockBits") || !get(unlock, g, "GdipBitmapUnlockBits") || !get(dispose, g, "GdipDisposeImage") || !get(mem, s, "SHCreateMemStream")) return;
    In in = {1, 0, 0, 0}; ULONG_PTR tok; ok = !go(&tok, &in, 0);
  }
  bool open(const u8* d, u32 len, Pic& p) {      // every pixel comes out opaque
    if (!ok) return false; IStream* st = mem(d, len); void* b = 0; if (!st) return false; if (load(st, &b)) { st->Release(); return false; } UINT w = 0, h = 0; width(b, &w); height(b, &h); int r[4] = {0, 0, (int)w, (int)h}; Bits bd = {}; bool good = !lock(b, r, 1, 0x22009, &bd);
    if (good) { p.w = w; p.h = h; p.px.resize(w * h); for (UINT y = 0; y < h; y++) { const u32* q = (const u32*)((const u8*)bd.p + (ptrdiff_t)bd.stride * y); for (UINT x = 0; x < w; x++) p.px[y * w + x] = q[x] | 0xFF000000u; } unlock(b, &bd); } dispose(b); st->Release(); return good;
  }
};
static Jpeg& jpeg() { static Jpeg j; return j; }
