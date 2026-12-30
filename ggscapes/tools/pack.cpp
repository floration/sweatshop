// pack.cpp - a small tool that build.bat runs. It is not part of the program.
//   pack shaders out.inc             squeezes the compiled shaders together, which makes the exe a good deal smaller
//   pack earth source_folder out.inc turns measured maps of the Earth into four small pictures (see earth.h). Only needed once: the result
//                                    is kept in src\. Sources: elevation, water, land and clouds from turban/webgl-earth (Natural Earth
//                                    and NASA), sea floor from ETOPO20 (NOAA) and city lights (NASA) from matplotlib/basemap
//   pack fine source_folder out.inc  coasts and rivers for the Earth, 1 to 1,000, from the same place
#include <windows.h>
#include <wincodec.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
typedef uint8_t u8;
typedef uint32_t u32;

static const u32 S0[] =
#include "../src/spv/sky.vert.inc"
;
static const u32 S1[] =
#include "../src/spv/sky.frag.inc"
;
static const u32 S2[] =
#include "../src/spv/terrain.vert.inc"
;
static const u32 S3[] =
#include "../src/spv/terrain.frag.inc"
;
static const u32 S4[] =
#include "../src/spv/voxel.vert.inc"
;
static const u32 S5[] =
#include "../src/spv/voxel.frag.inc"
;
static const u32 S6[] =
#include "../src/spv/mesh.vert.inc"
;
static const u32 S7[] =
#include "../src/spv/mesh.frag.inc"
;
static const u32 S8[] =
#include "../src/spv/fx.vert.inc"
;
static const u32 S9[] =
#include "../src/spv/fx.frag.inc"
;
static const u32 S10[] =
#include "../src/spv/post.vert.inc"
;
static const u32 S11[] =
#include "../src/spv/post.frag.inc"
;
static const u32 S12[] =
#include "../src/spv/ui.vert.inc"
;
static const u32 S13[] =
#include "../src/spv/ui.frag.inc"
;
static const u32 S14[] =
#include "../src/spv/planet.vert.inc"
;
static const u32 S15[] =
#include "../src/spv/planet.frag.inc"
;
static const u32 S16[] =
#include "../src/spv/shadow.frag.inc"
;
static const u32 S17[] =
#include "../src/spv/full.vert.inc"
;
static const u32 S18[] =
#include "../src/spv/ao.frag.inc"
;
static const u32 S19[] =
#include "../src/spv/glow.frag.inc"
;
static const u32 S20[] =
#include "../src/spv/mix.frag.inc"
;
static const u32 S21[] =
#include "../src/spv/taa.frag.inc"
;

static void die(const char* what) {
    printf("pack: %s\n", what);
    exit(1);
}
static void put(FILE* f, const char* name, std::vector<u8> b) {
    fprintf(f, "static const uint32_t %s_BYTES = %u;\nstatic const uint32_t %s[] = {\n", name, (u32)b.size(), name);
    while (b.size() % 4) b.push_back(0);
    for (size_t i = 0; i < b.size(); i += 4) {
        u32 x;
        memcpy(&x, &b[i], 4);
        fprintf(f, "0x%x,%s", x, i / 4 % 16 == 15 ? "\n" : "");
    }
    fprintf(f, "};\n");
}

static std::vector<u8> squeezed(const std::vector<u8>& raw) {
    typedef BOOL(WINAPI * Create)(DWORD, void*, void**);
    typedef BOOL(WINAPI * Squeeze)(void*, const void*, SIZE_T, void*, SIZE_T, SIZE_T*);
    typedef BOOL(WINAPI * Close)(void*);
    HMODULE d = LoadLibraryA("cabinet.dll");
    Create create = d ? (Create)(void*)GetProcAddress(d, "CreateCompressor") : 0;
    Squeeze squeeze = d ? (Squeeze)(void*)GetProcAddress(d, "Compress") : 0;
    Close close = d ? (Close)(void*)GetProcAddress(d, "CloseCompressor") : 0;
    void* h = 0;
    if (!create || !squeeze || !close || !create(5, 0, &h)) die("no compressor in this Windows");
    std::vector<u8> tight(raw.size() + 4096);
    SIZE_T n = 0;
    if (!squeeze(h, raw.data(), raw.size(), tight.data(), tight.size(), &n)) die("it could not be squeezed");
    close(h);
    tight.resize(n);
    return tight;
}
static int shaders(const char* out) {
    static const struct {
        const u32* p;
        size_t n;
    } ALL[] = { { S0, sizeof S0 }, { S1, sizeof S1 }, { S2, sizeof S2 }, { S3, sizeof S3 }, { S4, sizeof S4 }, { S5, sizeof S5 }, { S6, sizeof S6 }, { S7, sizeof S7 }, { S8, sizeof S8 }, { S9, sizeof S9 }, { S10, sizeof S10 }, { S11, sizeof S11 }, { S12, sizeof S12 }, { S13, sizeof S13 }, { S14, sizeof S14 }, { S15, sizeof S15 },
        { S16, sizeof S16 }, { S17, sizeof S17 }, { S18, sizeof S18 }, { S19, sizeof S19 }, { S20, sizeof S20 }, { S21, sizeof S21 } };
    std::vector<u8> raw;
    std::vector<u32> size;
    for (auto& a : ALL) { // without the names of things and other notes for people (instructions 3 to 8), which no driver reads
        std::vector<u32> w(a.p, a.p + 5);
        for (size_t i = 5; i < a.n / 4;) {
            const size_t len = a.p[i] >> 16, op = a.p[i] & 65535;
            if (!len || i + len > a.n / 4) die("that is not a shader");
            if (op < 3 || op > 8) w.insert(w.end(), a.p + i, a.p + i + len);
            i += len;
        }
        raw.insert(raw.end(), (const u8*)w.data(), (const u8*)(w.data() + w.size()));
        size.push_back((u32)w.size() * 4);
    }
    const std::vector<u8> tight = squeezed(raw);
    FILE* f = fopen(out, "wb");
    if (!f) die("cannot write");
    fprintf(f, "static const uint32_t SHADER_SIZE[] = {");
    for (u32 n : size) fprintf(f, "%u,", n);
    fprintf(f, "};\n");
    put(f, "SHADERS", tight);
    fclose(f);
    printf("Shaders packed: %u to %u bytes\n", (u32)raw.size(), (u32)tight.size());
    return 0;
}

// ---- pictures, by Windows' own reader and writer
static IWICImagingFactory* g_f;
struct Pic {
    int w = 0, h = 0, n = 0;
    std::vector<u8> p;
};
static Pic load(const std::string& path, int n) { // n: 3 rgb, 4 rgba
    IWICBitmapDecoder* d = 0;
    IWICBitmapFrameDecode* fr = 0;
    IWICFormatConverter* c = 0;
    const std::wstring w(path.begin(), path.end());
    if (FAILED(g_f->CreateDecoderFromFilename(w.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(d->GetFrame(0, &fr)) || FAILED(g_f->CreateFormatConverter(&c))) die(path.c_str());
    if (FAILED(c->Initialize(fr, n == 4 ? GUID_WICPixelFormat32bppRGBA : GUID_WICPixelFormat24bppRGB, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) die("cannot convert a picture");
    UINT W, H;
    c->GetSize(&W, &H);
    Pic o;
    o.w = W, o.h = H, o.n = n;
    o.p.resize((size_t)W * H * n);
    if (FAILED(c->CopyPixels(0, W * n, (UINT)o.p.size(), o.p.data()))) die("cannot read a picture");
    c->Release(), fr->Release(), d->Release();
    return o;
}
static std::vector<u8> jpeg(const Pic& a, float quality) {
    IStream* s = 0;
    IWICBitmapEncoder* e = 0;
    IWICBitmapFrameEncode* fr = 0;
    IPropertyBag2* bag = 0;
    if (FAILED(CreateStreamOnHGlobal(0, TRUE, &s)) || FAILED(g_f->CreateEncoder(GUID_ContainerFormatJpeg, 0, &e)) || FAILED(e->Initialize(s, WICBitmapEncoderNoCache)) || FAILED(e->CreateNewFrame(&fr, &bag))) die("no jpeg writer");
    PROPBAG2 o[2] = {};
    wchar_t q[] = L"ImageQuality", y[] = L"JpegYCrCbSubsampling";
    o[0].pstrName = q, o[1].pstrName = y;
    VARIANT v[2] = {};
    v[0].vt = VT_R4, v[0].fltVal = quality;
    v[1].vt = VT_UI1, v[1].bVal = 1; // 4:2:0
    bag->Write(a.n == 3 ? 2 : 1, o, v);
    if (FAILED(fr->Initialize(bag))) die("jpeg options refused");
    fr->SetSize(a.w, a.h);
    WICPixelFormatGUID g = a.n == 3 ? GUID_WICPixelFormat24bppBGR : GUID_WICPixelFormat8bppGray;
    fr->SetPixelFormat(&g);
    std::vector<u8> b = a.p;
    if (a.n == 3)
        for (size_t i = 0; i < b.size(); i += 3) std::swap(b[i], b[i + 2]);
    if (FAILED(fr->WritePixels(a.h, a.w * a.n, (UINT)b.size(), b.data())) || FAILED(fr->Commit()) || FAILED(e->Commit())) die("cannot write a jpeg");
    HGLOBAL m;
    GetHGlobalFromStream(s, &m);
    STATSTG st;
    s->Stat(&st, STATFLAG_NONAME);
    std::vector<u8> r((size_t)st.cbSize.QuadPart);
    memcpy(r.data(), GlobalLock(m), r.size());
    GlobalUnlock(m);
    bag->Release(), fr->Release(), e->Release(), s->Release();
    return r;
}
static std::vector<u8> fit(const char* what, const Pic& a, size_t most) { // as good as fits
    float lo = .02f, hi = .95f;
    std::vector<u8> best = jpeg(a, lo);
    for (int i = 0; i < 9; i++) {
        const float q = (lo + hi) * .5f;
        std::vector<u8> t = jpeg(a, q);
        if (t.size() <= most) best = t, lo = q;
        else hi = q;
    }
    printf("  %s: %d x %d, quality %.2f, %u bytes\n", what, a.w, a.h, lo, (u32)best.size());
    return best;
}

// ---- .gz
struct Bits {
    const u8* p;
    size_t n, at = 0;
    u32 b = 0;
    int have = 0;
    int bit() {
        if (!have) {
            if (at >= n) die("a .gz ends too soon");
            b = p[at++], have = 8;
        }
        const int r = b & 1;
        b >>= 1, have--;
        return r;
    }
    int get(int k) {
        int r = 0;
        for (int i = 0; i < k; i++) r |= bit() << i;
        return r;
    }
};
struct Huff {
    int count[16] = {}, sym[320] = {};
    void make(const int* len, int n) {
        memset(count, 0, sizeof count);
        for (int i = 0; i < n; i++) count[len[i]]++;
        count[0] = 0;
        int at[16] = {};
        for (int i = 1; i < 15; i++) at[i + 1] = at[i] + count[i];
        for (int i = 0; i < n; i++)
            if (len[i]) sym[at[len[i]]++] = i;
    }
    int read(Bits& b) const {
        int code = 0, first = 0, index = 0;
        for (int i = 1; i < 16; i++) {
            code |= b.bit();
            if (code - count[i] < first) return sym[index + code - first];
            index += count[i], first += count[i];
            first <<= 1, code <<= 1;
        }
        die("a .gz is damaged");
        return 0;
    }
};
static std::string gunzip(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) die(path.c_str());
    std::vector<u8> z;
    u8 buf[65536];
    for (size_t k; (k = fread(buf, 1, sizeof buf, f)) > 0;) z.insert(z.end(), buf, buf + k);
    fclose(f);
    if (z.size() < 20 || z[0] != 31 || z[1] != 139) die("not a .gz");
    size_t at = 10;
    if (z[3] & 4) at += 2 + z[at] + z[at + 1] * 256;
    if (z[3] & 8) while (z[at++]) {}
    if (z[3] & 16) while (z[at++]) {}
    if (z[3] & 2) at += 2;
    Bits b = { z.data(), z.size(), at };
    static const int LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }, LE[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const int DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 }, DE[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    std::string o;
    for (bool last = false; !last;) {
        last = b.bit() != 0;
        const int kind = b.get(2);
        if (kind == 0) {
            b.have = 0;
            const int n = z[b.at] + z[b.at + 1] * 256;
            b.at += 4;
            o.append((const char*)&z[b.at], n);
            b.at += n;
            continue;
        }
        Huff lit, dist;
        int len[320] = {};
        if (kind == 1) {
            for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            lit.make(len, 288);
            for (int i = 0; i < 30; i++) len[i] = 5;
            dist.make(len, 30);
        } else if (kind == 2) {
            const int nl = b.get(5) + 257, nd = b.get(5) + 1, nc = b.get(4) + 4;
            static const int ORDER[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
            for (int i = 0; i < nc; i++) len[ORDER[i]] = b.get(3);
            Huff c;
            c.make(len, 19);
            memset(len, 0, sizeof len);
            for (int i = 0; i < nl + nd;) {
                const int s = c.read(b);
                if (s < 16) {
                    len[i++] = s;
                    continue;
                }
                const int v = s == 16 ? len[i - 1] : 0, n = s == 16 ? 3 + b.get(2) : s == 17 ? 3 + b.get(3) : 11 + b.get(7);
                for (int k = 0; k < n && i < 320; k++) len[i++] = v;
            }
            lit.make(len, nl);
            dist.make(len + nl, nd);
        } else die("a .gz is damaged");
        for (;;) {
            const int s = lit.read(b);
            if (s < 256) o += (char)s;
            else if (s == 256) break;
            else {
                const int n = LB[s - 257] + b.get(LE[s - 257]), d = dist.read(b);
                const size_t back = DB[d] + b.get(DE[d]);
                if (back > o.size()) die("a .gz is damaged");
                for (int i = 0; i < n; i++) o += o[o.size() - back];
            }
        }
    }
    return o;
}
static std::vector<float> numbers(const std::string& s) {
    std::vector<float> o;
    for (const char* p = s.c_str(); *p;) {
        char* e;
        const float f = strtof(p, &e);
        if (e == p) p++;
        else o.push_back(f), p = e;
    }
    return o;
}

static int earth(const std::string& from, const char* out) {
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_f)))) die("no picture reader in this Windows");
    printf("Packing the Earth\n");
    const std::string a = from + "\\webgl-earth\\images\\", e = from + "\\basemap\\doc\\examples\\";
    const Pic land = load(a + "2_no_clouds_4k.jpg", 3), bump = load(a + "elev_bump_4k.jpg", 3), wet = load(a + "water_4k.png", 3), cloud = load(a + "fair_clouds_4k.png", 4), city = load(e + "earth_lights_lrg.jpg", 3);
    const std::vector<float> topo = numbers(gunzip(e + "etopo20data.gz")), lon = numbers(gunzip(e + "etopo20lons.gz")), lat = numbers(gunzip(e + "etopo20lats.gz"));
    const int tw = (int)lon.size(), th = (int)lat.size();
    printf("  sea floor: %d x %d heights, %.2f to %.2f east, %.2f to %.2f north\n", tw, th, lon[0], lon[tw - 1], lat[0], lat[th - 1]);
    if (topo.size() != (size_t)tw * th || land.w != 4096 || bump.w != 4096 || wet.w != 4096 || cloud.w != 4096) die("the maps are not what they should be");
    auto deep = [&](float x, float y) { // meters, at degrees east and north
        while (x < lon[0]) x += 360;
        while (x > lon[tw - 1]) x -= 360;
        x = std::max(x, lon[0]);
        const float gx = (x - lon[0]) / (lon[tw - 1] - lon[0]) * (tw - 1), gy = std::min(std::max((y - lat[0]) / (lat[th - 1] - lat[0]), 0.0f), 1.0f) * (th - 1);
        const int i = std::min((int)gx, tw - 2), j = std::min((int)gy, th - 2);
        const float fx = gx - i, fy = gy - j, *q = &topo[(size_t)j * tw + i];
        return (q[0] * (1 - fx) + q[1] * fx) * (1 - fy) + (q[tw] * (1 - fx) + q[tw + 1] * fx) * fy;
    };
    const int W = 2048, H = 1024;
    std::vector<float> up((size_t)W * H), sea((size_t)W * H);
    double n = 0, sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float b = 0, w = 0;
            for (int k = 0; k < 4; k++) {
                const size_t i = ((size_t)(y * 2 + k / 2) * 4096 + x * 2 + k % 2) * 3;
                b += bump.p[i] * .25f, w += wet.p[i] / 1020.0f;
            }
            up[(size_t)y * W + x] = b, sea[(size_t)y * W + x] = w;
            if (w > .1f || y < 90 || y > 850) continue;
            const float h = deep((x + .5f) * 360 / W - 180, 90 - (y + .5f) * 180 / H);
            n++, sx += b, sy += h, sxx += (double)b * b, sxy += (double)b * h;
        }
    const float k = (float)((n * sxy - sx * sy) / (n * sxx - sx * sx)), c = (float)((sy - k * sx) / n); // the picture has no scale of its own: the measured one tells
    printf("  land: a step of the picture is %.1f m, black would be at %.0f m\n", k, c);
    Pic high, fog, glow;
    high.w = fog.w = glow.w = W, high.h = fog.h = glow.h = H, high.n = fog.n = glow.n = 1;
    high.p.resize((size_t)W * H), fog.p.resize((size_t)W * H), glow.p.resize((size_t)W * H);
    double alpha = 0;
    for (size_t i = 3; i < cloud.p.size(); i += 4) alpha += cloud.p[i];
    const int ch = alpha / (cloud.p.size() / 4) > 254 ? 0 : 3; // how thick they are is in the alpha, if there is any
    float lo = 0, hi = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const size_t i = (size_t)y * W + x;
            const float d = deep((x + .5f) * 360 / W - 180, 90 - (y + .5f) * 180 / H);
            float h = std::max(up[i] * k + c, 2.0f);
            if (sea[i] > .5f) h = d > 30 ? d : std::min(d, -5.0f); // a lake lies high up
            lo = std::min(lo, h), hi = std::max(hi, h);
            const float v = h > 0 ? 100 + 155 * sqrtf(h / 8850) : 100 - 100 * sqrtf(-h / 11000);
            high.p[i] = (u8)(std::min(std::max(v, 0.0f), 255.0f) + .5f);
            int s = 0;
            for (int q = 0; q < 4; q++) s += cloud.p[((size_t)(y * 2 + q / 2) * 4096 + x * 2 + q % 2) * 4 + ch];
            fog.p[i] = (u8)(s / 4);
            const int x0 = x * city.w / W, x1 = std::max(x0 + 1, (x + 1) * city.w / W), y0 = y * city.h / H, y1 = std::max(y0 + 1, (y + 1) * city.h / H);
            float l = 0;
            for (int b = y0; b < y1; b++)
                for (int a1 = x0; a1 < x1; a1++) {
                    const u8* q = &city.p[((size_t)b * city.w + a1) * 3];
                    l += std::max(0, std::min(q[0], q[1]) - 72) * 1.4f; // what is dimmer is the ground in moonlight
                }
            glow.p[i] = (u8)std::min(255.0f, l / ((x1 - x0) * (y1 - y0)));
        }
    printf("  from %.0f to %.0f m, clouds from channel %d\n", lo, hi, ch);
    // Where there is water comes from the fine coasts (see below); its color is not needed. The colors of the land are drawn out under it, so
    // that nothing blue runs into the coast, and are kept apart from how light it is: they change slowly and can do with a small picture
    const int BW = land.w, BH = land.h;
    struct Lvl {
        int w, h;
        std::vector<float> c; // r g b, how much there is
    };
    std::vector<Lvl> lv(1);
    lv[0].w = BW, lv[0].h = BH, lv[0].c.resize((size_t)BW * BH * 4);
    auto blue = [&](int x, int y) {
        const u8* p = &land.p[((size_t)std::min(std::max(y, 0), BH - 1) * BW + ((x + BW) % BW)) * 3];
        return (p[2] - p[0] - 45) * 4;
    };
    for (int y = 0; y < BH; y++)
        for (int x = 0; x < BW; x++) {
            const bool dry = blue(x, y) <= 0 && blue(x - 1, y) <= 60 && blue(x + 1, y) <= 60 && blue(x, y - 1) <= 60 && blue(x, y + 1) <= 60;
            float* o = &lv[0].c[((size_t)y * BW + x) * 4];
            for (int i = 0; i < 3; i++) o[i] = dry ? land.p[((size_t)y * BW + x) * 3 + i] : 0;
            o[3] = dry;
        }
    while (lv.back().h > 1) {
        const Lvl& p = lv.back();
        Lvl q;
        q.w = p.w / 2, q.h = p.h / 2, q.c.assign((size_t)q.w * q.h * 4, 0);
        for (int y = 0; y < p.h; y++)
            for (int x = 0; x < p.w; x++)
                for (int i = 0; i < 4; i++) q.c[((size_t)(y / 2) * q.w + x / 2) * 4 + i] += p.c[((size_t)y * p.w + x) * 4 + i];
        lv.push_back(q);
    }
    for (int l = (int)lv.size() - 1; l >= 0; l--) {
        Lvl& p = lv[l];
        for (int y = 0; y < p.h; y++)
            for (int x = 0; x < p.w; x++) {
                float* o = &p.c[((size_t)y * p.w + x) * 4];
                if (o[3] > 0) {
                    for (int i = 0; i < 3; i++) o[i] /= o[3];
                    continue;
                }
                if (l + 1 == (int)lv.size()) continue;
                const Lvl& q = lv[l + 1]; // from the next smaller one, smoothly
                const float u = (x + .5f) / 2 - .5f, v = std::min(std::max((y + .5f) / 2 - .5f, 0.0f), q.h - 1.0f);
                const int a = (int)floorf(u), b = (int)v, b2 = std::min(b + 1, q.h - 1);
                const float fu = u - a, fv = v - b;
                for (int i = 0; i < 3; i++) {
                    auto g = [&](int xx, int yy) { return q.c[((size_t)yy * q.w + (xx + q.w) % q.w) * 4 + i]; };
                    o[i] = (g(a, b) * (1 - fu) + g(a + 1, b) * fu) * (1 - fv) + (g(a, b2) * (1 - fu) + g(a + 1, b2) * fu) * fv;
                }
            }
    }
    Pic light, tone;
    light.w = BW, light.h = BH, light.n = 1, light.p.resize((size_t)BW * BH);
    const int TW = 1024, TH = 512, D = BW / TW;
    tone.w = TW, tone.h = TH * 2, tone.n = 1, tone.p.resize((size_t)TW * TH * 2);
    std::vector<float> sum((size_t)TW * TH * 2);
    for (int y = 0; y < BH; y++)
        for (int x = 0; x < BW; x++) {
            const float *o = &lv[0].c[((size_t)y * BW + x) * 4], l = o[0] * .299f + o[1] * .587f + o[2] * .114f;
            light.p[(size_t)y * BW + x] = (u8)std::min(255.0f, l + .5f);
            const size_t t = (size_t)(y / D) * TW + x / D;
            sum[t] += (o[2] - l) * .564334f, sum[t + (size_t)TW * TH] += (o[0] - l) * .713267f;
        }
    for (size_t i = 0; i < sum.size(); i++) tone.p[i] = (u8)std::min(255.0f, std::max(0.0f, sum[i] / (D * D) + 128.5f));
    FILE* f = fopen(out, "wb");
    if (!f) die("cannot write");
    fprintf(f, "// Made by tools\\pack.cpp out of Natural Earth, NASA and NOAA maps, which are in the public domain. Five .jpg files\n");
    put(f, "EARTH_LAND", fit("land", light, 420000));
    put(f, "EARTH_TONE", fit("its colors", tone, 60000));
    put(f, "EARTH_HIGH", fit("heights", high, 170000));
    put(f, "EARTH_CLOUD", fit("clouds", fog, 90000));
    put(f, "EARTH_LIGHT", fit("lights", glow, 60000));
    fclose(f);
    return 0;
}
// ---- for the Earth, 1 to 1,000: where there is water, 2.5 minutes of arc to a point, and the rivers as lines
static int fine(const std::string& from, const char* out) {
    printf("Packing coasts and rivers\n");
    const std::string a = from + "\\basemap\\data\\basemap_data\\src\\mpl_toolkits\\basemap_data\\";
    const int W = 8640, H = 4320;
    const std::string mask = gunzip(a + "lsmask_2.5min_f.bin");
    if (mask.size() != (size_t)W * H) die("the coasts are not what they should be");
    std::vector<u8> bits((size_t)W / 8 * H);
    size_t sea = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const int q = mask[(size_t)(H - 1 - y) * W + x]; // it begins in the south
            if (q == 0 || q == 2) bits[((size_t)y * W + x) / 8] |= 1 << (x & 7), sea++;
        }
    for (size_t i = bits.size(); i-- > (size_t)W / 8;) bits[i] ^= bits[i - W / 8];
    bits = squeezed(bits);
    printf("  coasts: %.1f%% water, %u bytes\n", sea * 100.0 / W / H, (u32)bits.size());
    FILE* m = fopen((a + "riversmeta_l.dat").c_str(), "rb");
    FILE* d = fopen((a + "rivers_l.dat").c_str(), "rb");
    if (!m || !d) die("no rivers");
    std::vector<u8> head, dx, dy; // for each line: how many steps, where it starts. Then the steps, in 1/65536 of the way round and of half of it
    auto two = [&](int q) { head.push_back((u8)q), head.push_back((u8)(q >> 8)); };
    char ln[400];
    int lines = 0, dots = 0;
    while (fgets(ln, sizeof ln, m)) {
        float typ, area, s, n;
        int many, at, bytes;
        if (sscanf(ln, "%f %f %d %f %f %d %d", &typ, &area, &many, &s, &n, &at, &bytes) != 7 || many < 2 || bytes != many * 8) continue;
        std::vector<float> p((size_t)many * 2);
        fseek(d, at, SEEK_SET);
        if (fread(p.data(), 8, many, d) != (size_t)many) die("the rivers end too soon");
        std::vector<int> x, y;
        for (int i = 0; i < many; i++) {
            const int u = (int)floorf((p[i * 2] + 180) / 360 * 65536 + .5f), v = (int)floorf((90 - p[i * 2 + 1]) / 180 * 65536 + .5f);
            if (!x.empty() && i + 1 < many && abs(u - x.back()) + abs(v - y.back()) < 14) continue; // closer than one sees
            if (!x.empty()) {
                const int k = std::max(1, (std::max(abs(u - x.back()), abs(v - y.back())) + 126) / 127), x0 = x.back(), y0 = y.back();
                for (int j = 1; j < k; j++) x.push_back(x0 + (u - x0) * j / k), y.push_back(y0 + (v - y0) * j / k);
            }
            x.push_back(u), y.push_back(v);
        }
        int far_ = 0;
        for (size_t i = 1; i < x.size(); i++) far_ += std::max(abs(x[i] - x[i - 1]), abs(y[i] - y[i - 1]) / 2);
        if (far_ < 90) continue; // brooks: less than 55 km
        two((int)x.size() - 1), two(x[0]), two(y[0]);
        for (size_t i = 1; i < x.size(); i++) dx.push_back((u8)(x[i] - x[i - 1])), dy.push_back((u8)(y[i] - y[i - 1]));
        lines++, dots += (int)x.size();
    }
    fclose(m), fclose(d);
    const u32 nh = (u32)head.size(), nd = (u32)dx.size();
    head.insert(head.end(), dx.begin(), dx.end());
    head.insert(head.end(), dy.begin(), dy.end());
    const std::vector<u8> riv = squeezed(head);
    printf("  rivers: %d lines, %d points, %u bytes\n", lines, dots, (u32)riv.size());
    FILE* f = fopen(out, "wb");
    if (!f) die("cannot write");
    fprintf(f, "// Made by tools\\pack.cpp out of GSHHG coasts and WDBII rivers (Wessel and Smith, LGPL), as they come with matplotlib/basemap\n");
    put(f, "FINE_WET", bits);
    fprintf(f, "static const uint32_t FINE_HEAD = %u, FINE_STEPS = %u;\n", nh, nd);
    put(f, "FINE_RIVERS", riv);
    fclose(f);
    return 0;
}
int main(int n, char** v) {
    if (n == 4 && !strcmp(v[1], "fine")) return fine(v[2], v[3]);
    if (n == 3 && !strcmp(v[1], "shaders")) return shaders(v[2]);
    if (n == 4 && !strcmp(v[1], "earth")) return earth(v[2], v[3]);
    return 1;
}
