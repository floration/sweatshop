// earth.cpp - unpacks the maps of the Earth and the shaders. The pictures are read by Windows' own .jpg reader, the shaders by its cabinet.dll.
#include <windows.h>
#include <wincodec.h>
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include "earth.h"
#include "earthdata.inc"
#include "spv/packed.inc"

void fatal(const char* fmt, ...);

static bool jpeg(const uint32_t* data, uint32_t bytes, int n, int& w, int& h, std::vector<uint8_t>& out) { // n: 3 rgb, 1 gray
    IWICImagingFactory* f = 0;
    IWICStream* s = 0;
    IWICBitmapDecoder* d = 0;
    IWICBitmapFrameDecode* fr = 0;
    IWICFormatConverter* c = 0;
    UINT W = 0, H = 0;
    bool ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void**)&f)) && SUCCEEDED(f->CreateStream(&s)) && SUCCEEDED(s->InitializeFromMemory((BYTE*)data, bytes)) &&
              SUCCEEDED(f->CreateDecoderFromStream(s, 0, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&c)) &&
              SUCCEEDED(c->Initialize(fr, n == 3 ? GUID_WICPixelFormat24bppRGB : GUID_WICPixelFormat8bppGray, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(c->GetSize(&W, &H));
    if (ok) {
        out.resize((size_t)W * H * n);
        ok = SUCCEEDED(c->CopyPixels(0, W * n, (UINT)out.size(), out.data()));
    }
    IUnknown* all[] = { c, fr, d, s, f };
    for (IUnknown* u : all)
        if (u) u->Release();
    w = (int)W, h = (int)H;
    return ok;
}
static void loosen(const uint32_t* data, uint32_t bytes, void* to, size_t all) { // what tools\pack.cpp squeezed
    typedef BOOL(WINAPI * Create)(DWORD, void*, void**);
    typedef BOOL(WINAPI * Loosen)(void*, const void*, SIZE_T, void*, SIZE_T, SIZE_T*);
    typedef BOOL(WINAPI * Close)(void*);
    HMODULE d = LoadLibraryA("cabinet.dll");
    Create create = d ? (Create)(void*)GetProcAddress(d, "CreateDecompressor") : 0;
    Loosen go = d ? (Loosen)(void*)GetProcAddress(d, "Decompress") : 0;
    Close close = d ? (Close)(void*)GetProcAddress(d, "CloseDecompressor") : 0;
    void* h = 0;
    SIZE_T n = 0;
    if (!create || !go || !create(5, 0, &h) || !go(h, data, bytes, to, all, &n) || n != all) fatal("A part of the program could not be unpacked.\nWindows 8 or later is needed.");
    if (close) close(h);
}
static EarthMaps unpack() {
    EarthMaps m;
    const HRESULT com = CoInitializeEx(0, COINIT_MULTITHREADED);
    std::vector<uint8_t> land, tone, high, cloud, light;
    int w[3] = {}, h[3] = {}, cw = 0, ch = 0;
    const bool ok = jpeg(EARTH_LAND, EARTH_LAND_BYTES, 1, m.w, m.h, land) && jpeg(EARTH_TONE, EARTH_TONE_BYTES, 1, cw, ch, tone) && jpeg(EARTH_HIGH, EARTH_HIGH_BYTES, 1, w[0], h[0], high) && jpeg(EARTH_CLOUD, EARTH_CLOUD_BYTES, 1, w[1], h[1], cloud) && jpeg(EARTH_LIGHT, EARTH_LIGHT_BYTES, 1, w[2], h[2], light) &&
                    high.size() == cloud.size() && high.size() == light.size();
    if (SUCCEEDED(com)) CoUninitialize();
    if (!ok) { // a plain gray ball is better than none
        m.w = m.w2 = 2, m.h = m.h2 = 1;
        m.look.assign(8, 128), m.lay.assign(8, 100 * 256);
        return m;
    }
    m.w2 = w[0], m.h2 = h[0];
    const size_t row = m.w / 8;
    std::vector<uint8_t> wet(row * m.h);
    loosen(EARTH_WET, EARTH_WET_BYTES, wet.data(), wet.size());
    for (size_t i = row; i < wet.size(); i++) wet[i] ^= wet[i - row];
    // how light it is comes from the big picture, which color it has from a small smooth one: the two halves of "tone", over each other
    m.look.resize((size_t)m.w * m.h * 4);
    ch /= 2;
    std::vector<int> xa(m.w), xb(m.w);
    std::vector<float> xf(m.w);
    for (int x = 0; x < m.w; x++) {
        const float u = (x + .5f) * cw / m.w - .5f, f = floorf(u);
        xa[x] = ((int)f + cw) % cw, xb[x] = (xa[x] + 1) % cw, xf[x] = u - f;
    }
    for (int y = 0; y < m.h; y++) {
        const float v = std::min(std::max((y + .5f) * ch / m.h - .5f, 0.0f), ch - 1.001f), fy = v - (int)v;
        const uint8_t *t = &tone[(size_t)(int)v * cw], *t2 = t + cw, *s = t + (size_t)ch * cw, *s2 = s + cw, *l = &land[(size_t)y * m.w];
        uint8_t* o = &m.look[(size_t)y * m.w * 4];
        for (int x = 0; x < m.w; x++, o += 4) {
            const int a = xa[x], b = xb[x];
            const float f = xf[x], g = 1 - f, h2 = 1 - fy;
            const float cb = (t[a] * g + t[b] * f) * h2 + (t2[a] * g + t2[b] * f) * fy - 128, cr = (s[a] * g + s[b] * f) * h2 + (s2[a] * g + s2[b] * f) * fy - 128, c[3] = { l[x] + 1.402f * cr, l[x] - .344136f * cb - .714136f * cr, l[x] + 1.772f * cb };
            for (int k = 0; k < 3; k++) o[k] = (uint8_t)std::min(255.0f, std::max(0.0f, c[k] + .5f));
            o[3] = wet[(size_t)y * row + x / 8] >> (x & 7) & 1 ? 255 : 0;
        }
    }
    // finer steps of height than the picture has, by looking around: far under water, where little is known, a little less far on land
    m.lay.resize(high.size() * 4);
    for (int y = 0; y < m.h2; y++)
        for (int x = 0; x < m.w2; x++) {
            const size_t i = (size_t)y * m.w2 + x;
            const bool up = high[i] >= 100;
            const int R = up ? 1 : 2;
            int sum = 0, n = 0;
            for (int b = -R; b <= R; b++) {
                const size_t j = (size_t)std::min(std::max(y + b, 0), m.h2 - 1) * m.w2;
                for (int a = -R; a <= R; a++) {
                    const int q = high[j + ((x + a) & (m.w2 - 1))], k = up ? (a || b ? 1 : 6) : (3 - abs(a)) * (3 - abs(b));
                    if ((q >= 100) == up) sum += q * k, n += k;
                }
            }
            m.lay[i * 4] = (uint16_t)(sum * 256 / n), m.lay[i * 4 + 1] = (uint16_t)(cloud[i] * 256), m.lay[i * 4 + 2] = (uint16_t)(light[i] * 256), m.lay[i * 4 + 3] = 255 * 256;
        }
    return m;
}
const EarthMaps& earthMaps() {
    static const EarthMaps m = unpack();
    return m;
}

static std::vector<uint32_t> shaders() {
    size_t all = 0;
    for (uint32_t n : SHADER_SIZE) all += n;
    std::vector<uint32_t> o(all / 4);
    loosen(SHADERS, SHADERS_BYTES, o.data(), all);
    return o;
}
ShaderCode shaderCode(int i) {
    static const std::vector<uint32_t> all = shaders();
    size_t at = 0;
    for (int k = 0; k < i; k++) at += SHADER_SIZE[k] / 4;
    return { all.data() + at, SHADER_SIZE[i] };
}
