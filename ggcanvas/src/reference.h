// reference.h - a picture to paint from, and finding out which tubes make a color.
#pragma once
#include "paint.h"

static float toLinear(float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }
static float toGamma(float v) { v = clampv(v, 0.0f, 1.0f); return v < .0031308f ? v * 12.92f : 1.055f * powf(v, 1 / 2.4f) - .055f; }
// Oklab, a space in which equal steps look about equally large. A step of .02 is just about visible side by side.
struct Lab { float L, a, b; };
static Lab oklab(RGB c) {
    const float l = cbrtf(tmax(0.0f, .4122214708f * c.r + .5363325363f * c.g + .0514459929f * c.b)), m = cbrtf(tmax(0.0f, .2119034982f * c.r + .6806995451f * c.g + .1073969566f * c.b)), s = cbrtf(tmax(0.0f, .0883024619f * c.r + .2817188376f * c.g + .6299787005f * c.b));
    return { .2104542553f * l + .7936177850f * m - .0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + .4505937099f * s, .0259040371f * l + .7827717662f * m - .8086757660f * s };
}
static float apartLab(Lab p, Lab q) { return sqrtf((p.L - q.L) * (p.L - q.L) + (p.a - q.a) * (p.a - q.a) + (p.b - q.b) * (p.b - q.b)); }

// ---- the picture -------------------------------------------------------------------------------------------------------
struct Reference {
    static const int MOST = 1536; // longest side that is kept
    std::vector<u8> px; int w = 0, h = 0, fullW = 0, fullH = 0; std::string name;
    // Average over a few pixels around a point given from 0 to 1, in linear light
    RGB at(float u, float v) const {
        const int cx = clampv((int)(u * w), 0, w - 1), cy = clampv((int)(v * h), 0, h - 1), r = tmax(w, h) / 400 + 1; RGB s = {}; int n = 0;
        for (int y = tmax(0, cy - r); y <= tmin(h - 1, cy + r); y++) for (int x = tmax(0, cx - r); x <= tmin(w - 1, cx + r); x++, n++) { const u8* p = &px[((size_t)y * w + x) * 4]; s.r += toLinear(p[0] / 255.0f); s.g += toLinear(p[1] / 255.0f); s.b += toLinear(p[2] / 255.0f); } return { s.r / n, s.g / n, s.b / n };
    }
    // PNG, JPG, BMP, GIF or TIFF, read by the GDI+ that comes with Windows. Turned the way the camera was held, and shrunk to MOST.
    bool load(const char* path) {
        static HMODULE L = LoadLibraryA("gdiplus.dll"); if (!L) return false; typedef void* P;
        struct Rc { int x, y, w, h; }; struct Bits { UINT w, h; int stride, format; P scan; UINT_PTR r; }; struct Prop { ULONG id, length; WORD type; P value; };
#define G(name, ...) static auto name = (int(WINAPI*)(__VA_ARGS__))(P)GetProcAddress(L, "Gdip" #name); if (!name) return false;
        static auto start = (int(WINAPI*)(ULONG_PTR*, const void*, P))(P)GetProcAddress(L, "GdiplusStartup"); if (!start) return false;
        G(CreateBitmapFromFile, const wchar_t*, P*) G(DisposeImage, P) G(GetImageWidth, P, UINT*) G(GetImageHeight, P, UINT*) G(BitmapLockBits, P, const Rc*, UINT, int, Bits*) G(BitmapUnlockBits, P, Bits*) G(GetPropertyItemSize, P, ULONG, UINT*) G(GetPropertyItem, P, ULONG, UINT, P) G(ImageRotateFlip, P, int)
#undef G
        static ULONG_PTR token = 0; if (!token) { struct { UINT v; P cb; BOOL a, b; } in = { 1, 0, 0, 0 }; if (start(&token, &in, 0)) { token = 0; return false; } }
        wchar_t wp[MAX_PATH * 2]; if (!MultiByteToWideChar(CP_ACP, 0, path, -1, wp, MAX_PATH * 2)) return false; P im = 0; if (CreateBitmapFromFile(wp, &im) || !im) return false; struct Drop { P i; ~Drop() { DisposeImage(i); } } drop{ im };
        UINT n = 0; if (!GetPropertyItemSize(im, 0x0112, &n) && n >= sizeof(Prop) && n < 4096) { std::vector<u64> b(n / 8 + 1); Prop* p = (Prop*)b.data(); if (!GetPropertyItem(im, 0x0112, n, p) && p->type == 3 && p->length >= 2) { static const int TURN[9] = { 0, 0, 4, 2, 6, 5, 1, 7, 3 }; const int k = *(WORD*)p->value; if (k >= 2 && k <= 8 && ImageRotateFlip(im, TURN[k])) return false; } }
        UINT W = 0, H = 0; GetImageWidth(im, &W); GetImageHeight(im, &H); if (!W || !H || W > 40000 || H > 40000) return false; const Rc rc = { 0, 0, (int)W, (int)H }; Bits d = {}; if (BitmapLockBits(im, &rc, 1, 0x26200A, &d)) return false;
        const float k = tmin(1.0f, (float)MOST / tmax(W, H)); const int nw = tmax(1, (int)(W * k + .5f)), nh = tmax(1, (int)(H * k + .5f)); bool ok = true;
        try {
            // each pixel is the average of those it stands for; what is see-through shows white
            std::vector<u8> o((size_t)nw * nh * 4); parFor(nh, [&](int y) { const int y0 = (int)((u64)y * H / nh), y1 = tmax(y0 + 1, (int)((u64)(y + 1) * H / nh)); for (int x = 0; x < nw; x++) { const int x0 = (int)((u64)x * W / nw), x1 = tmax(x0 + 1, (int)((u64)(x + 1) * W / nw)); u32 s[3] = {}, m = 0; for (int j = y0; j < y1; j++) { const u8* q = (const u8*)d.scan + (ptrdiff_t)j * d.stride + x0 * 4; for (int i = x0; i < x1; i++, q += 4, m++) for (int c = 0; c < 3; c++) s[c] += (q[2 - c] * q[3] + 255 * (255 - q[3]) + 127) / 255; } u8* t = &o[((size_t)y * nw + x) * 4]; for (int c = 0; c < 3; c++) t[c] = (u8)((s[c] + m / 2) / m); t[3] = 255; } });
            px = std::move(o);
        } catch (const std::bad_alloc&) { ok = false; }
        BitmapUnlockBits(im, &d); if (!ok) return false; w = nw; h = nh; fullW = (int)W; fullH = (int)H; const char* s = strrchr(path, '\\'); const char* f = strrchr(path, '/'); name = tmax(s, f) ? tmax(s, f) + 1 : path; return true;
    }
};

// ---- which tubes make a color --------------------------------------------------------------------------------------------
// Tries whole numbers of parts of up to four tubes, with the same optics as the paint itself. It starts from every single tube and
// every pair, keeps the best few dozen, and changes them a part at a time until nothing gets better.
struct Recipe { int n = 0; int pig[4] = {}, parts[4] = {}; RGB is = {}; float off = 1; };
struct Mixer {
    static const int KEEP = 36, TOTAL = 24; int type; float med; Mixer(int t, float m = 0) : type(t), med(m) {}
    // How a coat looks once its water is gone; the same sums as in App::recipe, common.glsl and resolve.comp. Where there is too little
    // binder to fill the space between the grains, air gets in, and the paint turns out lighter and duller.
    RGB color(const Recipe& r) const {
        const PaintType& T = TYPE[type]; float t = 0, fill = 0; for (int i = 0; i < r.n; i++) { t += r.parts[i]; fill += r.parts[i] * PIG[r.pig[i]].fill; } fill /= t; const float pig = T.tube.pig * fill, rest = (1 - pig) / (1 - T.tube.pig);
        const float oil = T.tube.oil * rest + T.medium.oil * med, poly = T.tube.poly * rest + T.medium.poly * med, gum = T.tube.gum * rest + T.medium.gum * med, liq = oil + poly + gum, air = tmax(0.0f, pig / .52f - pig - liq), all = liq + air + 1e-5f, nm = (oil * 1.48f + poly * 1.49f + gum * 1.47f + air + 1e-5f) / all;
        // gum never closes the surface the way oil and acrylic do
        const float por = tmax(clampv(air / all * 1.6f, 0.0f, 1.0f), gum > oil + poly ? .5f : 0.0f), um = 38 * fill, yellow = um * oil / pig; float S = 0, K[8] = { yellow * .0012f, yellow * .0005f, yellow * .0001f };
        for (int i = 0; i < r.n; i++) { const Pigment& p = PIG[r.pig[i]]; const float u = 38 * p.fill * r.parts[i] / t; S += u * scatters(r.pig[i], nm); for (int b = 0; b < 8; b++) K[b] += u * p.K[b]; } return filmColor(K, S, .8f, .52f * (1 - por), .022f * por);
    }
    // simple mixes win when the difference cannot be seen, and so do tubes whose memory is already there
    struct Try { Recipe r; float cost; u64 key; };
    Recipe find(RGB want, bool rare) const {
        const Lab w = oklab(want); std::vector<Try> best, next; auto add = [&](std::vector<Try>& to, Recipe r) {
            for (int i = 1; i < r.n; i++) for (int j = i; j > 0 && r.pig[j] < r.pig[j - 1]; j--) { std::swap(r.pig[j], r.pig[j - 1]); std::swap(r.parts[j], r.parts[j - 1]); } int t = 0; for (int i = 0; i < r.n; i++) t += r.parts[i]; if (t > TOTAL) return;
            Try q; q.key = 0; float c = .0035f * (r.n - 1) + .0002f * t; for (int i = 0; i < r.n; i++) { q.key = q.key << 11 | (u64)(r.pig[i] + 1) << 5 | (u64)r.parts[i]; if (r.pig[i] >= NBASE && !rare) c += .006f; } r.is = color(r); r.off = apartLab(oklab(r.is), w); q.r = r; q.cost = c + r.off; to.push_back(q); };
        auto trim = [&](std::vector<Try>& v) { std::sort(v.begin(), v.end(), [](const Try& p, const Try& q) { return p.cost != q.cost ? p.cost < q.cost : p.key < q.key; }); v.erase(std::unique(v.begin(), v.end(), [](const Try& p, const Try& q) { return p.key == q.key; }), v.end()); if (v.size() > KEEP) v.resize(KEEP); };
        static const int A[9] = { 1, 1, 1, 1, 2, 4, 8, 16, 1 }, B[9] = { 1, 2, 4, 8, 1, 1, 1, 1, 16 }; for (int i = 0; i < 32; i++) { Recipe r; r.n = 1; r.pig[0] = i; r.parts[0] = 1; add(best, r); for (int j = 0; j < i; j++) for (int k = 0; k < 9; k++) { r.n = 2; r.pig[0] = i; r.pig[1] = j; r.parts[0] = A[k]; r.parts[1] = B[k]; add(best, r); } } trim(best);
        for (int turn = 0, idle = 0; turn < 24 && idle < 2; turn++) {
            const float had = best[0].cost; next = best; for (const Try& t : best) {
                const Recipe& r = t.r; for (int i = 0; i < r.n; i++) { Recipe q = r; q.parts[i]++; add(next, q); if (r.parts[i] > 1) { q = r; q.parts[i]--; add(next, q); } else if (r.n > 1) { q = r; for (int j = i; j + 1 < r.n; j++) { q.pig[j] = q.pig[j + 1]; q.parts[j] = q.parts[j + 1]; } q.n--; add(next, q); } }
                Recipe q = r; for (int i = 0; i < r.n; i++) q.parts[i] *= 2; add(next, q); if (r.n < 4) for (int i = 0; i < 32; i++) { bool in = false; for (int j = 0; j < r.n; j++) in |= r.pig[j] == i; if (in) continue; q = r; q.pig[r.n] = i; q.parts[r.n] = 1; q.n++; add(next, q); }
            }
            trim(next); best = next; idle = best[0].cost < had - 1e-5f ? 0 : idle + 1;
        }
        // 2 and 4 parts are the same as 1 and 2; the most of what is needed comes first
        Recipe r = best[0].r; int g = 0; for (int i = 0; i < r.n; i++) { int a = r.parts[i], b = g; while (b) { const int c = a % b; a = b; b = c; } g = a; } for (int i = 0; i < r.n; i++) r.parts[i] /= tmax(1, g); for (int i = 1; i < r.n; i++) for (int j = i; j > 0 && r.parts[j] > r.parts[j - 1]; j--) { std::swap(r.pig[j], r.pig[j - 1]); std::swap(r.parts[j], r.parts[j - 1]); } return r;
    }
};
