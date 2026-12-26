// pack.h - reads data\pack.bin (made by tools\export.py, sits inside the exe): models, the island, pictures.
#pragma once
#include "base.h"
#include <windows.h>
#include <wincodec.h>

struct Vtx { float x, y, z; i8 n[4]; float u, v; u8 c[4], m[4]; };      // m: texture, mapping, gloss, sky
struct Model { char name[16]; u32 vo, vn, io, in; float c[3], r, lo[3], hi[3]; };
struct GroundPt { float h; i8 f[3]; u8 ao; };      // f: path, sand, soil
struct InstDef { u32 model; float x, y, z, yaw, s, rad; u32 kind; };
struct Rect { float x, z, hx, hz, yaw, h; u32 surf; };      // surf 1: a floor at height h, 0: a wall
struct Pt { char name[16]; float x, y, z, w; };
enum InstKind { K_STILL, K_APPLE, K_PEAR, K_PALM, K_ORE, K_DARK, K_PINE, K_HALL, K_DECO = 10, K_WATER, K_PLAIN };
struct Pic { int w = 0, h = 0; std::vector<u8> px; };

struct Pack {
    const u8* p; const Model* models; u32 nModels, nv, ni; const Vtx* v; const u16* idx; int nx, nz; float x0, z0, step; const GroundPt* g; const InstDef* inst; u32 nInst; const Rect* rect; u32 nRect; const Pt* pts; u32 nPts; std::vector<std::pair<const char*, std::pair<const u8*, u32>>> pics; IWICImagingFactory* wic = 0;
    u32 u() { u32 x; memcpy(&x, p, 4); p += 4; return x; }
    float f() { float x; memcpy(&x, p, 4); p += 4; return x; }
    void open() {
        HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(1), (LPCSTR)RT_RCDATA); if (!r) fatal("The game's data is missing from the exe"); p = (const u8*)LockResource(LoadResource(0, r)); if (memcmp(p, "HGP2", 4)) fatal("The game's data is damaged"); p += 4;
        nModels = u(); models = (const Model*)p; p += nModels * sizeof(Model); nv = u(); ni = u(); unfold(); idx = (const u16*)p; p += (ni + ni % 2) * 2;
        nx = u(); nz = u(); x0 = f(); z0 = f(); step = f(); g = (const GroundPt*)p; p += nx * nz * sizeof(GroundPt); nInst = u(); inst = (const InstDef*)p; p += nInst * sizeof(InstDef); nRect = u(); rect = (const Rect*)p; p += nRect * sizeof(Rect); nPts = u(); pts = (const Pt*)p; p += nPts * sizeof(Pt);
        u32 n = u(); for (u32 i = 0; i < n; i++) { const char* nm = (const char*)p; p += 16; u32 len = u(); pics.push_back({ nm, { p, len } }); p += (len + 3) & ~3u; }
        LOG("pack: %u models, %u vertices, %u things, %u pictures", nModels, nv, nInst, n);
    }
    // in the file a vertex is 22 bytes: its place and texture place are 16 bit steps inside the model's own box
    std::vector<Vtx> all;
    void unfold() {
        all.resize(nv); const float* b = (const float*)p; p += nModels * 40; for (u32 i = 0; i < nModels; i++, b += 10) { const Model& m = models[i]; for (u32 k = 0; k < m.vn; k++, p += 22) { u16 q[5]; memcpy(q, p, 10); Vtx& o = all[m.vo + k]; o.x = b[0] + q[0] * b[3]; o.y = b[1] + q[1] * b[4]; o.z = b[2] + q[2] * b[5]; o.u = b[6] + q[3] * b[8]; o.v = b[7] + q[4] * b[9]; memcpy(o.n, p + 10, 4); memcpy(o.c, p + 14, 8); } if (m.vn % 2) p += 2; } v = all.data();
    }
    int model(const char* n) const { for (u32 i = 0; i < nModels; i++) if (!strncmp(models[i].name, n, 16)) return (int)i; fatal("No model called %s", n); return 0; }
    const Pt& pt(const char* n, int k = 0) const { for (u32 i = 0; i < nPts; i++) if (!strncmp(pts[i].name, n, 16) && k-- == 0) return pts[i]; fatal("No place called %s", n); return pts[0]; }
    int count(const char* n) const { int k = 0; for (u32 i = 0; i < nPts; i++) k += !strncmp(pts[i].name, n, 16); return k; }
    // pictures are JPEG, the player's photos PNG; Windows itself unpacks them
    Pic pic(const char* n) { Pic o; for (auto& q : pics) if (!strncmp(q.first, n, 16)) { if (!unpack(q.second.first, q.second.second, o)) fatal("Picture %s cannot be read", n); return o; } fatal("No picture called %s", n); return o; }
    bool unpack(const u8* data, u32 bytes, Pic& o) {
        if (!wic) { CoInitializeEx(0, COINIT_MULTITHREADED); if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&wic))) fatal("Windows cannot open pictures (WIC is missing)"); }
        {
            IWICStream* s = 0; IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* c = 0; UINT w = 0, h = 0; HRESULT r = wic->CreateStream(&s);
            if (SUCCEEDED(r)) r = s->InitializeFromMemory((BYTE*)data, bytes); if (SUCCEEDED(r)) r = wic->CreateDecoderFromStream(s, 0, WICDecodeMetadataCacheOnDemand, &d); if (SUCCEEDED(r)) r = d->GetFrame(0, &fr); if (SUCCEEDED(r)) r = wic->CreateFormatConverter(&c); if (SUCCEEDED(r)) r = c->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom); if (SUCCEEDED(r)) r = c->GetSize(&w, &h);
            if (SUCCEEDED(r)) { o.w = w; o.h = h; o.px.resize((size_t)w * h * 4); r = c->CopyPixels(0, w * 4, (UINT)o.px.size(), o.px.data()); } if (c) c->Release(); if (fr) fr->Release(); if (d) d->Release(); if (s) s->Release(); return SUCCEEDED(r); }
    }
    float ground(float x, float z) const { float a = clampf((x - x0) / step, 0, nx - 1.001f), b = clampf((z - z0) / step, 0, nz - 1.001f); int i = (int)a, j = (int)b; a -= i; b -= j; const GroundPt* q = g + j * nx + i; return a + b < 1 ? q[0].h + (q[1].h - q[0].h) * a + (q[nx].h - q[0].h) * b : q[nx + 1].h + (q[nx].h - q[nx + 1].h) * (1 - a) + (q[1].h - q[nx + 1].h) * (1 - b); }
    float field(float x, float z, int k) const { int i = (int)clampf((x - x0) / step + 0.5f, 0, nx - 1.0f), j = (int)clampf((z - z0) / step + 0.5f, 0, nz - 1.0f); return g[j * nx + i].f[k] / 127.0f; }
};
