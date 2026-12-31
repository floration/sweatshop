// baked.h - opens assets/models.pak, which is inside the exe: the soldiers, weapons and vehicles that tools/*.py sculpt in Blender, with their textures.
// Windows itself unpacks the pictures (WIC). tools/pack.py describes the file.
#pragma once
#include <windows.h>
#include <wincodec.h>
#include "gang.h"
#include "mold.h"

struct Sheet { // a texture of size n: color with the owner's mask; normal x and y, roughness, metal
    int n = 0;
    std::vector<u8> color, form;
    std::vector<float> tiny; // 64 x 64 of the first, in linear light, for soldiers too far away to need a texture
    static const int T = 64;
};
struct PakModel {
    char name[17] = {};
    std::vector<Vtx> v[3]; // three finenesses, every three corners a triangle
};
struct Pak {
    std::vector<Sheet> sheet;
    std::vector<PakModel> model;

    static float linear(int c) { const float x = c / 255.0f; return x <= .04045f ? x / 12.92f : powf((x + .055f) / 1.055f, 2.4f); }
    static void unpack(const u8* d, u32 size, int w, int h, bool gray, u8* out) { // a JPEG
        CoInitializeEx(0, COINIT_MULTITHREADED); // each helper needs it once; again does no harm
        IWICImagingFactory* f = 0;
        IWICStream* s = 0;
        IWICBitmapDecoder* dec = 0;
        IWICBitmapFrameDecode* fr = 0;
        IWICFormatConverter* c = 0;
        UINT pw = 0, ph = 0;
        const int by = gray ? 1 : 4;
        HRESULT r = CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&f);
        if (r >= 0) r = f->CreateStream(&s);
        if (r >= 0) r = s->InitializeFromMemory((BYTE*)d, size);
        if (r >= 0) r = f->CreateDecoderFromStream(s, 0, WICDecodeMetadataCacheOnDemand, &dec);
        if (r >= 0) r = dec->GetFrame(0, &fr);
        if (r >= 0) r = f->CreateFormatConverter(&c);
        if (r >= 0) r = c->Initialize(fr, gray ? GUID_WICPixelFormat8bppGray : GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom);
        if (r >= 0) r = c->GetSize(&pw, &ph);
        if (r >= 0 && ((int)pw != w || (int)ph != h)) r = E_FAIL;
        if (r >= 0) r = c->CopyPixels(0, w * by, w * h * by, out);
        if (r < 0) fatal("A texture could not be unpacked (%08x)", (unsigned)r);
        c->Release(), fr->Release(), dec->Release(), s->Release(), f->Release();
    }
    void open() {
        const double t0 = clockMs();
        HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(104), (LPCSTR)RT_RCDATA);
        const u8* p = r ? (const u8*)LockResource(LoadResource(0, r)) : 0;
        if (!p || memcmp(p, "LWM2", 4)) fatal("The models are missing from the exe");
        p += 4;
        auto num = [&] { u32 x; memcpy(&x, p, 4), p += 4; return x; };
        const u32 ns = num(), nm = num();
        std::vector<std::array<u32, 3>> size(ns);
        std::vector<const u8*> at(ns);
        for (u32 i = 0; i < ns; i++) {
            for (u32& x : size[i]) x = num();
            at[i] = p, p += size[i][1] + size[i][2];
        }
        model.resize(nm);
        for (PakModel& m : model) {
            memcpy(m.name, p, 16), p += 16;
            for (auto& v : m.v) {
                const u32 n = num(), k = num();
                std::vector<Vtx> q(n);
                memcpy(q.data(), p, n * sizeof(Vtx)), p += n * sizeof(Vtx);
                v.resize(k);
                for (u32 i = 0; i < k; i++) {
                    u16 x;
                    memcpy(&x, p + i * 2, 2), v[i] = q[x];
                }
                p += k * 2;
            }
        }
        sheet.resize(ns);
        gang().run((int)ns, 1, [&](int i) {
            Sheet& s = sheet[i];
            const int n = s.n = (int)size[i][0];
            const size_t N = (size_t)n * n;
            std::vector<u8> g(N * 5);
            s.color.resize(N * 4), s.form.resize(N * 4);
            unpack(at[i], size[i][1], n, n, false, s.color.data());
            unpack(at[i] + size[i][1], size[i][2], n, n * 5, true, g.data());
            for (size_t k = 0; k < N; k++) {
                std::swap(s.color[k * 4], s.color[k * 4 + 2]), s.color[k * 4 + 3] = g[N * 4 + k];
                for (int c = 0; c < 4; c++) s.form[k * 4 + c] = g[N * c + k];
            }
            const int T = Sheet::T, step = n / T;
            float lin[256];
            for (int k = 0; k < 256; k++) lin[k] = linear(k);
            s.tiny.assign((size_t)T * T * 4, 0.0f);
            for (int y = 0; y < T; y++)
                for (int x = 0; x < T; x++) {
                    float* o = &s.tiny[((size_t)y * T + x) * 4];
                    for (int b = 0; b < step; b++)
                        for (int a = 0; a < step; a++) {
                            const u8* q = &s.color[((size_t)(y * step + b) * n + x * step + a) * 4];
                            o[0] += lin[q[0]], o[1] += lin[q[1]], o[2] += lin[q[2]], o[3] += q[3] / 255.0f;
                        }
                    for (int c = 0; c < 4; c++) o[c] /= (float)(step * step);
                }
        });
        LOG("models.pak: %d models, %d textures in %.0f ms", (int)nm, (int)ns, clockMs() - t0);
    }
    const PakModel& find(const char* n) const {
        for (const PakModel& m : model)
            if (!strcmp(m.name, n)) return m;
        fatal("Model %s is missing", n);
        return model[0];
    }
};
