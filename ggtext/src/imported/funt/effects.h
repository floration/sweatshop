#pragma once
#include "img.h"
#include "font.h"

typedef void (*FxFn)(Image&, Rng&);
struct Effect { const char* name; const char* blurb; FxFn fn; bool original; };

/* ================================================================ shared helpers */

static int minDim(const Image& im) { return std::min(im.w, im.h); }

static void adjustImg(Image& im, float satk, float con, float bri) {
    for (auto& c : im.p) {
        float r = CR(c) / 255.f, g = CG(c) / 255.f, b = CB(c) / 255.f;
        float l = .299f * r + .587f * g + .114f * b;
        r = l + (r - l) * satk; g = l + (g - l) * satk; b = l + (b - l) * satk;
        r = (r - .5f) * con + .5f + bri; g = (g - .5f) * con + .5f + bri; b = (b - .5f) * con + .5f + bri;
        c = rgbf(r, g, b);
    }
}
static void sharpenImg(Image& im, float amt) {
    Image b = im; blur(b, 1, 1);
    for (size_t i = 0; i < im.p.size(); i++) {
        uint32_t c = im.p[i], d = b.p[i];
        im.p[i] = rgb((int)(CR(c) + (CR(c) - CR(d)) * amt), (int)(CG(c) + (CG(c) - CG(d)) * amt), (int)(CB(c) + (CB(c) - CB(d)) * amt));
    }
}
static void addNoise(Image& im, Rng& R, float amt, bool mono) {
    for (auto& c : im.p) {
        if (mono) { int n = (int)R.r(-amt, amt); c = rgb(CR(c) + n, CG(c) + n, CB(c) + n); }
        else c = rgb(CR(c) + (int)R.r(-amt, amt), CG(c) + (int)R.r(-amt, amt), CB(c) + (int)R.r(-amt, amt));
    }
}
static void bulgeAt(Image& im, float cx, float cy, float rad, float s) {
    Image src = im;
    int x0 = std::max(0, (int)(cx - rad)), x1 = std::min(im.w - 1, (int)(cx + rad));
    int y0 = std::max(0, (int)(cy - rad)), y1 = std::min(im.h - 1, (int)(cy + rad));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy) / rad;
            if (d >= 1) continue;
            float k = powf(d, s - 1);
            im(x, y) = sampleBil(src, cx + dx * k, cy + dy * k);
        }
}
static void vignette(Image& im, float strength, float start = .45f) {
    float cx = im.w * .5f, cy = im.h * .5f, md = sqrtf(cx * cx + cy * cy);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) / md;
            im(x, y) = mulc(im(x, y), 1 - strength * smoothstep(start, 1.f, d));
        }
}
static uint32_t gradMap(const uint32_t* stops, int n, float t) {
    t = sat(t) * (n - 1);
    int i = std::min(n - 2, (int)t);
    return mixc(stops[i], stops[i + 1], t - i);
}
static float regionVar(const std::vector<float>& L, int w, int x0, int y0, int bw, int bh) {
    double s = 0, s2 = 0; int n = 0;
    for (int y = y0; y < y0 + bh; y += 2)
        for (int x = x0; x < x0 + bw; x += 2) { float v = L[(size_t)y * w + x]; s += v; s2 += v * v; n++; }
    if (!n) return 0;
    s /= n;
    return (float)(s2 / n - s * s);
}
static void pixelateRect(Image& im, int x0, int y0, int x1, int y1, int m) {
    x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(im.w, x1); y1 = std::min(im.h, y1);
    for (int by = y0; by < y1; by += m)
        for (int bx = x0; bx < x1; bx += m) {
            int r = 0, g = 0, b = 0, n = 0;
            for (int y = by; y < std::min(y1, by + m); y++) for (int x = bx; x < std::min(x1, bx + m); x++) { uint32_t c = im(x, y); r += CR(c); g += CG(c); b += CB(c); n++; }
            if (!n) continue;
            fillRect(im, bx, by, std::min(m, x1 - bx), std::min(m, y1 - by), rgb(r / n, g / n, b / n));
        }
}
static uint32_t avgRect(const Image& im, int x0, int y0, int w, int h) {
    int r = 0, g = 0, b = 0, n = 0;
    int stp = std::max(1, std::min(w, h) / 6);
    for (int y = y0; y < y0 + h; y += stp)
        for (int x = x0; x < x0 + w; x += stp) { uint32_t c = im.get(x, y); r += CR(c); g += CG(c); b += CB(c); n++; }
    if (!n) return im.get(x0, y0);
    return rgb(r / n, g / n, b / n);
}

static void jpegCrunch(Image& im, float q) {
    static float C[8][8]; static bool init = false;
    if (!init) { for (int u = 0; u < 8; u++) for (int x = 0; x < 8; x++) C[u][x] = (u == 0 ? sqrtf(1 / 8.f) : sqrtf(2 / 8.f)) * cosf((2 * x + 1) * u * PI_F / 16); init = true; }
    int W = im.w, H = im.h;
    std::vector<float> Y((size_t)W * H), Cb((size_t)W * H), Cr((size_t)W * H);
    for (size_t i = 0; i < im.p.size(); i++) {
        float r = (float)CR(im.p[i]), g = (float)CG(im.p[i]), b = (float)CB(im.p[i]);
        Y[i] = .299f * r + .587f * g + .114f * b - 128; Cb[i] = -.1687f * r - .3313f * g + .5f * b; Cr[i] = .5f * r - .4187f * g - .0813f * b;
    }
    for (int y = 0; y < H; y += 2)
        for (int x = 0; x < W; x += 2) {
            float sb = 0, sr = 0; int n = 0;
            for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) if (x + dx < W && y + dy < H) { size_t j = (size_t)(y + dy) * W + x + dx; sb += Cb[j]; sr += Cr[j]; n++; }
            for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) if (x + dx < W && y + dy < H) { size_t j = (size_t)(y + dy) * W + x + dx; Cb[j] = sb / n; Cr[j] = sr / n; }
        }
    auto proc = [&](std::vector<float>& ch, float qs) {
        float blk[8][8], tmp[8][8], F[8][8];
        for (int by = 0; by < H; by += 8)
            for (int bx = 0; bx < W; bx += 8) {
                for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) blk[i][j] = ch[(size_t)std::min(by + i, H - 1) * W + std::min(bx + j, W - 1)];
                for (int i = 0; i < 8; i++) for (int u = 0; u < 8; u++) { float s = 0; for (int x = 0; x < 8; x++) s += C[u][x] * blk[i][x]; tmp[i][u] = s; }
                for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) { float s = 0; for (int i = 0; i < 8; i++) s += C[v][i] * tmp[i][u]; F[v][u] = s; }
                for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) { float Q = qs * (1 + (u + v) * 1.5f); F[v][u] = roundf(F[v][u] / Q) * Q; }
                for (int i = 0; i < 8; i++) for (int u = 0; u < 8; u++) { float s = 0; for (int v = 0; v < 8; v++) s += C[v][i] * F[v][u]; tmp[i][u] = s; }
                for (int i = 0; i < 8; i++) for (int x = 0; x < 8; x++) {
                    float s = 0; for (int u = 0; u < 8; u++) s += C[u][x] * tmp[i][u];
                    if (by + i < H && bx + x < W) ch[(size_t)(by + i) * W + bx + x] = s;
                }
            }
    };
    proc(Y, q); proc(Cb, q * 1.6f); proc(Cr, q * 1.6f);
    for (size_t i = 0; i < im.p.size(); i++) {
        float y = Y[i] + 128;
        im.p[i] = rgb((int)(y + 1.402f * Cr[i]), (int)(y - .34414f * Cb[i] - .71414f * Cr[i]), (int)(y + 1.772f * Cb[i]));
    }
}

static std::vector<std::string> wrapWords(const std::string& s, int maxChars) {
    std::vector<std::string> out; std::string line, word;
    auto flush = [&]() { if (word.empty()) return; if (!line.empty() && (int)(line.size() + 1 + word.size()) > maxChars) { out.push_back(line); line.clear(); } if (!line.empty()) line += ' '; line += word; word.clear(); };
    for (char c : s) { if (c == ' ') flush(); else word += c; }
    flush();
    if (!line.empty()) out.push_back(line);
    return out;
}

/* ================================================================ the effects */

static void fxDeepFry(Image& im, Rng& R) {
    adjustImg(im, 2.6f, 1.7f, .06f);
    for (auto& c : im.p) c = rgb((int)(CR(c) * 1.15f + 10), CG(c), (int)(CB(c) * .7f));
    sharpenImg(im, 2.5f);
    jpegCrunch(im, R.r(28, 45));
    addNoise(im, R, 28, false);
    int md = minDim(im);
    int flares = R.i(2, 4);
    for (int f = 0; f < flares; f++) {
        float cx = R.r(.15f, .85f) * im.w, cy = R.r(.15f, .6f) * im.h, rad = md * R.r(.05f, .1f), ray = md * R.r(.25f, .45f);
        int x0 = std::max(0, (int)(cx - ray)), x1 = std::min(im.w - 1, (int)(cx + ray)), y0 = std::max(0, (int)(cy - ray)), y1 = std::min(im.h - 1, (int)(cy + ray));
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                float dx = fabsf(x - cx), dy = fabsf(y - cy), d = sqrtf(dx * dx + dy * dy);
                float g = expf(-d / rad * 2.2f) * 1.5f + expf(-dy / (md * .006f)) * expf(-dx / ray * 3) + expf(-dx / (md * .006f)) * expf(-dy / ray * 3);
                g = sat(g);
                if (g > .01f) im(x, y) = mixc(im(x, y), rgb(255, 250, 220), g);
            }
    }
    bulgeAt(im, R.r(.3f, .7f) * im.w, R.r(.3f, .7f) * im.h, md * R.r(.2f, .35f), 1.9f);
    jpegCrunch(im, 22);
}

static void fxPixelSort(Image& im, Rng& R) {
    bool vert = R.chance(.6f);
    float lo = R.r(.12f, .35f), hi = R.r(.62f, .9f);
    bool desc = R.chance(.5f);
    int lines = vert ? im.w : im.h, len = vert ? im.h : im.w;
    std::vector<uint32_t> buf(len);
    std::vector<std::pair<float, uint32_t>> span;
    for (int l = 0; l < lines; l++) {
        for (int i = 0; i < len; i++) buf[i] = vert ? im(l, i) : im(i, l);
        int i = 0;
        while (i < len) {
            float v = lumc(buf[i]);
            if (v < lo || v > hi) { i++; continue; }
            int j = i;
            span.clear();
            while (j < len) { float u = lumc(buf[j]); if (u < lo || u > hi) break; span.push_back({u, buf[j]}); j++; }
            std::sort(span.begin(), span.end(), [&](const std::pair<float, uint32_t>& a, const std::pair<float, uint32_t>& b) { return desc ? a.first > b.first : a.first < b.first; });
            for (int k = i; k < j; k++) buf[k] = span[k - i].second;
            i = j;
        }
        for (int k = 0; k < len; k++) { if (vert) im(l, k) = buf[k]; else im(k, l) = buf[k]; }
    }
}

static void fxHeavyDarkness(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    int w = im.w, h = im.h;
    int iters = R.i(6, 12);
    float pf = R.r(.55f, .8f);
    for (int it = 0; it < iters; it++)
        for (int y = 0; y < h - 1; y++)
            for (int xx = 0; xx < w; xx++) {
                int x = (it & 1) ? w - 1 - xx : xx;
                size_t a = (size_t)y * w + x;
                int bx = x;
                float pick = R.f();
                if (pick > pf) { bx = x + (pick > (1 + pf) * .5f ? 1 : -1); if (bx < 0 || bx >= w) continue; }
                size_t b = (size_t)(y + 1) * w + bx;
                if (L[a] + .03f < L[b]) { std::swap(L[a], L[b]); std::swap(im.p[a], im.p[b]); }
            }
}

static void fxTeletext(Image& im, Rng& R) {
    static const uint32_t pal8[8] = {0xFF000000, 0xFFFF0000, 0xFF00FF00, 0xFFFFFF00, 0xFF0000FF, 0xFFFF00FF, 0xFF00FFFF, 0xFFFFFFFF};
    std::vector<uint32_t> pal(pal8, pal8 + 8);
    Image src = im; adjustImg(src, 1.6f, 1.3f, 0);
    float cw = im.w / 40.f, ch = cw * 1.25f;
    int rows = std::max(1, (int)(im.h / ch));
    ch = (float)im.h / rows;
    im = Image(im.w, im.h, 0xFF000000);
    for (int ry = 1; ry < rows; ry++)
        for (int cx = 0; cx < 40; cx++) {
            int idx[6], cnt[8] = {0};
            float sw = cw / 2, sh = ch / 3;
            for (int s = 0; s < 6; s++) {
                int sx = (int)(cx * cw + (s & 1) * sw), sy = (int)(ry * ch + (s >> 1) * sh);
                idx[s] = nearestIdx(pal, avgRect(src, sx, sy, std::max(1, (int)sw), std::max(1, (int)sh)));
                cnt[idx[s]]++;
            }
            int a = 0, b = 0;
            for (int k = 1; k < 8; k++) if (cnt[k] > cnt[a]) a = k;
            b = a == 0 ? 1 : 0;
            for (int k = 0; k < 8; k++) if (k != a && cnt[k] > cnt[b]) b = k;
            if (cnt[b] == 0) b = a;
            for (int s = 0; s < 6; s++) {
                int pick = dist2c(pal[idx[s]], pal[a]) <= dist2c(pal[idx[s]], pal[b]) ? a : b;
                int x0 = (int)(cx * cw + (s & 1) * sw), y0 = (int)(ry * ch + (s >> 1) * sh);
                int x1 = (int)(cx * cw + ((s & 1) + 1) * sw), y1 = (int)(ry * ch + ((s >> 1) + 1) * sh);
                fillRect(im, x0, y0, x1 - x0, y1 - y0, pal[pick]);
            }
        }
    const char* hdr = "P888 FUNTFAX 888 MON 14 DEC 12:00/00";
    int sc = std::max(1, (int)(ch / 9));
    sc = std::min(sc, fitScale(hdr, im.w - 8, sc));
    drawText(im, 4, (int)((ch - 7 * sc) / 2), hdr, sc, 0xFFFFFF00);
    (void)R;
}

static void fxCrossStitch(Image& im, Rng& R) {
    Image src = im;
    auto pal = kmeans(src, 12, R);
    int s = std::max(6, im.w / 70);
    uint32_t fabric = rgb(240, 234, 218);
    im = Image(im.w, im.h, fabric);
    for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) if ((x % s) < std::max(1, s / 6) && (y % s) < std::max(1, s / 6)) im(x, y) = rgb(205, 196, 176);
    float th = s * .34f;
    for (int cy = 0; cy * s < im.h; cy++)
        for (int cx = 0; cx * s < im.w; cx++) {
            uint32_t c = pal[nearestIdx(pal, avgRect(src, cx * s, cy * s, s, s))];
            if (lumc(c) > .9f && R.chance(.85f)) continue;
            float x0 = cx * s + 1.5f, y0 = cy * s + 1.5f, x1 = cx * s + s - 1.5f, y1 = cy * s + s - 1.5f;
            drawLine(im, x0, y1, x1, y0, th, mulc(c, .7f));
            drawLine(im, x0, y1, x1, y0, th * .55f, c);
            drawLine(im, x0, y0, x1, y1, th, mulc(c, .7f));
            drawLine(im, x0, y0, x1, y1, th * .55f, mixc(c, 0xFFFFFFFF, .15f));
        }
}

static void fxStainedGlass(Image& im, Rng& R) {
    Image src = im;
    int g = std::max(12, im.w / 22);
    int gw = im.w / g + 2, gh = im.h / g + 2;
    std::vector<float> sx(gw * gh), sy(gw * gh);
    for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) { sx[j * gw + i] = (i + R.r(.1f, .9f)) * g; sy[j * gw + i] = (j + R.r(.1f, .9f)) * g; }
    std::vector<int> id(im.p.size());
    std::vector<float> edge(im.p.size());
    std::vector<long long> ar(gw * gh), ag(gw * gh), ab(gw * gh), an(gw * gh);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            int gi = x / g, gj = y / g;
            float d1 = 1e9f, d2 = 1e9f; int b1 = 0;
            for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
                int i = gi + di, j = gj + dj;
                if (i < 0 || j < 0 || i >= gw || j >= gh) continue;
                float dx = sx[j * gw + i] - x, dy = sy[j * gw + i] - y, d = dx * dx + dy * dy;
                if (d < d1) { d2 = d1; d1 = d; b1 = j * gw + i; } else if (d < d2) d2 = d;
            }
            size_t k = (size_t)y * im.w + x;
            id[k] = b1; edge[k] = sqrtf(d2) - sqrtf(d1);
            uint32_t c = src.p[k]; ar[b1] += CR(c); ag[b1] += CG(c); ab[b1] += CB(c); an[b1]++;
        }
    std::vector<uint32_t> cc(gw * gh);
    for (int i = 0; i < gw * gh; i++) {
        if (!an[i]) continue;
        uint32_t c = rgb((int)(ar[i] / an[i]), (int)(ag[i] / an[i]), (int)(ab[i] / an[i]));
        float h, s, v; rgb2hsv(c, h, s, v);
        cc[i] = hsv2rgb(h + R.r(-.02f, .02f), std::min(1.f, s * 1.6f + .15f), std::min(1.f, v * R.r(.85f, 1.15f) + .05f));
    }
    Noise N(R.i(1, 99999));
    float lead = std::max(2.f, g * .12f);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            size_t k = (size_t)y * im.w + x;
            float e = edge[k];
            if (e < lead) { float sh = .12f + .1f * (1 - e / lead); im.p[k] = rgbf(sh, sh, sh * 1.1f); continue; }
            float tex = .85f + .3f * N.fbm(x * .05f, y * .05f, 3);
            float glow = 1.15f - .35f * (float)y / im.h;
            im.p[k] = mulc(cc[id[k]], tex * glow);
            if (e < lead + 1.5f) im.p[k] = mixc(im.p[k], 0xFFFFFFFF, .25f);
        }
}

static void fxGooglyEyes(Image& im, Rng& R) {
    int md = minDim(im);
    int pairs = R.i(1, 4);
    for (int p = 0; p < pairs; p++) {
        float rad = md * R.r(.05f, .11f);
        if (pairs == 1) rad *= 1.6f;
        float cx = R.r(.2f, .8f) * im.w, cy = R.r(.2f, .75f) * im.h;
        for (int e = 0; e < 2; e++) {
            float ex = cx + (e ? 1 : -1) * rad * 1.08f, ey = cy + (e ? R.r(-.2f, .2f) * rad : 0);
            float er = rad * R.r(.9f, 1.1f);
            fillCircle(im, ex + er * .1f, ey + er * .14f, er, 0xFF000000, .35f);
            fillCircle(im, ex, ey, er, 0xFF101010);
            fillCircle(im, ex, ey, er * .9f, 0xFFF8F8F4);
            fillCircle(im, ex - er * .25f, ey - er * .3f, er * .45f, 0xFFFFFFFF, .7f);
            float a = PI_F * .5f + R.r(-1.3f, 1.3f);
            float pr = er * R.r(.42f, .55f), off = er * .9f - pr;
            float px = ex + cosf(a) * off, py = ey + sinf(a) * off;
            fillCircle(im, px, py, pr, 0xFF050505);
            fillCircle(im, px - pr * .35f, py - pr * .35f, pr * .22f, 0xFFFFFFFF, .9f);
        }
    }
}

static void fxKnitwear(Image& im, Rng& R) {
    Image src = im; blur(src, 1, 1);
    auto pal = kmeans(src, 6, R);
    int s = std::max(8, im.w / 55);
    int sh = (int)(s * .8f);
    im = Image(im.w, im.h, 0xFF140C10);
    for (int cy = -1; cy * sh < im.h + s; cy++)
        for (int cx = 0; cx * s < im.w; cx++) {
            float x = cx * s + s * .5f, y = cy * sh + sh * .5f;
            uint32_t c = pal[nearestIdx(pal, src.get((int)x, (int)y))];
            for (int side = 0; side < 2; side++) {
                float sx = x + (side ? 1 : -1) * s * .23f, ang = (side ? -1 : 1) * .6f;
                fillEllipse(im, sx, y, s * .22f, s * .55f, ang, mulc(c, .55f));
                fillEllipse(im, sx, y - s * .04f, s * .17f, s * .47f, ang, c);
                fillEllipse(im, sx + (side ? 1 : -1) * s * .03f, y - s * .18f, s * .06f, s * .2f, ang, mixc(c, 0xFFFFFFFF, .3f), .6f);
            }
        }
    addNoise(im, R, 8, true);
}

static void fxBrickify(Image& im, Rng& R) {
    static const uint32_t lego[] = {0xFFF4F4F4, 0xFF1B1B1B, 0xFFC4281C, 0xFF0D69AC, 0xFFF5CD2F, 0xFF287F47, 0xFFDA8541, 0xFF6B3F22, 0xFFA0A5A9,
                                    0xFF6C6E68, 0xFFE4ADC8, 0xFF923978, 0xFF7BBEDF, 0xFFA4BD47, 0xFFD9BB7B, 0xFF5B1C0C, 0xFF00456E, 0xFF4B974B};
    std::vector<uint32_t> pal(lego, lego + sizeof(lego) / 4);
    Image src = im;
    int s = std::max(8, im.w / 48);
    float b = std::max(1.f, s / 10.f);
    for (int cy = 0; cy * s < im.h; cy++)
        for (int cx = 0; cx * s < im.w; cx++) {
            uint32_t c = pal[nearestIdx(pal, avgRect(src, cx * s, cy * s, s, s))];
            int x0 = cx * s, y0 = cy * s;
            fillRect(im, x0, y0, s, s, c);
            fillRect(im, x0, y0, s, (int)b, mixc(c, 0xFFFFFFFF, .3f));
            fillRect(im, x0, y0, (int)b, s, mixc(c, 0xFFFFFFFF, .2f));
            fillRect(im, x0, y0 + s - (int)b, s, (int)b, mulc(c, .6f));
            fillRect(im, x0 + s - (int)b, y0, (int)b, s, mulc(c, .7f));
            float mx = x0 + s * .5f, my = y0 + s * .5f, sr = s * .3f;
            fillCircle(im, mx + s * .06f, my + s * .08f, sr, mulc(c, .55f));
            fillCircle(im, mx, my, sr, mixc(c, 0xFFFFFFFF, .08f));
            fillCircle(im, mx - sr * .3f, my - sr * .3f, sr * .35f, 0xFFFFFFFF, .35f);
        }
    (void)R;
}

static void fxLittlePlanet(Image& im, Rng& R) {
    Image src = im;
    float cx = im.w * .5f, cy = im.h * .5f, Rr = minDim(im) * .5f * R.r(.85f, 1.05f);
    float spin = R.r(0, 1);
    im = warpImg(src, im.w, im.h, [&](float x, float y, float& sx, float& sy) {
        float dx = x - cx, dy = y - cy;
        float rr = sqrtf(dx * dx + dy * dy) / Rr;
        float a = atan2f(dy, dx) / (2 * PI_F) + spin;
        a -= floorf(a);
        sx = a * (src.w - 1);
        sy = (src.h - 1) * (1 - powf(rr, .8f));
    });
}

static void fxKuwahara(Image& im, Rng& R) {
    int w = im.w, h = im.h, k = std::max(3, im.w / 170);
    size_t W1 = w + 1;
    std::vector<long long> SR(W1 * (h + 1)), SG(W1 * (h + 1)), SB(W1 * (h + 1)), SL(W1 * (h + 1)), SL2(W1 * (h + 1));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint32_t c = im(x, y);
            long long l = (CR(c) * 77 + CG(c) * 150 + CB(c) * 29) >> 8;
            size_t i = (y + 1) * W1 + x + 1, up = y * W1 + x + 1, lf = (y + 1) * W1 + x, ul = y * W1 + x;
            SR[i] = CR(c) + SR[up] + SR[lf] - SR[ul];
            SG[i] = CG(c) + SG[up] + SG[lf] - SG[ul];
            SB[i] = CB(c) + SB[up] + SB[lf] - SB[ul];
            SL[i] = l + SL[up] + SL[lf] - SL[ul];
            SL2[i] = l * l + SL2[up] + SL2[lf] - SL2[ul];
        }
    auto box = [&](const std::vector<long long>& S, int x0, int y0, int x1, int y1) { return S[(y1 + 1) * W1 + x1 + 1] - S[y0 * W1 + x1 + 1] - S[(y1 + 1) * W1 + x0] + S[y0 * W1 + x0]; };
    Image out(w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int qx[4][2] = {{x - k, x}, {x, x + k}, {x - k, x}, {x, x + k}};
            int qy[4][2] = {{y - k, y}, {y - k, y}, {y, y + k}, {y, y + k}};
            double best = 1e30; uint32_t bc = 0;
            for (int q = 0; q < 4; q++) {
                int x0 = std::max(0, qx[q][0]), x1 = std::min(w - 1, qx[q][1]), y0 = std::max(0, qy[q][0]), y1 = std::min(h - 1, qy[q][1]);
                double n = (double)(x1 - x0 + 1) * (y1 - y0 + 1);
                double m = box(SL, x0, y0, x1, y1) / n, v = box(SL2, x0, y0, x1, y1) / n - m * m;
                if (v < best) { best = v; bc = rgb((int)(box(SR, x0, y0, x1, y1) / n), (int)(box(SG, x0, y0, x1, y1) / n), (int)(box(SB, x0, y0, x1, y1) / n)); }
            }
            out(x, y) = bc;
        }
    im = out;
    adjustImg(im, 1.35f, 1.1f, 0);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float weave = (((x / 2) & 1) ^ ((y / 2) & 1)) ? .96f : 1.02f;
            im(x, y) = mulc(im(x, y), weave * (.94f + .12f * N.v(x * .3f, y * .02f)));
        }
}

static void fxThermal(Image& im, Rng& R) {
    static const uint32_t iron[] = {0xFF000010, 0xFF20008A, 0xFF9A0A8F, 0xFFE0352F, 0xFFF98D0B, 0xFFFDE14A, 0xFFFFFFF0};
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, std::max(1, im.w / 300), 2);
    bool inv = R.chance(.3f);
    for (size_t i = 0; i < L.size(); i++) im.p[i] = gradMap(iron, 7, inv ? 1 - L[i] : L[i]);
    int md = minDim(im), sc = std::max(1, md / 220);
    float cx = im.w * .5f, cy = im.h * .5f, cr = md * .05f;
    drawLine(im, cx - cr * 2, cy, cx - cr * .5f, cy, (float)sc, 0xFFFFFFFF);
    drawLine(im, cx + cr * .5f, cy, cx + cr * 2, cy, (float)sc, 0xFFFFFFFF);
    drawLine(im, cx, cy - cr * 2, cx, cy - cr * .5f, (float)sc, 0xFFFFFFFF);
    drawLine(im, cx, cy + cr * .5f, cx, cy + cr * 2, (float)sc, 0xFFFFFFFF);
    char buf[32];
    float t = inv ? 1 - L[(size_t)(cy)*im.w + (int)cx] : L[(size_t)(cy)*im.w + (int)cx];
    snprintf(buf, sizeof buf, "%.1f C", 12.f + t * 30.f + R.r(0, .9f));
    drawText(im, (int)(cx + cr * 1.2f), (int)(cy + cr * 1.2f), buf, sc * 2, 0xFFFFFFFF, true);
    int bw = std::max(6, im.w / 30), bx = im.w - bw * 2, by0 = im.h / 6, by1 = im.h * 5 / 6;
    for (int y = by0; y < by1; y++) fillRect(im, bx, y, bw, 1, gradMap(iron, 7, 1 - (float)(y - by0) / (by1 - by0)));
    snprintf(buf, sizeof buf, "%.1f", 42.f + R.r(0, 3));
    drawText(im, bx - textWidth(buf, sc) - 4 * sc, by0, buf, sc, 0xFFFFFFFF);
    snprintf(buf, sizeof buf, "%.1f", 12.f - R.r(0, 3));
    drawText(im, bx - textWidth(buf, sc) - 4 * sc, by1 - 7 * sc, buf, sc, 0xFFFFFFFF);
}

static void fxNightVision(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    std::vector<float> B = L;
    for (auto& v : B) v = std::max(0.f, v - .6f) * 2.5f;
    blurF(B, im.w, im.h, std::max(2, im.w / 80), 2);
    float cx1 = im.w * .34f, cx2 = im.w * .66f, cy = im.h * .5f, rr = std::min(im.w * .36f, im.h * .56f);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            size_t i = (size_t)y * im.w + x;
            float l = powf(L[i], .7f) * 1.25f + B[i] + R.r(-.12f, .12f);
            if (y & 1) l *= .82f;
            float d = std::min(sqrtf((x - cx1) * (x - cx1) + (y - cy) * (y - cy)), sqrtf((x - cx2) * (x - cx2) + (y - cy) * (y - cy)));
            float m = 1 - smoothstep(rr * .8f, rr, d);
            l *= m * (1 - .35f * smoothstep(rr * .3f, rr, d));
            im.p[i] = rgbf(l * .25f, l * 1.05f, l * .3f);
        }
    int sc = std::max(1, minDim(im) / 200);
    fillCircle(im, im.w * .2f, im.h * .2f, 4.f * sc, 0xFFFF2020);
    drawText(im, (int)(im.w * .2f + 8 * sc), (int)(im.h * .2f - 3.5f * sc), "REC", sc, 0xFFB0FFB0);
    const char* msg = R.chance(.5f) ? "MOTION DETECTED" : "ANOMALY: PROBABLY A GHOST";
    drawTextCentered(im, im.w / 2, (int)(im.h * .78f), msg, sc, 0xFFB0FFB0);
}

static void fxGameBoy(Image& im, Rng& R) {
    std::vector<uint32_t> pal = {0xFF0F380F, 0xFF306230, 0xFF8BAC0F, 0xFF9BBC0F};
    int tw = std::min(im.w, 160), th = std::max(1, im.h * tw / im.w);
    Image s = resizeImg(im, tw, th);
    adjustImg(s, 1, 1.3f, 0);
    for (int y = 0; y < th; y++)
        for (int x = 0; x < tw; x++) {
            float l = lumc(s(x, y)) + ((kBayer4[(y & 3) * 4 + (x & 3)] + .5f) / 16.f - .5f) * .33f;
            s(x, y) = pal[clampi((int)(l * 4), 0, 3)];
        }
    im = resizeNearest(s, im.w, im.h);
    (void)R;
}

static void fxFax(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    int fw = std::max(1, W / 2), fh = std::max(1, H / 2);
    Image s = resizeImg(im, fw, fh);
    adjustImg(s, 0, 1.6f, .05f);
    ditherFS(s, {0xFF000000, 0xFFFFFFFF});
    Image out(W, H);
    float drift = 0, drate = R.r(-.04f, .04f);
    int sy = 0; float acc = 0;
    uint32_t ink = rgb(35, 32, 40);
    for (int y = 0; y < H; y++) {
        acc += (float)fh / H;
        if (acc >= 1) { acc -= 1; sy++; if (R.chance(.015f)) sy += R.i(1, 3); if (R.chance(.015f)) sy -= 1; }
        sy = clampi(sy, 0, fh - 1);
        drift += drate;
        if (R.chance(.004f)) drift += R.r(-6, 6);
        float fade = .75f + .25f * (float)y / H;
        for (int x = 0; x < W; x++) {
            int sx = clampi((int)((x + drift) * fw / W), 0, fw - 1);
            float ex = fabsf((float)x / W - .5f) * 2, ey = fabsf((float)y / H - .5f) * 2;
            uint32_t paper = rgbf(.98f - ex * .05f, .96f - ex * .06f - ey * .04f, .86f - ex * .14f);
            out(x, y) = CR(s(sx, sy)) < 128 ? mixc(paper, ink, fade) : paper;
        }
    }
    for (int k = R.i(1, 3); k > 0; k--) { int x = R.i(0, W - 1); for (int y = 0; y < H; y++) out(x, y) = mixc(out(x, y), ink, .7f); }
    int sc = std::max(1, W / 420);
    fillRect(out, 0, 0, W, 11 * sc, rgb(250, 248, 236));
    char buf[96];
    snprintf(buf, sizeof buf, "FROM: 555-%04d    DEC 14 1994 %02d:%02dAM    P.01", R.i(0, 9999), R.i(1, 12), R.i(0, 59));
    drawText(out, 4 * sc, 2 * sc, buf, sc, ink);
    im = out;
}

static void fxPhotocopy(Image& im, Rng& R) {
    adjustImg(im, 0, 1.1f, 0);
    int W = im.w, H = im.h;
    for (int it = 0; it < 9; it++) {
        float a = R.r(-1.5f, 1.5f) * PI_F / 180, s = 1 + R.r(0, .02f), tx = R.r(-3, 3), ty = R.r(-3, 3);
        float ca = cosf(a), sa = sinf(a), cx = W * .5f, cy = H * .5f;
        Image src = im;
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                float dx = (x - cx - tx) / s, dy = (y - cy - ty) / s;
                float sx = cx + dx * ca - dy * sa, sy = cy + dx * sa + dy * ca;
                uint32_t c = (sx < 0 || sy < 0 || sx > W - 1 || sy > H - 1) ? 0xFFFFFFFF : sampleBil(src, sx, sy);
                float l = lumc(c);
                l = lerpf(l, smoothstep(.3f, .7f, l), .45f) + .015f;
                im(x, y) = gray(l);
            }
        for (int k = 0; k < 40; k++) fillCircle(im, R.r(0, (float)W), R.r(0, (float)H), R.r(.5f, 2.f), 0xFF000000, R.r(.3f, 1));
        if (it % 3 == 2) blur(im, 1, 1);
    }
    for (auto& c : im.p) c = mixc(c, rgb(246, 244, 238), .1f);
}

static void fxVHS(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    std::vector<float> Y(im.p.size()), I(im.p.size()), Q(im.p.size());
    for (size_t k = 0; k < im.p.size(); k++) {
        float r = CR(im.p[k]) / 255.f, g = CG(im.p[k]) / 255.f, b = CB(im.p[k]) / 255.f;
        Y[k] = .299f * r + .587f * g + .114f * b; I[k] = .596f * r - .274f * g - .322f * b; Q[k] = .211f * r - .523f * g + .312f * b;
    }
    int cr = std::max(3, W / 120), sh = std::max(2, W / 160);
    std::vector<float> I2 = I, Q2 = Q;
    for (int p = 0; p < 2; p++) {
        for (int y = 0; y < H; y++) {
            float si = 0, sq = 0; int n = 0;
            for (int x = -cr; x <= cr; x++) { int xx = clampi(x, 0, W - 1); si += I[(size_t)y * W + xx]; sq += Q[(size_t)y * W + xx]; n++; }
            for (int x = 0; x < W; x++) {
                size_t o = (size_t)y * W + std::min(W - 1, x + sh);
                I2[o] = si / n; Q2[o] = sq / n;
                int a = clampi(x + cr + 1, 0, W - 1), b = clampi(x - cr, 0, W - 1);
                si += I[(size_t)y * W + a] - I[(size_t)y * W + b]; sq += Q[(size_t)y * W + a] - Q[(size_t)y * W + b];
            }
        }
        I = I2; Q = Q2;
    }
    Image out(W, H);
    int band = (int)(H * R.r(.8f, .92f)), bh = std::max(4, H / 18);
    for (int y = 0; y < H; y++) {
        int off = R.chance(.03f) ? R.i(-2, 2) : 0;
        bool inBand = y >= band && y < band + bh;
        if (inBand) off = R.i(-W / 40, W / 25);
        for (int x = 0; x < W; x++) {
            size_t k = (size_t)y * W + clampi(x + off, 0, W - 1);
            float yy = Y[k] * .92f + .04f, ii = I[k] * .8f, qq = Q[k] * .8f;
            if (inBand && R.chance(.08f)) yy = R.r(.6f, 1);
            yy += R.r(-.03f, .03f);
            out(x, y) = rgbf(yy + .956f * ii + .621f * qq, yy - .272f * ii - .647f * qq, yy - 1.106f * ii + 1.703f * qq);
        }
    }
    im = out;
    int sc = std::max(2, H / 110);
    drawText(im, 6 * sc, 6 * sc, "PLAY >", sc, 0xFFFFFFFF, true);
    drawText(im, 6 * sc, H - 14 * sc, "SP  0:00:14", sc, 0xFFFFFFFF, true);
    const char* d = R.chance(.5f) ? "DEC.14 1997" : "AM 12:00";
    drawText(im, W - textWidth(d, sc) - 6 * sc, H - 14 * sc, d, sc, 0xFFFFFFFF, true);
}

static void fxKaleidoscope(Image& im, Rng& R) {
    Image src = im;
    int n = R.i(3, 8);
    float seg = 2 * PI_F / n, rot = R.r(0, 2 * PI_F);
    float scx = R.r(.35f, .65f) * im.w, scy = R.r(.35f, .65f) * im.h, zoom = R.r(.6f, 1.2f);
    float cx = im.w * .5f, cy = im.h * .5f;
    im = warpImg(src, im.w, im.h, [&](float x, float y, float& sx, float& sy) {
        float dx = x - cx, dy = y - cy;
        float r = sqrtf(dx * dx + dy * dy) * zoom, a = atan2f(dy, dx) + PI_F;
        int k = (int)(a / seg);
        float m = a - k * seg;
        if (k & 1) m = seg - m;
        sx = scx + r * cosf(m + rot); sy = scy + r * sinf(m + rot);
        if (sx < 0) sx = -sx;
        if (sy < 0) sy = -sy;
        if (sx > src.w - 1) sx = 2 * (src.w - 1) - sx;
        if (sy > src.h - 1) sy = 2 * (src.h - 1) - sy;
    });
}

static void fxTopo(Image& im, Rng& R) {
    static const uint32_t hyp[] = {0xFF3C6E47, 0xFF6E9F5A, 0xFFB5C98A, 0xFFE3D9A6, 0xFFD2B07A, 0xFFA9784A, 0xFF8C6650, 0xFFEFEAE6};
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, std::max(2, im.w / 90), 3);
    int bands = R.i(10, 16);
    std::vector<int> B(L.size());
    for (size_t i = 0; i < L.size(); i++) B[i] = std::min(bands - 1, (int)(L[i] * bands));
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            size_t i = (size_t)y * im.w + x;
            float gx = L[(size_t)y * im.w + std::min(im.w - 1, x + 1)] - L[(size_t)y * im.w + std::max(0, x - 1)];
            float gy = L[(size_t)std::min(im.h - 1, y + 1) * im.w + x] - L[(size_t)std::max(0, y - 1) * im.w + x];
            float shade = clampf(1 + (gx + gy) * 18, .75f, 1.2f);
            uint32_t c = mulc(gradMap(hyp, 8, (B[i] + .5f) / bands), shade);
            int b = B[i];
            bool line = (x + 1 < im.w && B[i + 1] != b) || (y + 1 < im.h && B[i + im.w] != b);
            bool idx = (b % 4 == 0) && ((x + 2 < im.w && B[i + 2] != b) || (y + 2 < im.h && B[i + 2 * im.w] != b) || line);
            if (line || idx) c = mixc(c, 0xFF5A3418, idx ? .9f : .6f);
            im.p[i] = c;
        }
    int sc = std::max(1, im.w / 500);
    for (int k = 0; k < 10; k++) {
        int x = R.i(im.w / 10, im.w * 9 / 10), y = R.i(im.h / 10, im.h * 9 / 10);
        char buf[16]; snprintf(buf, sizeof buf, "%d", B[(size_t)y * im.w + x] * 50 + 50);
        fillRect(im, x - sc, y - sc, textWidth(buf, sc) + 2 * sc, 9 * sc, im(x, y));
        drawText(im, x, y, buf, sc, 0xFF5A3418);
    }
}

static void fxRorschach(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, std::max(2, im.w / 70), 2);
    Noise N(R.i(1, 99999));
    double mean = 0; for (float v : L) mean += v; mean /= L.size();
    float th = (float)mean;
    uint32_t paper = rgb(242, 234, 214), ink = R.chance(.7f) ? rgb(22, 14, 30) : rgb(110, 14, 22);
    Image out(im.w, im.h);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            int mx = x < im.w / 2 ? x : im.w - 1 - x;
            float v = L[(size_t)y * im.w + mx] + (N.fbm(mx * .02f, y * .02f, 4) - .5f) * .35f;
            float a = 1 - smoothstep(th - .02f, th + .02f, v);
            float pn = .9f + .1f * N.v(x * .4f, y * .4f);
            out(x, y) = mixc(mulc(paper, pn), ink, a * (.85f + .15f * N.v(mx * .1f, y * .1f)));
        }
    im = out;
}

static void fxCMYK(Image& im, Rng& R) {
    Image src = im;
    float d = std::max(4.f, im.w / 110.f);
    float ang[4] = {15, 75, 0, 45};
    float ox[4], oy[4];
    for (int k = 0; k < 4; k++) { ox[k] = R.r(-1.6f, 1.6f) * d * (k == 3 ? .3f : 1); oy[k] = R.r(-1.6f, 1.6f) * d * (k == 3 ? .3f : 1); }
    float inkc[4][3] = {{0, .68f, .94f}, {.93f, 0, .55f}, {1, .95f, 0}, {.1f, .1f, .12f}};
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float pr = .94f, pg = .91f, pb = .82f;
            for (int k = 0; k < 4; k++) {
                float a = ang[k] * PI_F / 180, ca = cosf(a), sa = sinf(a);
                float px = x - ox[k], py = y - oy[k];
                float u = (px * ca + py * sa) / d, v = (-px * sa + py * ca) / d;
                float cu = floorf(u) + .5f, cv = floorf(v) + .5f;
                float wx = (cu * ca - cv * sa) * d, wy = (cu * sa + cv * ca) * d;
                uint32_t c = src.get((int)wx, (int)wy);
                float r = CR(c) / 255.f, g = CG(c) / 255.f, b = CB(c) / 255.f;
                float K = 1 - std::max(r, std::max(g, b));
                float val;
                if (k == 3) val = K;
                else { float ch = k == 0 ? r : (k == 1 ? g : b); val = K < 1 ? (1 - ch - K) / (1 - K) : 0; }
                float rad = sqrtf(sat(val)) * .62f;
                float du = u - cu, dv = v - cv, dd = sqrtf(du * du + dv * dv);
                float cov = sat((rad - dd) * d + .5f);
                if (cov > 0) { pr *= lerpf(1, inkc[k][0], cov); pg *= lerpf(1, inkc[k][1], cov); pb *= lerpf(1, inkc[k][2], cov); }
            }
            im(x, y) = rgbf(pr, pg, pb);
        }
}

static void fxMelt(Image& im, Rng& R) {
    Image src = im;
    Noise N(R.i(1, 99999));
    std::vector<float> D(im.w);
    float maxD = im.h * R.r(.25f, .45f);
    for (int x = 0; x < im.w; x++) D[x] = N.fbm(x * 8.f / im.w, 0.5f, 3) * maxD * .6f;
    for (int k = R.i(8, 18); k > 0; k--) {
        float c = R.r(0, (float)im.w), wd = im.w * R.r(.005f, .025f), amp = maxD * R.r(.3f, 1);
        for (int x = 0; x < im.w; x++) { float t = (x - c) / wd; D[x] += amp * expf(-t * t); }
    }
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float t = (float)y / im.h;
            float sy = y - D[x] * smoothstep(0, 1, t);
            uint32_t c = src.get(x, (int)std::max(0.f, sy));
            float slope = (D[std::min(im.w - 1, x + 1)] - D[std::max(0, x - 1)]) * .02f * t;
            im(x, y) = mulc(c, clampf(1 + slope, .7f, 1.3f));
        }
}

static void fxBeeStings(Image& im, Rng& R) {
    int md = minDim(im);
    for (int k = R.i(4, 9); k > 0; k--) {
        float cx = R.r(.1f, .9f) * im.w, cy = R.r(.1f, .9f) * im.h, rad = md * R.r(.08f, .2f);
        bulgeAt(im, cx, cy, rad, R.r(1.6f, 2.6f));
        int x0 = std::max(0, (int)(cx - rad)), x1 = std::min(im.w - 1, (int)(cx + rad)), y0 = std::max(0, (int)(cy - rad)), y1 = std::min(im.h - 1, (int)(cy + rad));
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) / rad;
                if (d < 1) im(x, y) = mixc(im(x, y), rgb(235, 70, 70), .3f * (1 - d) * (1 - d));
            }
        fillCircle(im, cx, cy, std::max(1.5f, rad * .025f), rgb(60, 10, 10));
    }
}

static void fxAlphabetize(Image& im, Rng& R) {
    int n = (int)im.p.size();
    std::vector<std::pair<float, uint32_t>> px(n);
    for (int i = 0; i < n; i++) { float h, s, v; rgb2hsv(im.p[i], h, s, v); px[i] = {s < .12f ? 2 + v : floorf(h * 24) + v * .9f, im.p[i]}; }
    std::sort(px.begin(), px.end(), [](const std::pair<float, uint32_t>& a, const std::pair<float, uint32_t>& b) { return a.first < b.first; });
    int mode = R.i(0, 2);
    if (mode == 0) {
        std::vector<std::pair<float, int>> pos(n);
        float cx = im.w * .5f, cy = im.h * .5f;
        for (int i = 0; i < n; i++) { float dx = i % im.w - cx, dy = i / im.w - cy; pos[i] = {sqrtf(dx * dx + dy * dy) + (atan2f(dy, dx) + PI_F) * .1f, i}; }
        std::sort(pos.begin(), pos.end());
        for (int i = 0; i < n; i++) im.p[pos[i].second] = px[i].second;
    } else if (mode == 1) {
        for (int i = 0; i < n; i++) { int x = i / im.h, y = i % im.h; if (x & 1) y = im.h - 1 - y; im(x, y) = px[i].second; }
    } else {
        for (int i = 0; i < n; i++) { int y = i / im.w, x = i % im.w; if (y & 1) x = im.w - 1 - x; im(x, y) = px[i].second; }
    }
}

static void fxSelfMosaic(Image& im, Rng& R) {
    int cols = R.i(22, 40);
    int cw = std::max(2, im.w / cols), ch = std::max(2, cw * im.h / im.w);
    Image thumb = resizeImg(im, cw, ch);
    double tm = 0; for (auto c : thumb.p) tm += lumc(c); tm /= thumb.p.size();
    Image src = im;
    for (int cy = 0; cy * ch < im.h; cy++)
        for (int cx = 0; cx * cw < im.w; cx++) {
            uint32_t a = avgRect(src, cx * cw, cy * ch, cw, ch);
            for (int y = 0; y < ch; y++)
                for (int x = 0; x < cw; x++) {
                    int X = cx * cw + x, Y = cy * ch + y;
                    if (X >= im.w || Y >= im.h) continue;
                    uint32_t t = thumb(x, y);
                    float k = (float)(lumc(t) / std::max(.05, tm));
                    im(X, Y) = mixc(mulc(a, clampf(k, .3f, 1.8f)), t, .25f);
                }
        }
}

static void fxDroste(Image& im, Rng& R) {
    float s = R.r(.55f, .7f), ax = R.r(.25f, .75f), ay = R.r(.25f, .75f);
    int bw = std::max(2, minDim(im) / 120);
    float tilt = R.chance(.5f) ? R.r(-.12f, .12f) : 0;
    for (int it = 0; it < 9; it++) {
        int sw = (int)(im.w * s), sh = (int)(im.h * s);
        if (sw < 4 || sh < 4) break;
        Image mini = resizeImg(im, sw, sh);
        int x0 = (int)(ax * (im.w - sw)), y0 = (int)(ay * (im.h - sh));
        float cx = x0 + sw * .5f, cy = y0 + sh * .5f, ca = cosf(tilt), sa = sinf(tilt);
        float hw = sw * .5f + bw, hh = sh * .5f + bw;
        float ext = sqrtf(hw * hw + hh * hh) + bw * 3;
        for (int y = std::max(0, (int)(cy - ext)); y < std::min(im.h, (int)(cy + ext)); y++)
            for (int x = std::max(0, (int)(cx - ext)); x < std::min(im.w, (int)(cx + ext)); x++) {
                float dx = x - cx, dy = y - cy;
                float u = dx * ca + dy * sa, v = -dx * sa + dy * ca;
                if (fabsf(u - bw) <= hw && fabsf(v - bw) <= hh && !(fabsf(u) <= hw && fabsf(v) <= hh)) { im(x, y) = mixc(im(x, y), 0xFF000000, .4f); continue; }
                if (fabsf(u) > hw || fabsf(v) > hh) continue;
                if (fabsf(u) > sw * .5f || fabsf(v) > sh * .5f) { im(x, y) = rgb(245, 238, 220); continue; }
                im(x, y) = sampleBil(mini, u + sw * .5f, v + sh * .5f);
            }
    }
}

static void fxAscii(Image& im, Rng& R) {
    fontInit();
    const char* set = " .,:;-=+*!?%#@$&";
    std::vector<std::pair<int, char>> ramp;
    for (const char* p = set; *p; p++) ramp.push_back({glyphInk(*p), *p});
    std::sort(ramp.begin(), ramp.end());
    int sc = std::max(1, im.w / (100 * 6));
    int cw = 6 * sc, ch = 8 * sc;
    int mode = R.i(0, 2);
    Image src = im;
    uint32_t bg = mode == 2 ? rgb(244, 240, 228) : 0xFF000000;
    im = Image(im.w, im.h, bg);
    for (int y = 0; y + ch <= im.h + ch / 2; y += ch)
        for (int x = 0; x + cw <= im.w + cw / 2; x += cw) {
            uint32_t a = avgRect(src, x, y, cw, ch);
            float l = lumc(a);
            if (mode == 2) l = 1 - l;
            int k = clampi((int)(l * (ramp.size() - 1) + .5f), 0, (int)ramp.size() - 1);
            uint32_t col = mode == 0 ? rgb(60, 255, 90) : (mode == 1 ? hsv2rgb(0, 0, 0) : rgb(30, 30, 40));
            if (mode == 1) { float h, s, v; rgb2hsv(a, h, s, v); col = hsv2rgb(h, std::min(1.f, s * 1.3f), std::min(1.f, v * 1.2f + .2f)); }
            if (mode == 0) col = mulc(col, .45f + l * .55f);
            drawGlyph(im, x, y, ramp[k].second, sc, col);
        }
}

static void fxHex(Image& im, Rng& R) {
    float s = std::max(5.f, im.w / R.r(35, 60));
    Image src = im;
    std::vector<long long> key(im.p.size());
    auto hexOf = [&](float x, float y, int& q, int& r) {
        float fq = (sqrtf(3.f) / 3 * x - y / 3) / s, fr = (2.f / 3 * y) / s, fs = -fq - fr;
        float rq = roundf(fq), rr = roundf(fr), rs = roundf(fs);
        float dq = fabsf(rq - fq), dr = fabsf(rr - fr), ds = fabsf(rs - fs);
        if (dq > dr && dq > ds) rq = -rr - rs; else if (dr > ds) rr = -rq - rs;
        q = (int)rq; r = (int)rr;
    };
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            int q, r; hexOf((float)x, (float)y, q, r);
            key[(size_t)y * im.w + x] = ((long long)q << 32) ^ (unsigned)r;
            float cx = s * sqrtf(3.f) * (q + r * .5f), cy = s * 1.5f * r;
            uint32_t c = 0; int rr2 = 0, gg = 0, bb = 0;
            for (int k = 0; k < 7; k++) { float a = k * PI_F / 3; float o = k == 6 ? 0 : s * .5f; c = src.get((int)(cx + cosf(a) * o), (int)(cy + sinf(a) * o)); rr2 += CR(c); gg += CG(c); bb += CB(c); }
            im(x, y) = rgb(rr2 / 7, gg / 7, bb / 7);
        }
    for (int y = 0; y < im.h - 1; y++)
        for (int x = 0; x < im.w - 1; x++) {
            size_t i = (size_t)y * im.w + x;
            if (key[i] != key[i + 1] || key[i] != key[i + im.w]) im.p[i] = mulc(im.p[i], .55f);
        }
}

static void fxNeonEdges(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, 1, 1);
    float hoff = R.r(0, 1);
    Image out(im.w, im.h, 0xFF000000);
    std::vector<float> M(L.size());
    double sum = 0;
    for (int y = 1; y < im.h - 1; y++)
        for (int x = 1; x < im.w - 1; x++) {
            auto l = [&](int dx, int dy) { return L[(size_t)(y + dy) * im.w + x + dx]; };
            float gx = -l(-1, -1) - 2 * l(-1, 0) - l(-1, 1) + l(1, -1) + 2 * l(1, 0) + l(1, 1);
            float gy = -l(-1, -1) - 2 * l(0, -1) - l(1, -1) + l(-1, 1) + 2 * l(0, 1) + l(1, 1);
            float m = sqrtf(gx * gx + gy * gy);
            M[(size_t)y * im.w + x] = m; sum += m;
            out(x, y) = hsv2rgb(atan2f(gy, gx) / (2 * PI_F) + hoff, .9f, 1);
        }
    float k = (float)(sum / M.size()) * 4 + 1e-4f;
    for (size_t i = 0; i < M.size(); i++) out.p[i] = mulc(out.p[i], sat(M[i] / k));
    Image glow = out; blur(glow, std::max(2, im.w / 150), 3);
    for (size_t i = 0; i < out.p.size(); i++) { uint32_t a = out.p[i], b = glow.p[i]; out.p[i] = rgb(CR(a) + CR(b) * 2, CG(a) + CG(b) * 2, CB(a) + CB(b) * 2); }
    im = out;
}

static void fxTermites(Image& im, Rng& R) {
    int md = minDim(im);
    std::vector<uint8_t> M(im.p.size(), 0);
    int worms = R.i(5, 12);
    for (int w = 0; w < worms; w++) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h), a = R.r(0, 2 * PI_F), rad = md * R.r(.008f, .02f);
        int steps = R.i(200, 900) * md / 400;
        for (int s = 0; s < steps; s++) {
            a += R.r(-.35f, .35f);
            x += cosf(a) * rad * .5f; y += sinf(a) * rad * .5f;
            if (x < 0 || x >= im.w) a = PI_F - a;
            if (y < 0 || y >= im.h) a = -a;
            x = clampf(x, 0, im.w - 1.f); y = clampf(y, 0, im.h - 1.f);
            float rr = rad * R.r(.8f, 1.2f), ro = rr + std::max(2.f, rad * .4f);
            for (int yy = std::max(0, (int)(y - ro)); yy <= std::min(im.h - 1, (int)(y + ro)); yy++)
                for (int xx = std::max(0, (int)(x - ro)); xx <= std::min(im.w - 1, (int)(x + ro)); xx++) {
                    float d = sqrtf((xx - x) * (xx - x) + (yy - y) * (yy - y));
                    uint8_t& m = M[(size_t)yy * im.w + xx];
                    if (d < rr) m = 2; else if (d < ro && m < 1) m = 1;
                }
        }
    }
    int cs = std::max(6, md / 60);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            size_t i = (size_t)y * im.w + x;
            if (M[i] == 2) im.p[i] = (((x / cs) + (y / cs)) & 1) ? 0xFFCCCCCC : 0xFFFFFFFF;
            else if (M[i] == 1) im.p[i] = mixc(im.p[i], rgb(70, 40, 20), .65f);
        }
}

static void fxBitplane(Image& im, Rng& R) {
    int bit = R.i(3, 6);
    bool two = R.chance(.4f);
    for (auto& c : im.p) {
        auto f = [&](int v) { int b = (v >> bit) & 1; if (two) return (b ? 170 : 0) + (((v >> (bit + 1)) & 1) ? 85 : 0); return b ? 255 : 0; };
        c = rgb(f(CR(c)), f(CG(c)), f(CB(c)));
    }
}

static void fxCorrupt(Image& im, Rng& R) {
    std::vector<uint8_t> b(im.p.size() * 3);
    for (size_t i = 0; i < im.p.size(); i++) { b[i * 3] = (uint8_t)CR(im.p[i]); b[i * 3 + 1] = (uint8_t)CG(im.p[i]); b[i * 3 + 2] = (uint8_t)CB(im.p[i]); }
    size_t N = b.size();
    for (int k = R.i(10, 18); k > 0; k--) {
        size_t pos = (size_t)(R.f() * N * .9f);
        int t = R.i(0, 3);
        if (t == 0) { size_t n = R.i(1, im.w * 2); b.erase(b.begin() + pos, b.begin() + std::min(b.size(), pos + n)); }
        else if (t == 1) { size_t n = R.i(1, im.w * 2); std::vector<uint8_t> ins(n); for (auto& v : ins) v = (uint8_t)R.i(0, 255); b.insert(b.begin() + pos, ins.begin(), ins.end()); }
        else if (t == 2) { size_t n = std::min(N - pos, (size_t)R.i(im.w * 3, im.w * 60)); size_t from = (size_t)(R.f() * (N - n)); std::vector<uint8_t> tmp(b.begin() + from, b.begin() + from + n); std::copy(tmp.begin(), tmp.end(), b.begin() + pos); }
        else { size_t n = std::min(N - pos, (size_t)R.i(im.w * 3, im.w * 40)); uint8_t x = (uint8_t)R.i(1, 255); for (size_t i = pos; i < pos + n && i < b.size(); i++) b[i] ^= x; }
        if (b.size() < N) b.resize(N, 0);
    }
    for (size_t i = 0; i < im.p.size(); i++) im.p[i] = rgb(b[i * 3], b[i * 3 + 1], b[i * 3 + 2]);
}

static void fxCubism(Image& im, Rng& R) {
    Image src = im;
    int md = minDim(im);
    for (int k = R.i(60, 140); k > 0; k--) {
        int rw = (int)(md * R.r(.06f, .3f)), rh = (int)(md * R.r(.06f, .3f));
        int x0 = R.i(-rw / 2, im.w - rw / 2), y0 = R.i(-rh / 2, im.h - rh / 2);
        float dx = R.r(-.08f, .08f) * md, dy = R.r(-.08f, .08f) * md, sc = R.r(.85f, 1.2f), tint = R.r(.8f, 1.2f);
        float cx = x0 + rw * .5f, cy = y0 + rh * .5f;
        for (int y = std::max(0, y0); y < std::min(im.h, y0 + rh); y++)
            for (int x = std::max(0, x0); x < std::min(im.w, x0 + rw); x++) {
                uint32_t c = mulc(sampleBil(src, (x - cx) / sc + cx + dx, (y - cy) / sc + cy + dy), tint);
                bool edge = x - x0 < 2 || y - y0 < 2 || x0 + rw - x <= 2 || y0 + rh - y <= 2;
                im(x, y) = edge ? mixc(c, 0xFF101010, .6f) : c;
            }
    }
    for (auto& c : im.p) c = rgb(CR(c) / 40 * 40 + 20, CG(c) / 40 * 40 + 20, CB(c) / 40 * 40 + 20);
}

static void fxImpressionism(Image& im, Rng& R) {
    Image base = im; blur(base, std::max(2, im.w / 150), 2);
    std::vector<float> L = lumMap(im); blurF(L, im.w, im.h, 2, 2);
    Image src = im;
    im = base;
    float sc = std::max(1.f, im.w / 400.f);
    int n = (int)((long long)im.w * im.h / (40 * sc * sc));
    for (int k = 0; k < n; k++) {
        int x = R.i(1, im.w - 2), y = R.i(1, im.h - 2);
        float gx = L[(size_t)y * im.w + x + 1] - L[(size_t)y * im.w + x - 1], gy = L[(size_t)(y + 1) * im.w + x] - L[(size_t)(y - 1) * im.w + x];
        float a = atan2f(gy, gx) + PI_F * .5f + R.r(-.3f, .3f);
        if (fabsf(gx) + fabsf(gy) < .004f) a = R.r(-.4f, .4f);
        float h, s, v; rgb2hsv(src(x, y), h, s, v);
        uint32_t c = hsv2rgb(h + R.r(-.03f, .03f), std::min(1.f, s * 1.3f), std::min(1.f, v * R.r(.9f, 1.15f)));
        float rx = R.r(3, 7) * sc;
        fillEllipse(im, (float)x, (float)y, rx, rx * .32f, a, c, .85f);
    }
}

static void fxSpaghetti(Image& im, Rng& R) {
    Image src = im;
    std::vector<float> L = lumMap(im); blurF(L, im.w, im.h, std::max(2, im.w / 200), 2);
    Noise N(R.i(1, 99999));
    for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) im(x, y) = mulc(rgb(150, 30, 18), .75f + .4f * N.fbm(x * .02f, y * .02f, 3));
    float sc = std::max(1.f, im.w / 400.f);
    int n = (int)((long long)im.w * im.h / (260 * sc * sc));
    std::vector<float> px, py;
    for (int k = 0; k < n; k++) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h);
        uint32_t c = mixc(src.get((int)x, (int)y), rgb(240, 214, 140), .25f);
        float th = 2.4f * sc;
        int len = R.i(12, 30);
        float a0 = R.r(0, 2 * PI_F);
        float lx = x, ly = y;
        px.clear(); py.clear();
        for (int s = 0; s < len; s++) {
            int ix = clampi((int)x, 1, im.w - 2), iy = clampi((int)y, 1, im.h - 2);
            float gx = L[(size_t)iy * im.w + ix + 1] - L[(size_t)iy * im.w + ix - 1], gy = L[(size_t)(iy + 1) * im.w + ix] - L[(size_t)(iy - 1) * im.w + ix];
            float a = fabsf(gx) + fabsf(gy) > .003f ? atan2f(gy, gx) + PI_F * .5f : a0 + N.v(x * .02f, y * .02f) * 6;
            x += cosf(a) * 2 * sc; y += sinf(a) * 2 * sc;
            px.push_back(x); py.push_back(y);
        }
        for (size_t s = 0; s < px.size(); s++) { drawLine(im, lx, ly, px[s], py[s], th, mulc(c, .55f)); lx = px[s]; ly = py[s]; }
        lx = px.empty() ? x : px[0]; ly = py.empty() ? y : py[0];
        for (size_t s = 1; s < px.size(); s++) { drawLine(im, lx, ly, px[s], py[s], th * .55f, c); lx = px[s]; ly = py[s]; }
    }
}

static void fxScreenDoor(Image& im, Rng& R) {
    blur(im, 1, 1);
    int p = std::max(3, im.w / 220);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            uint32_t c = mixc(im(x, y), rgb(150, 150, 150), .12f);
            if (x % p == 0 || y % p == 0) c = mixc(c, rgb(40, 42, 45), .55f);
            im(x, y) = c;
        }
    int md = minDim(im);
    for (int f = R.i(1, 3); f > 0; f--) {
        float x = R.r(.1f, .9f) * im.w, y = R.r(.1f, .9f) * im.h, s = md * R.r(.012f, .02f), a = R.r(0, 2 * PI_F);
        fillEllipse(im, x + cosf(a + 1.9f) * s, y + sinf(a + 1.9f) * s, s * 1.3f, s * .5f, a + 1.9f, 0xFFDDE8F0, .5f);
        fillEllipse(im, x + cosf(a - 1.9f) * s, y + sinf(a - 1.9f) * s, s * 1.3f, s * .5f, a - 1.9f, 0xFFDDE8F0, .5f);
        fillEllipse(im, x, y, s * 1.2f, s * .55f, a, 0xFF101010);
        fillCircle(im, x + cosf(a) * s * 1.2f, y + sinf(a) * s * 1.2f, s * .5f, 0xFF4A1010);
    }
}

static void fxToast(Image& im, Rng& R) {
    static const uint32_t toast[] = {0xFF1E0E06, 0xFF6B3A16, 0xFFB8742E, 0xFFE8B868, 0xFFFFE6B0};
    Noise N(R.i(1, 99999));
    float cx = im.w * .5f, cy = im.h * .5f;
    float ga = R.r(-.6f, .6f), gsp = minDim(im) * R.r(.12f, .2f);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float l = lumc(im(x, y));
            uint32_t c = gradMap(toast, 5, .25f + l * .7f);
            float dx = (x - cx) / cx, dy = (y - cy) / cy;
            float d = std::max(fabsf(dx), fabsf(dy)) * .6f + sqrtf(dx * dx + dy * dy) * .4f;
            float burn = smoothstep(.62f, 1.f, d + (N.fbm(x * .015f, y * .015f, 4) - .5f) * .5f);
            float u = x * cosf(ga) + y * sinf(ga);
            float m = fmodf(fabsf(u), gsp) / gsp;
            float grill = (m < .12f) ? .55f : 1;
            c = mulc(c, grill * (1 - burn * .85f) * (.9f + .2f * N.v(x * .5f, y * .5f)));
            im(x, y) = c;
        }
    for (int k = (int)(im.w * im.h / 3000); k > 0; k--) fillCircle(im, R.r(0, (float)im.w), R.r(0, (float)im.h), R.r(.5f, 2.f), rgb(230, 190, 120), .8f);
}

static void fxRain(Image& im, Rng& R) {
    Image clean = im;
    for (auto& c : im.p) { float l = lumc(c); c = mixc(mulc(c, .6f), rgbf(l * .5f, l * .6f, l * .8f), .5f); }
    float sc = std::max(1.f, im.w / 500.f);
    float ang = PI_F * .5f + R.r(-.25f, .25f);
    for (int k = (int)(im.w * im.h / 220); k > 0; k--) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h), len = R.r(8, 26) * sc;
        drawLine(im, x, y, x + cosf(ang) * len, y + sinf(ang) * len, .8f * sc, 0xFFD8E4F0, R.r(.15f, .35f));
    }
    int md = minDim(im);
    for (int k = R.i(18, 40); k > 0; k--) {
        float cx = R.r(0, (float)im.w), cy = R.r(0, (float)im.h), r = md * R.r(.01f, .045f);
        for (int y = std::max(0, (int)(cy - r)); y <= std::min(im.h - 1, (int)(cy + r)); y++)
            for (int x = std::max(0, (int)(cx - r)); x <= std::min(im.w - 1, (int)(cx + r)); x++) {
                float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy) / r;
                if (d > 1) continue;
                uint32_t c = sampleBil(clean, cx - dx * 4, cy - dy * 4);
                c = mixc(c, 0xFF101820, smoothstep(.7f, 1, d) * .7f);
                im(x, y) = c;
            }
        fillCircle(im, cx - r * .35f, cy - r * .4f, r * .15f, 0xFFFFFFFF, .8f);
    }
}

static void fxWatchers(Image& im, Rng& R) {
    int md = minDim(im);
    float tx = R.r(0, (float)im.w), ty = R.r(0, (float)im.h);
    for (int k = R.i(12, 30); k > 0; k--) {
        float r = md * R.r(.02f, .065f), x = R.r(0, (float)im.w), y = R.r(0, (float)im.h);
        float h, s, v; rgb2hsv(im.get((int)x, (int)y), h, s, v);
        fillCircle(im, x + r * .12f, y + r * .15f, r * 1.08f, 0xFF000000, .4f);
        fillCircle(im, x, y, r * 1.06f, 0xFF2A0808);
        fillCircle(im, x, y, r, 0xFFE8E0D8);
        fillCircle(im, x - r * .2f, y - r * .25f, r * .7f, 0xFFFFFFFF, .5f);
        for (int vv = R.i(3, 6); vv > 0; vv--) {
            float a = R.r(0, 2 * PI_F);
            drawLine(im, x + cosf(a) * r * .95f, y + sinf(a) * r * .95f, x + cosf(a + .3f) * r * .5f, y + sinf(a + .3f) * r * .5f, std::max(1.f, r * .04f), 0xFFC02020, .7f);
        }
        float dx = tx - x, dy = ty - y, dl = sqrtf(dx * dx + dy * dy) + 1e-3f;
        float ix = x + dx / dl * r * .42f, iy = y + dy / dl * r * .42f;
        fillCircle(im, ix, iy, r * .48f, hsv2rgb(h, std::max(.5f, s), .45f + .3f * v));
        fillCircle(im, ix, iy, r * .22f, 0xFF050505);
        fillCircle(im, ix - r * .14f, iy - r * .16f, r * .09f, 0xFFFFFFFF);
    }
}

static void fxBlast(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    Image s = resizeImg(im, std::max(1, W / 3), std::max(1, H / 3));
    adjustImg(s, 1.3f, 1.1f, 0);
    for (int y = 0; y < s.h; y++)
        for (int x = 0; x < s.w; x++) {
            float t = (kBayer4[(y & 3) * 4 + (x & 3)] + .5f) / 16.f - .5f;
            uint32_t c = s(x, y);
            auto q = [&](int v) { return clampi((int)(v / 255.f * 7 + t + .5f), 0, 7) * 255 / 7; };
            s(x, y) = rgb(q(CR(c)), q(CG(c)), q(CB(c)));
        }
    im = resizeNearest(s, W, H);
    (void)R;
}

static void fxSixteen(Image& im, Rng& R) {
    std::vector<uint32_t> pal = {0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                                 0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF};
    int W = im.w, H = im.h;
    Image s = resizeImg(im, std::max(1, W / 2), std::max(1, H / 2));
    ditherFS(s, pal);
    im = resizeNearest(s, W, H);
    (void)R;
}

static void fxSeam(Image& im, Rng& R) {
    int W0 = im.w, H0 = im.h;
    int ww = std::min(W0, 480), hh = std::max(2, (int)((long long)H0 * ww / W0));
    Image s = ww == W0 ? im : resizeImg(im, ww, hh);
    bool rows = R.chance(.5f);
    if (rows) s = transposeImg(s);
    int SW = s.w, SH = s.h;
    int remove = (int)(SW * R.r(.4f, .6f));
    int cur = SW;
    std::vector<uint32_t> px = s.p;
    std::vector<float> E((size_t)SW * SH), M((size_t)SW * SH), L((size_t)SW * SH);
    std::vector<int> seam(SH);
    for (int k = 0; k < remove && cur > 4; k++) {
        for (int y = 0; y < SH; y++) for (int x = 0; x < cur; x++) L[(size_t)y * SW + x] = lumc(px[(size_t)y * SW + x]);
        for (int y = 0; y < SH; y++)
            for (int x = 0; x < cur; x++) {
                float gx = L[(size_t)y * SW + std::min(cur - 1, x + 1)] - L[(size_t)y * SW + std::max(0, x - 1)];
                float gy = L[(size_t)std::min(SH - 1, y + 1) * SW + x] - L[(size_t)std::max(0, y - 1) * SW + x];
                E[(size_t)y * SW + x] = fabsf(gx) + fabsf(gy);
            }
        for (int x = 0; x < cur; x++) M[x] = E[x];
        for (int y = 1; y < SH; y++)
            for (int x = 0; x < cur; x++) {
                float m = M[(size_t)(y - 1) * SW + x];
                if (x > 0) m = std::min(m, M[(size_t)(y - 1) * SW + x - 1]);
                if (x < cur - 1) m = std::min(m, M[(size_t)(y - 1) * SW + x + 1]);
                M[(size_t)y * SW + x] = E[(size_t)y * SW + x] + m;
            }
        int bx = 0;
        for (int x = 1; x < cur; x++) if (M[(size_t)(SH - 1) * SW + x] < M[(size_t)(SH - 1) * SW + bx]) bx = x;
        seam[SH - 1] = bx;
        for (int y = SH - 2; y >= 0; y--) {
            int x = seam[y + 1], b = x;
            if (x > 0 && M[(size_t)y * SW + x - 1] < M[(size_t)y * SW + b]) b = x - 1;
            if (x < cur - 1 && M[(size_t)y * SW + x + 1] < M[(size_t)y * SW + b]) b = x + 1;
            seam[y] = b;
        }
        for (int y = 0; y < SH; y++) {
            uint32_t* row = &px[(size_t)y * SW];
            memmove(row + seam[y], row + seam[y] + 1, (cur - seam[y] - 1) * 4);
        }
        cur--;
    }
    Image o(cur, SH);
    for (int y = 0; y < SH; y++) memcpy(&o.p[(size_t)y * cur], &px[(size_t)y * SW], cur * 4);
    if (rows) o = transposeImg(o);
    im = resizeImg(o, W0, H0);
}

static void fxSlidingPuzzle(Image& im, Rng& R) {
    int n = R.i(3, 5);
    std::vector<int> t(n * n);
    for (int i = 0; i < n * n; i++) t[i] = i;
    int e = n * n - 1, last = -1;
    for (int k = 0; k < 80 * n; k++) {
        int ex = e % n, ey = e / n, opts[4], no = 0;
        if (ex > 0) opts[no++] = e - 1;
        if (ex < n - 1) opts[no++] = e + 1;
        if (ey > 0) opts[no++] = e - n;
        if (ey < n - 1) opts[no++] = e + n;
        int oi = R.i(0, no - 1);
        if (opts[oi] == last && no > 1) oi = (oi + 1) % no;
        int pick = opts[oi];
        std::swap(t[e], t[pick]); last = e; e = pick;
    }
    Image src = im;
    im = Image(im.w, im.h, rgb(24, 22, 28));
    int g = std::max(2, minDim(im) / 150);
    for (int slot = 0; slot < n * n; slot++) {
        int sx0 = (slot % n) * im.w / n, sy0 = (slot / n) * im.h / n, sx1 = (slot % n + 1) * im.w / n, sy1 = (slot / n + 1) * im.h / n;
        if (t[slot] == n * n - 1) {
            fillRect(im, sx0 + g, sy0 + g, sx1 - sx0 - 2 * g, sy1 - sy0 - 2 * g, rgb(14, 12, 18));
            continue;
        }
        int tx0 = (t[slot] % n) * im.w / n, ty0 = (t[slot] / n) * im.h / n;
        for (int y = sy0 + g; y < sy1 - g; y++)
            for (int x = sx0 + g; x < sx1 - g; x++) {
                uint32_t c = src.get(tx0 + x - sx0, ty0 + y - sy0);
                int b = g * 2;
                if (y - sy0 - g < b || x - sx0 - g < b) c = mixc(c, 0xFFFFFFFF, .3f);
                else if (sy1 - g - y <= b || sx1 - g - x <= b) c = mulc(c, .55f);
                im(x, y) = c;
            }
    }
}

static void fxSortRows(Image& im, Rng& R) {
    bool cols = R.chance(.4f);
    if (cols) im = transposeImg(im);
    std::vector<std::pair<float, int>> rows(im.h);
    for (int y = 0; y < im.h; y++) { float s = 0; for (int x = 0; x < im.w; x++) s += lumc(im(x, y)); rows[y] = {s, y}; }
    std::sort(rows.begin(), rows.end());
    bool rev = R.chance(.5f);
    Image o(im.w, im.h);
    for (int y = 0; y < im.h; y++) memcpy(&o.p[(size_t)y * im.w], &im.p[(size_t)rows[rev ? im.h - 1 - y : y].second * im.w], im.w * 4);
    im = cols ? transposeImg(o) : o;
}

static void fxLowPoly(Image& im, Rng& R) {
    float g = std::max(10.f, im.w / R.r(18, 32));
    int gx = (int)(im.w / g) + 2, gy = (int)(im.h / g) + 2;
    std::vector<float> vx(gx * gy), vy(gx * gy);
    for (int j = 0; j < gy; j++)
        for (int i = 0; i < gx; i++) {
            float jx = (i == 0 || i == gx - 1) ? 0 : R.r(-.4f, .4f), jy = (j == 0 || j == gy - 1) ? 0 : R.r(-.4f, .4f);
            vx[j * gx + i] = (i + jx) * g; vy[j * gx + i] = (j + jy) * g;
        }
    Image src = im;
    for (int j = 0; j < gy - 1; j++)
        for (int i = 0; i < gx - 1; i++) {
            int a = j * gx + i, b = a + 1, c = a + gx, d = c + 1;
            int tris[2][3];
            if (R.chance(.5f)) { int t0[3] = {a, b, d}, t1[3] = {a, d, c}; memcpy(tris[0], t0, sizeof t0); memcpy(tris[1], t1, sizeof t1); }
            else { int t0[3] = {a, b, c}, t1[3] = {b, d, c}; memcpy(tris[0], t0, sizeof t0); memcpy(tris[1], t1, sizeof t1); }
            for (auto& t : tris) {
                float cx = (vx[t[0]] + vx[t[1]] + vx[t[2]]) / 3, cy = (vy[t[0]] + vy[t[1]] + vy[t[2]]) / 3;
                uint32_t col = mixc(src.get((int)cx, (int)cy), avgRect(src, (int)(cx - g * .3f), (int)(cy - g * .3f), (int)(g * .6f), (int)(g * .6f)), .5f);
                fillTri(im, vx[t[0]], vy[t[0]], vx[t[1]], vy[t[1]], vx[t[2]], vy[t[2]], mulc(col, R.r(.9f, 1.1f)));
            }
        }
}

static void fxPlughole(Image& im, Rng& R) {
    Image src = im;
    float cx = im.w * R.r(.4f, .6f), cy = im.h * R.r(.4f, .6f), Rr = minDim(im) * R.r(.45f, .7f);
    float k = R.r(3, 7) * (R.chance(.5f) ? 1 : -1);
    im = warpImg(src, im.w, im.h, [&](float x, float y, float& sx, float& sy) {
        float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy) / Rr;
        if (d >= 1) { sx = x; sy = y; return; }
        float a = k * (1 - d) * (1 - d);
        float zoom = 1 - .3f * (1 - d) * (1 - d);
        float ca = cosf(a), sa = sinf(a);
        sx = cx + (dx * ca - dy * sa) * zoom; sy = cy + (dx * sa + dy * ca) * zoom;
    });
    fillCircle(im, cx, cy, minDim(im) * .03f, rgb(170, 170, 175));
    fillCircle(im, cx, cy, minDim(im) * .022f, rgb(20, 20, 22));
}

static void fxSlitscan(Image& im, Rng& R) {
    Image src = im;
    Noise N(R.i(1, 99999));
    std::vector<int> off(im.h);
    float amp = im.w * R.r(.1f, .3f), base = 0;
    for (int y = 0; y < im.h; y++) {
        if (R.chance(.01f)) base += R.r(-.15f, .15f) * im.w;
        off[y] = (int)(base + (N.fbm(y * 4.f / im.h, .3f, 3) - .5f) * amp * 2);
    }
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) { int sx = ((x + off[y]) % im.w + im.w) % im.w; im(x, y) = src.p[(size_t)y * im.w + sx]; }
    for (int k = R.i(1, 3); k > 0; k--) {
        int x0 = R.i(0, im.w - 2), x1 = std::min(im.w, x0 + R.i(im.w / 12, im.w / 4));
        for (int y = 0; y < im.h; y++) { uint32_t c = im(x0, y); for (int x = x0; x < x1; x++) im(x, y) = c; }
    }
}

static void fxDotMatrix(Image& im, Rng& R) {
    Image src = im;
    adjustImg(src, 0, 1.3f, 0);
    int W = im.w, H = im.h;
    int margin = std::max(12, W / 16);
    im = Image(W, H, rgb(250, 250, 244));
    float band = H / 14.f;
    for (int y = 0; y < H; y++) if (((int)(y / band)) & 1) fillRect(im, margin, y, W - 2 * margin, 1, rgb(222, 240, 220));
    float hole = margin * .22f, hsp = margin * .6f;
    for (float y = hsp * .5f; y < H; y += hsp) { fillCircle(im, margin * .5f, y, hole, rgb(60, 60, 64)); fillCircle(im, W - margin * .5f, y, hole, rgb(60, 60, 64)); }
    for (int y = 0; y < H; y += 3) { fillRect(im, margin - 1, y, 1, 1, rgb(190, 190, 190)); fillRect(im, W - margin, y, 1, 1, rgb(190, 190, 190)); }
    float p = std::max(3.f, (W - 2 * margin) / 170.f);
    uint32_t ink = rgb(28, 30, 44);
    int rowIdx = 0;
    float shift = 0, fade = 1;
    for (float y = p; y < H - p; y += p, rowIdx++) {
        if (rowIdx % 8 == 0) { shift = R.chance(.25f) ? R.r(-p, p) : 0; fade = R.chance(.15f) ? R.r(.35f, .7f) : R.r(.85f, 1); }
        int bx = 0;
        for (float x = margin + p; x < W - margin - p; x += p, bx++) {
            float l = lumc(src.get((int)x, (int)y));
            float th = (kBayer4[(rowIdx & 3) * 4 + (bx & 3)] + .5f) / 16.f;
            if (l < th) fillCircle(im, x + shift, y, p * .45f, ink, fade * R.r(.75f, 1));
        }
    }
}

static void fxVapor(Image& im, Rng& R) {
    static const uint32_t vap[] = {0xFF1A0838, 0xFF5B1A8C, 0xFFFF4FBF, 0xFFFF9EDB, 0xFF71F5FF, 0xFFF0FFFF};
    Image src = im;
    int sh = std::max(2, im.w / 200);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float l = lumc(src(x, y));
            uint32_t c = gradMap(vap, 6, l);
            uint32_t r = gradMap(vap, 6, lumc(src.get(x - sh, y)));
            c = rgb(CR(r), CG(c), CB(c));
            if ((y / std::max(1, im.h / 300)) % 3 == 0) c = mulc(c, .85f);
            im(x, y) = c;
        }
    int sc = std::max(1, im.w / 300);
    const char* t = R.chance(.5f) ? "A E S T H E T I C" : "V I B E S  O N L Y";
    sc = fitScale(t, im.w - 20, sc);
    drawTextCentered(im, im.w / 2, im.h - 14 * sc, t, sc, 0xFFFFFFFF, true);
}

static void fxMicrowave(Image& im, Rng& R) {
    Image src = im;
    float cx = im.w * .5f, cy = im.h * .5f, maxr = sqrtf(cx * cx + cy * cy);
    float spread = R.r(.12f, .3f);
    const int S = 10;
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float dx = x - cx, dy = y - cy, r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx);
            float sp = spread * (r / maxr);
            int sr = 0, sg = 0, sb = 0;
            for (int s = 0; s < S; s++) {
                float aa = a - sp * s / (S - 1);
                uint32_t c = src.get((int)(cx + cosf(aa) * r), (int)(cy + sinf(aa) * r));
                sr += CR(c); sg += CG(c); sb += CB(c);
            }
            im(x, y) = rgb(sr / S, sg / S, sb / S);
        }
    int md = minDim(im);
    for (int k = R.i(3, 6); k > 0; k--) {
        float hx = R.r(.15f, .85f) * im.w, hy = R.r(.15f, .85f) * im.h, hr = md * R.r(.08f, .2f);
        bulgeAt(im, hx, hy, hr, 1.4f);
        for (int y = std::max(0, (int)(hy - hr)); y < std::min(im.h, (int)(hy + hr)); y++)
            for (int x = std::max(0, (int)(hx - hr)); x < std::min(im.w, (int)(hx + hr)); x++) {
                float d = sqrtf((x - hx) * (x - hx) + (y - hy) * (y - hy)) / hr;
                if (d < 1) im(x, y) = mixc(im(x, y), rgb(255, 120, 30), .45f * (1 - d));
            }
    }
    for (int k = R.i(10, 25); k > 0; k--) fillCircle(im, R.r(0, (float)im.w), R.r(0, (float)im.h), md * R.r(.004f, .012f), rgb(R.i(120, 220), R.i(30, 80), 20), .9f);
    vignette(im, .5f);
}

static void fxCensored(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    int b = std::max(16, minDim(im) / 7);
    std::vector<std::pair<float, std::pair<int, int>>> cand;
    for (int y = 0; y + b <= im.h; y += b / 2)
        for (int x = 0; x + b <= im.w; x += b / 2) cand.push_back({regionVar(L, im.w, x, y, b, b), {x, y}});
    std::sort(cand.begin(), cand.end(), [](const std::pair<float, std::pair<int, int>>& a, const std::pair<float, std::pair<int, int>>& c) { return a.first > c.first; });
    int m = std::max(6, b / 5), done = 0;
    std::vector<std::pair<int, int>> used;
    for (auto& c : cand) {
        bool clash = false;
        for (auto& u : used) if (abs(u.first - c.second.first) < b && abs(u.second - c.second.second) < b) clash = true;
        if (clash) continue;
        used.push_back(c.second);
        pixelateRect(im, c.second.first - b / 4, c.second.second - b / 4, c.second.first + b + b / 4, c.second.second + b + b / 4, m);
        if (++done >= R.i(2, 4)) break;
    }
    int bh = std::max(10, (int)(im.h * .09f)), by = (int)(im.h * R.r(.2f, .45f));
    int bx0 = (int)(im.w * R.r(.08f, .2f)), bx1 = (int)(im.w * R.r(.8f, .92f));
    fillRect(im, bx0, by, bx1 - bx0, bh, 0xFF000000);
    const char* t = R.chance(.5f) ? "CENSORED" : "[REDACTED]";
    int sc = fitScale(t, (bx1 - bx0) * 9 / 10, std::max(1, (bh * 6 / 10) / 7));
    drawTextCentered(im, (bx0 + bx1) / 2, by + (bh - 7 * sc) / 2, t, sc, 0xFFFFFFFF);
}

static void fxPoster(Image& im, Rng& R) {
    static const char* titles[][2] = {
        {"PERSEVERANCE", "Nothing is impossible. Some things are just very, very unlikely."},
        {"TEAMWORK", "Because none of us is as dumb as all of us."},
        {"AMBITION", "The journey of a thousand miles begins with a nap."},
        {"POTENTIAL", "You could have been anything. You chose this."},
        {"SUCCESS", "Some people dream of it. Others put it on a poster."},
        {"ACHIEVEMENT", "You opened an image editor. Look at you go."},
        {"LEADERSHIP", "Someone has to stand at the front and be wrong first."},
        {"SYNERGY", "Nobody knows what it means. That's the beauty of it."},
        {"MOTIVATION", "If a nice poster can't fix it, you're doomed."},
        {"PATIENCE", "Your image is loading. Emotionally."},
        {"VISION", "Squint hard enough and anything looks like a plan."},
        {"COURAGE", "It's not bravery if you didn't read the warning."},
    };
    int pick = R.i(0, (int)(sizeof titles / sizeof titles[0]) - 1);
    int W = (int)(im.w * 1.3f), H = (int)(im.h * 1.55f);
    Image out(W, H, 0xFF000000);
    int x0 = (W - im.w) / 2, y0 = (int)(im.w * .11f);
    int bw = std::max(2, im.w / 300);
    fillRect(out, x0 - bw * 3, y0 - bw * 3, im.w + bw * 6, im.h + bw * 6, 0xFFFFFFFF);
    fillRect(out, x0 - bw * 2, y0 - bw * 2, im.w + bw * 4, im.h + bw * 4, 0xFF000000);
    for (int y = 0; y < im.h; y++) memcpy(&out.p[(size_t)(y0 + y) * W + x0], &im.p[(size_t)y * im.w], im.w * 4);
    int ty = y0 + im.h + (int)(im.w * .06f);
    int tsc = fitScale(titles[pick][0], (int)(W * .85f), std::max(2, W / 90));
    std::string spaced;
    for (const char* p = titles[pick][0]; *p; p++) { spaced += *p; if (p[1]) spaced += ' '; }
    if (textWidth(spaced.c_str(), tsc) <= W * .9f) drawTextCentered(out, W / 2, ty, spaced.c_str(), tsc, 0xFFFFF4E0);
    else drawTextCentered(out, W / 2, ty, titles[pick][0], tsc, 0xFFFFF4E0);
    int ssc = std::max(1, tsc / 3);
    int maxChars = std::max(10, (int)(W * .8f) / (6 * ssc));
    auto lines = wrapWords(titles[pick][1], maxChars);
    int ly = ty + 7 * tsc + 5 * ssc;
    for (auto& l : lines) { drawTextCentered(out, W / 2, ly, l.c_str(), ssc, 0xFFB8B0A0); ly += 10 * ssc; }
    im = out;
}

static void fxEnhance(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    float zf = R.r(4, 7);
    int cw = std::max(4, (int)(im.w / zf)), ch = std::max(4, (int)(im.h / zf));
    int bx = 0, by = 0; float bv = -1;
    for (int k = 0; k < 24; k++) {
        int x = R.i(0, im.w - cw), y = R.i(0, im.h - ch);
        float v = regionVar(L, im.w, x, y, cw, ch);
        if (v > bv) { bv = v; bx = x; by = y; }
    }
    Image crop(cw, ch);
    for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) crop(x, y) = im(bx + x, by + y);
    Image o = resizeNearest(crop, im.w, im.h);
    jpegCrunch(o, 30);
    sharpenImg(o, 1.5f);
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) if (x % (o.w / 8) == 0 || y % (o.h / 6) == 0) o(x, y) = mixc(o(x, y), 0xFF40FF60, .35f);
    int md = minDim(o), t = std::max(2, md / 150), L0 = md / 8;
    int mx = o.w / 6, my = o.h / 6;
    uint32_t red = 0xFFFF3030;
    fillRect(o, mx, my, L0, t, red); fillRect(o, mx, my, t, L0, red);
    fillRect(o, o.w - mx - L0, my, L0, t, red); fillRect(o, o.w - mx - t, my, t, L0, red);
    fillRect(o, mx, o.h - my - t, L0, t, red); fillRect(o, mx, o.h - my - L0, t, L0, red);
    fillRect(o, o.w - mx - L0, o.h - my - t, L0, t, red); fillRect(o, o.w - mx - t, o.h - my - L0, t, L0, red);
    int sc = std::max(2, md / 90);
    drawTextCentered(o, o.w / 2, o.h - my + 2 * sc, "ENHANCE", sc, 0xFF40FF60, true);
    char buf[32]; snprintf(buf, sizeof buf, "ZOOM %d%%", (int)(zf * 100));
    drawText(o, mx, my - 10 * std::max(1, sc / 2), buf, std::max(1, sc / 2), 0xFF40FF60);
    im = o;
}

static void fxGlassBlock(Image& im, Rng& R) {
    Image src = im;
    int s = std::max(10, im.w / R.i(10, 18));
    float k = R.r(.4f, .9f);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float u = (float)(x % s) / s - .5f, v = (float)(y % s) / s - .5f;
            float sx = x - u * s * k * 2.2f, sy = y - v * s * k * 2.2f;
            uint32_t c = sampleBil(src, sx, sy);
            float edge = std::max(fabsf(u), fabsf(v));
            if (edge > .45f) c = mixc(c, 0xFFE8F0F4, .5f);
            c = mulc(c, 1.05f - (u + v) * .25f);
            im(x, y) = c;
        }
}

static void fxEmbroideredAntique(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, 1, 1);
    Noise N(R.i(1, 9999));
    float a = R.r(-.8f, -.3f);
    float lx = cosf(a), ly = sinf(a);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float gx = L[(size_t)y * im.w + std::min(im.w - 1, x + 1)] - L[(size_t)y * im.w + std::max(0, x - 1)];
            float gy = L[(size_t)std::min(im.h - 1, y + 1) * im.w + x] - L[(size_t)std::max(0, y - 1) * im.w + x];
            float e = .55f + (gx * lx + gy * ly) * 6 + (N.fbm(x * .08f, y * .08f, 2) - .5f) * .08f;
            static const uint32_t ginger[] = {0xFF3A1A08, 0xFF8A4A1C, 0xFFC0803C, 0xFFF0C890};
            uint32_t c = gradMap(ginger, 4, e * .7f + L[(size_t)y * im.w + x] * .3f);
            im(x, y) = c;
        }
    std::vector<float> E(L.size());
    for (int y = 1; y < im.h - 1; y++)
        for (int x = 1; x < im.w - 1; x++) {
            float gx = L[(size_t)y * im.w + x + 1] - L[(size_t)y * im.w + x - 1], gy = L[(size_t)(y + 1) * im.w + x] - L[(size_t)(y - 1) * im.w + x];
            E[(size_t)y * im.w + x] = sqrtf(gx * gx + gy * gy);
        }
    float th = .12f;
    for (size_t i = 0; i < E.size(); i++) if (E[i] > th && ((i / im.w + i % im.w) % 3 != 0)) im.p[i] = rgb(250, 246, 240);
}

static void fxInfiniteMirror(Image& im, Rng& R) {
    Image src = im;
    bool horiz = R.chance(.5f);
    int mode = R.i(0, 2);
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            int sx = x, sy = y;
            if (mode == 0) { if (horiz) { if (x > im.w / 2) sx = im.w - 1 - x; } else { if (y > im.h / 2) sy = im.h - 1 - y; } }
            else if (mode == 1) { if (x > im.w / 2) sx = im.w - 1 - x; if (y > im.h / 2) sy = im.h - 1 - y; }
            else { if (horiz) { if (x < im.w / 2) sx = im.w - 1 - x; } else { if (y < im.h / 2) sy = im.h - 1 - y; } }
            im(x, y) = src(sx, sy);
        }
}

static void fxTinyPlanetInverse(Image& im, Rng& R) {
    Image src = im;
    float cx = im.w * .5f, cy = im.h * .5f, Rr = sqrtf(cx * cx + cy * cy);
    float rot = R.r(0, 2 * PI_F);
    im = warpImg(src, im.w, im.h, [&](float x, float y, float& sx, float& sy) {
        float u = x / im.w, v = y / im.h;
        float a = u * 2 * PI_F + rot, r = (1 - v) * Rr;
        sx = cx + cosf(a) * r; sy = cy + sinf(a) * r;
    });
}

static void fxRecolorByCommittee(Image& im, Rng& R) {
    float h[5]; for (auto& v : h) v = R.r(0, 1);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float hh, s, v; rgb2hsv(im(x, y), hh, s, v);
            int region = (int)(N.fbm(x * 3.f / im.w, y * 3.f / im.h, 2) * 5 * 1.6f) % 5;
            im(x, y) = hsv2rgb(hh + h[region], std::max(s, .35f), v);
        }
}

static void fxInflate(Image& im, Rng& R) {
    Image src = im;
    float cx = im.w * .5f, cy = im.h * .5f;
    float s = R.r(1.8f, 2.6f);
    im = warpImg(src, im.w, im.h, [&](float x, float y, float& sx, float& sy) {
        float dx = (x - cx) / cx, dy = (y - cy) / cy;
        float d = sqrtf(dx * dx + dy * dy);
        if (d >= 1) { sx = x; sy = y; return; }
        float k = powf(d, s - 1) * .7f + .3f;
        sx = cx + dx * cx * k; sy = cy + dy * cy * k;
    });
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float dx = (x - cx) / cx, dy = (y - cy) / cy, d = sqrtf(dx * dx + dy * dy);
            if (d < 1) { float hl = expf(-((dx + .35f) * (dx + .35f) + (dy + .4f) * (dy + .4f)) * 18); im(x, y) = mixc(mulc(im(x, y), 1 - .35f * smoothstep(.6f, 1, d)), 0xFFFFFFFF, hl * .8f); }
        }
}

#include "effects_more.h"
#include "effects_original.h"

static const Effect kEffects[] = {
    {"GERRYMANDER", "The pixels held an election. The districts were drawn by a committee with a grudge.", fxGerrymander, true},
    {"PIXELS GO HOME", "Every pixel walks back to the part of the picture where its colour lives.", fxPixelsGoHome, true},
    {"GOSSIP", "Pixels pass their colour on. The story changes a little every time it's told.", fxGossip, true},
    {"LONELY PIXELS", "The pixels that didn't fit in left and formed a support group.", fxLonelyPixels, true},
    {"MEDIOCRITY", "Average pixels become perfectly average. Weird ones get weirder about it.", fxMediocrity, true},
    {"REDISTRIBUTION", "The brightest pixels give their brightness to the darkest. Colours stay put.", fxRedistribute, true},
    {"SHY", "The picture doesn't like being looked at.", fxShy, true},
    {"AMNESIA", "The boring bits were forgotten and remembered wrong.", fxAmnesia, true},
    {"EVAPORATE", "Bright pixels boil off and drift upward. Turn the heat down.", fxEvaporate, true},
    {"ECHO CHAMBER", "Pixels only listen to pixels that already agree with them.", fxEchoChamber, true},
    {"HOURGLASS", "The picture is draining through the middle. Time is running out for it.", fxHourglass, true},
    {"FOUR SEASONS", "A whole year happens from left to right.", fxFourSeasons, true},
    {"COLOUR CENSUS", "The picture filled in a census about its colours. Some answers were rude.", fxCensus, true},
    {"TIDIED THE DRAWER", "Chopped into tiles and put away neatly, sorted by colour.", fxTidyDrawer, true},
    {"WANDERING TILES", "Some tiles got bored, grew legs and wandered off.", fxWanderingTiles, true},
    {"HEAVY CLOTH", "Hung up to dry. The dark parts are heavier, so they sag.", fxHeavyCloth, true},
    {"PIXEL CITY", "Every pixel is a building. Brightness buys you more floors.", fxPixelCity, true},
    {"DEEP FRY", "Extra crispy. Served with lens flares and regret.", fxDeepFry},
    {"PIXEL SORT", "Alphabetizes each streak by how it feels.", fxPixelSort},
    {"HEAVY DARKNESS", "Dark pixels are denser. Physics has been informed.", fxHeavyDarkness},
    {"TELETEXT", "Page 888. Subtitles for the visually committed.", fxTeletext},
    {"CROSS STITCH", "Your nan made this. She is a bit disappointed.", fxCrossStitch},
    {"STAINED GLASS", "Holy. Leaded. Probably load-bearing.", fxStainedGlass},
    {"GOOGLY EYES", "Detected 0 faces. Added eyes anyway.", fxGooglyEyes},
    {"KNITWEAR", "Itchy. Made by an aunt who has never met you.", fxKnitwear},
    {"BRICKIFY", "Step on it barefoot. We dare you.", fxBrickify},
    {"LITTLE PLANET", "The whole thing, rolled into a ball and launched.", fxLittlePlanet},
    {"INSIDE OUT PLANET", "The planet, unrolled. Flat earthers rejoice.", fxTinyPlanetInverse},
    {"VELVET OIL PAINTING", "Bought at a truck stop at 3am. Worth every cent.", fxKuwahara},
    {"THERMAL CAMERA", "Your image is running a slight fever.", fxThermal},
    {"NIGHT VISION", "Tactical. Grainy. Probably a ghost.", fxNightVision},
    {"POCKET HANDHELD", "Four shades of pea soup.", fxGameBoy},
    {"FAX FROM 1994", "Sent from a law office. Arrived slightly wrong.", fxFax},
    {"PHOTOCOPY X9", "A copy of a copy of a copy of a copy of a...", fxPhotocopy},
    {"VHS TAPE", "Be kind. Rewind.", fxVHS},
    {"KALEIDOSCOPE", "Some-fold symmetry. Groovy. Sorry.", fxKaleidoscope},
    {"TOPO MAP", "Elevation derived entirely from vibes.", fxTopo},
    {"RORSCHACH", "What do you see? Wrong.", fxRorschach},
    {"SUNDAY COMICS", "The print guy was hungover. CMYK everywhere.", fxCMYK},
    {"DASHBOARD MELT", "Left it on the dashboard in July.", fxMelt},
    {"BEE STINGS", "Allergic reaction. Several bulges. Call someone.", fxBeeStings},
    {"ALPHABETIZE", "Every pixel, sorted by colour. Very tidy. No longer a picture.", fxAlphabetize},
    {"SELF MOSAIC", "Made of tiny copies of itself. All the way down.", fxSelfMosaic},
    {"DROSTE", "A picture in a picture in a picture in a pic...", fxDroste},
    {"ASCII", "Converted to text for your convenience.", fxAscii},
    {"HEX-A-GONE", "Bees did this.", fxHex},
    {"NEON EDGES", "Edge detection went to Vegas.", fxNeonEdges},
    {"TERMITES", "Something ate it. Something is still hungry.", fxTermites},
    {"BITPLANE", "Only a single bit survived. It doesn't remember much.", fxBitplane},
    {"OPENED IN NOTEPAD", "Opened in a text editor and saved. Oops.", fxCorrupt},
    {"CUBISM", "Picasso, but he only had a ruler.", fxCubism},
    {"IMPRESSIONISM", "Painted by a guy with 12,000 tiny brushes.", fxImpressionism},
    {"SPAGHETTIFY", "Every pixel became a noodle. Now with sauce.", fxSpaghetti},
    {"SCREEN DOOR", "Seen through grandma's porch screen. There's a fly.", fxScreenDoor},
    {"TOAST", "Lightly toasted. By which we mean on fire.", fxToast},
    {"MAKE IT RAIN", "Weather has been added. You're welcome.", fxRain},
    {"WATCHERS", "They see you. They all see you.", fxWatchers},
    {"BLAST PROCESSING", "Three bits per channel. Very fast. Very blue.", fxBlast},
    {"SIXTEEN COLOURS", "The 16 colours of the family computer.", fxSixteen},
    {"SEAM CARVE", "Content-aware squish, aggressively unaware.", fxSeam},
    {"SLIDING PUZZLE", "One piece is missing. Good luck.", fxSlidingPuzzle},
    {"SORT THE ROWS", "Rows lined up by brightness, like a school photo.", fxSortRows},
    {"LOW POLY", "Optimized for a 1998 graphics card.", fxLowPoly},
    {"PLUGHOLE", "Going down the drain. Slowly. Clockwise-ish.", fxPlughole},
    {"SLIT SCAN", "Somebody moved during the panorama.", fxSlitscan},
    {"DOT MATRIX", "Printed in the school library. With perforations.", fxDotMatrix},
    {"VAPORWAVE", "A E S T H E T I C. Plays in a mall nobody visits.", fxVapor},
    {"MICROWAVED", "Two minutes on high. Did not stir halfway.", fxMicrowave},
    {"CENSORED", "For legal reasons. Mostly the interesting bits.", fxCensored},
    {"MOTIVATIONAL POSTER", "Hang it in the break room. Nobody will notice.", fxPoster},
    {"ENHANCE", "Zoom. Enhance. ENHANCE. That's not how it works.", fxEnhance},
    {"GLASS BLOCKS", "Bathroom window privacy, now for everything.", fxGlassBlock},
    {"GINGERBREAD", "Baked into a biscuit and iced by a nervous child.", fxEmbroideredAntique},
    {"MIRROR MIRROR", "Folded in half. Twice, sometimes.", fxInfiniteMirror},
    {"RECOLOUR BY COMMITTEE", "Five people chose the colours. None of them agreed.", fxRecolorByCommittee},
    {"INFLATE", "Pumped full of air. Shiny. Do not pop.", fxInflate},
    {"MAGIC EYE", "Cross your eyes until it hurts. There's a picture in there. Allegedly.", fxMagicEye},
    {"CRT CLOSE-UP", "Nose pressed right up against the telly. Mum said you'd go square-eyed.", fxCRT},
    {"MUGSHOT", "Booked for crimes against composition.", fxMugshot},
    {"WANTED POSTER", "Nailed to a saloon door. Reward negotiable.", fxWanted},
    {"POLAROID", "Found in a shoebox. Nobody knows who took it.", fxPolaroid},
    {"TRADING CARD", "Holographic. Mint condition. Worth exactly nothing.", fxTradingCard},
    {"SUBTITLES", "Now a prestige drama. Somebody is whispering.", fxSubtitles},
    {"FRONT PAGE NEWS", "Extra! Extra! Read all about this picture!", fxNewspaper},
    {"DRAWN WITH A MOUSE", "Made in a paint program on a ball mouse. In 1998. At school.", fxMousePaint},
    {"2009 HDR PHOTO", "Every detail. All of it. At once. Forever.", fxHDR2009},
    {"TINY MODEL TOWN", "Shrunk down to a railway set. Mind the tiny people.", fxTiltShift},
    {"ANAMORPHIC OVERDOSE", "Blue lens flares on everything. Directed by somebody.", fxAnamorphic},
    {"UNDERWATER", "Glug glug. Watch out for the crab.", fxUnderwater},
    {"TRAIL CAM", "Captured at 3am. What are those eyes.", fxTrailCam},
    {"CCTV", "Footage obtained by the authorities. Grainy. Incriminating.", fxCCTV},
    {"BLUEPRINT", "Technical drawing. Not to scale. Not to anything.", fxBlueprint},
    {"CHALKBOARD", "Drawn in the last five minutes of class. Do not erase.", fxChalkboard},
    {"BANKNOTE", "Legal tender in exactly zero countries.", fxEngraving},
    {"JIGSAW", "1000 pieces. A few went under the sofa.", fxJigsaw},
    {"CRACKED SCREEN", "Dropped it face down. On concrete. Twice.", fxCracked},
    {"SPREADSHEET", "Every pixel is now a cell. Accounting is thrilled.", fxSpreadsheet},
    {"RIDGELINES", "Turned into a mountain range of lines. Very moody. Very album cover.", fxRidgelines},
    {"FILM REEL", "Projected in a barn in 1952. It caught fire a bit.", fxFilmReel},
    {"SPRINKLES", "Covered in hundreds and thousands. Mostly thousands.", fxSprinkles},
    {"FUSE BEADS", "Ironed by a child at a summer camp. Slightly melted thumb.", fxFuseBeads},
    {"HAUNTED", "Something else is in the picture. It's friendly. Probably.", fxHaunted},
    {"GREEN SCREEN FAIL", "Keyed out the wrong colour. Now it's in space. Or green.", fxGreenScreen},
    {"GALE FORCE WINDS", "Everything blew sideways. Hold onto your pixels.", fxWind},
    {"DIAL-UP", "Still loading. Please don't pick up the phone.", fxDialup},
    {"FILM NEGATIVE", "Hold it up to the light. Squint.", fxNegative},
    {"DARKROOM ACCIDENT", "Somebody opened the door. The lights came on. Art happened.", fxSolarize},
    {"STRETCHED TO FILL", "The rest didn't load, so we stretched one row. Nobody will notice.", fxStretchRow},
    {"WORD SALAD", "Rewritten entirely in words. Mostly SOUP.", fxWordSalad},
    {"MOSS", "Left outside for a damp season. Mushrooms moved in.", fxMoss},
};
static const int kNumEffects = (int)(sizeof kEffects / sizeof kEffects[0]);

/* demo picture so there's something to ruin on launch */
static Image makeDemo(int w, int h) {
    Image im(w, h);
    Noise N(7);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float t = (float)y / h;
            im(x, y) = mixc(rgb(70, 140, 230), rgb(250, 200, 160), t * 1.2f);
        }
    fillCircle(im, w * .8f, h * .22f, h * .09f, rgb(255, 230, 90));
    for (int k = 0; k < 4; k++) {
        float cx = w * (.1f + k * .22f), cy = h * (.15f + (k & 1) * .08f);
        for (int b = 0; b < 4; b++) fillCircle(im, cx + b * h * .05f, cy + (b & 1) * h * .015f, h * .045f, rgb(250, 250, 255), .9f);
    }
    for (int x = 0; x < w; x++) {
        float hy = h * (.62f + .08f * (N.fbm(x * .006f, .5f, 3) - .5f) * 2);
        for (int y = (int)hy; y < h; y++) im(x, y) = mixc(rgb(90, 170, 70), rgb(40, 100, 40), (y - hy) / (h - hy));
    }
    float hx = w * .14f, hy = h * .5f, hw = w * .2f, hh = h * .2f;
    fillRect(im, (int)hx, (int)hy, (int)hw, (int)hh, rgb(200, 70, 60));
    fillTri(im, hx - w * .02f, hy, hx + hw + w * .02f, hy, hx + hw * .5f, hy - h * .15f, rgb(90, 50, 40));
    fillRect(im, (int)(hx + hw * .4f), (int)(hy + hh * .45f), (int)(hw * .2f), (int)(hh * .55f), rgb(80, 50, 30));
    fillRect(im, (int)(hx + hw * .1f), (int)(hy + hh * .2f), (int)(hw * .2f), (int)(hh * .25f), rgb(180, 220, 250));
    fillRect(im, (int)(hx + hw * .7f), (int)(hy + hh * .2f), (int)(hw * .2f), (int)(hh * .25f), rgb(180, 220, 250));
    float fx = w * .62f, fy = h * .58f, fr = h * .22f;
    fillCircle(im, fx + fr * .06f, fy + fr * .08f, fr, rgb(0, 0, 0), .3f);
    fillCircle(im, fx, fy, fr, rgb(40, 30, 20));
    fillCircle(im, fx, fy, fr * .95f, rgb(255, 210, 60));
    fillEllipse(im, fx - fr * .35f, fy - fr * .25f, fr * .12f, fr * .2f, 0, rgb(30, 20, 20));
    fillEllipse(im, fx + fr * .35f, fy - fr * .25f, fr * .12f, fr * .2f, 0, rgb(30, 20, 20));
    for (int i = 0; i <= 20; i++) {
        float a0 = .2f * PI_F + .6f * PI_F * i / 20, a1 = .2f * PI_F + .6f * PI_F * (i + 1) / 20;
        if (i < 20) drawLine(im, fx + cosf(a0) * fr * .55f, fy + sinf(a0) * fr * .55f, fx + cosf(a1) * fr * .55f, fy + sinf(a1) * fr * .55f, fr * .08f, rgb(30, 20, 20));
    }
    fillCircle(im, fx - fr * .6f, fy + fr * .15f, fr * .13f, rgb(255, 120, 100), .5f);
    fillCircle(im, fx + fr * .6f, fy + fr * .15f, fr * .13f, rgb(255, 120, 100), .5f);
    uint32_t bal[3] = {rgb(230, 40, 80), rgb(60, 120, 240), rgb(250, 160, 30)};
    for (int k = 0; k < 3; k++) {
        float bx = w * (.88f + (k - 1) * .045f), by = h * (.42f + (k & 1) * .06f);
        drawLine(im, bx, by + h * .05f, w * .9f, h * .8f, 1.5f, rgb(60, 60, 60));
        fillEllipse(im, bx, by, h * .04f, h * .05f, 0, bal[k]);
        fillCircle(im, bx - h * .012f, by - h * .018f, h * .01f, 0xFFFFFFFF, .6f);
    }
    int sc = std::max(2, w / 160);
    drawText(im, (int)(w * .05f), (int)(h * .86f), "FUNT", sc * 2, rgb(255, 240, 120), true);
    return im;
}
