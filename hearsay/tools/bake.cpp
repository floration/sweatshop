// bake.cpp - cuts the game's sounds out of long field and foley recordings.
//   bake survey <rawdir> <outdir>               lists every hit in every recording and draws spectrogram sheets (PNG)
//   bake cut <rawdir> <cuts.txt> <samples.bin> [sheetdir]   cleans, cuts, layers and packs them
// Everything ends up mono 48 kHz. Tape hiss is taken out by spectral subtraction against each recording's own quiet parts.
#define _CRT_SECURE_NO_WARNINGS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>
typedef std::vector<float> Buf; typedef std::complex<float> cpx; static const int RATE = 48000; static const float PI = 3.14159265f;

static bool readAll(const std::string& p, std::vector<uint8_t>& d) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); d.resize(n > 0 ? n : 0); size_t g = d.empty() ? 0 : fread(d.data(), 1, d.size(), f); fclose(f); return g == d.size() && g > 0; }

// PCM 8/16/24/32 or float WAV, any channel count, mixed to mono and resampled with a windowed sinc.
static bool loadWav(const std::string& path, Buf& out, std::string* info = 0) {
    std::vector<uint8_t> d; if (!readAll(path, d) || d.size() < 44 || memcmp(d.data(), "RIFF", 4) || memcmp(d.data() + 8, "WAVE", 4)) return false;
    int fmt = 0, ch = 0, bits = 0; uint32_t sr = 0; size_t dat = 0, dn = 0;
    for (size_t p = 12; p + 8 <= d.size();) { uint32_t n; memcpy(&n, &d[p + 4], 4); size_t left = d.size() - p - 8, m = std::min<size_t>(n, left);
        if (!memcmp(&d[p], "fmt ", 4) && m >= 16) { uint16_t a, b, c; memcpy(&a, &d[p + 8], 2); memcpy(&b, &d[p + 10], 2); memcpy(&sr, &d[p + 12], 4); memcpy(&c, &d[p + 22], 2); if (a == 0xFFFE && m >= 26) memcpy(&a, &d[p + 32], 2); fmt = a; ch = b; bits = c; }
        if (!memcmp(&d[p], "data", 4)) { dat = p + 8; dn = m; } p += 8 + m + (m & 1); }
    if (!dat || ch < 1 || ch > 8 || sr < 8000 || sr > 400000 || !(fmt == 1 || (fmt == 3 && bits == 32)) || !(bits == 8 || bits == 16 || bits == 24 || bits == 32)) return false;
    int bs = bits / 8; size_t n = dn / (bs * ch); Buf m(n); for (size_t i = 0; i < n; i++) { float s = 0; for (int c = 0; c < ch; c++) { const uint8_t* q = &d[dat + (i * ch + c) * bs]; float v;
        if (fmt == 3) memcpy(&v, q, 4); else if (bits == 8) v = (q[0] - 128) / 128.0f; else if (bits == 16) v = (int16_t)(q[0] | q[1] << 8) / 32768.0f; else if (bits == 24) v = (float)((int32_t)((uint32_t)q[0] << 8 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 24) / 2147483648.0); else { int32_t x; memcpy(&x, q, 4); v = (float)(x / 2147483648.0); } s += v; } m[i] = s / ch; }
    if (info) { char b[96]; snprintf(b, 96, "%u Hz %d bit %d ch %.2f s", sr, bits, ch, n / (double)sr); *info = b; }
    if (sr == (uint32_t)RATE) { out.swap(m); return true; }
    double step = sr / (double)RATE, cut = step > 1 ? 1 / step : 1; int half = (int)ceil(16 / cut); out.resize((size_t)(n / step));
    static const int TB = 4096; std::vector<float> tab(half * TB / 16 + TB); for (size_t i = 0; i < tab.size(); i++) { double x = i / (double)TB * 16; if (x >= half) { tab[i] = 0; continue; } double a = PI * x * cut, w = 0.5 + 0.5 * cos(PI * x / half); tab[i] = (float)((x < 1e-9 ? 1 : sin(a) / a) * cut * w); }
    for (size_t i = 0; i < out.size(); i++) { double c = i * step; long a = std::max<long>(0, (long)ceil(c - half)), b = std::min<long>((long)n - 1, (long)floor(c + half)); double s = 0; for (long k = a; k <= b; k++) { size_t t = (size_t)(fabs(k - c) * TB / 16); if (t < tab.size()) s += m[k] * tab[t]; } out[i] = (float)s; }
    return true;
}

static void fft(cpx* a, int n, bool inv) {
    for (int i = 1, j = 0; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (int L = 2; L <= n; L <<= 1) { float an = 2 * PI / L * (inv ? 1 : -1); cpx w(cosf(an), sinf(an)); for (int i = 0; i < n; i += L) { cpx x(1, 0); for (int k = 0; k < L / 2; k++) { cpx u = a[i + k], v = a[i + k + L / 2] * x; a[i + k] = u + v; a[i + k + L / 2] = u - v; x *= w; } } }
    if (inv) for (int i = 0; i < n; i++) a[i] /= (float)n;
}

// Spectral subtraction. The noise print is each band's quiet-percentile level across the whole recording.
// Only the stretches in `need` (seconds) are cleaned; the print is taken from every fourth frame of everything.
static void denoise(Buf& s, float amount, const std::vector<std::pair<float, float> >& need) {
    if (amount <= 0) return; const int W = 1024, H = 256; int F = (int)(s.size() / H) + 5; if (F < 24) return; std::vector<float> win(W); for (int i = 0; i < W; i++) win[i] = 0.5f - 0.5f * cosf(2 * PI * i / W);
    std::vector<char> want(F, 0); for (auto& r : need) for (int f = std::max(0, (int)((r.first - 0.3f) * RATE / H)); f < F && f < (int)((r.second + 0.2f) * RATE / H); f++) want[f] = 1;
    std::vector<std::vector<cpx> > X(F); for (int f = 0; f < F; f++) { if (!want[f] && (f & 3)) continue; X[f].resize(W); for (int i = 0; i < W; i++) { long p = (long)(f - 3) * H + i; X[f][i] = p >= 0 && p < (long)s.size() ? s[p] * win[i] : 0; } fft(X[f].data(), W, false); }
    std::vector<float> noise(W / 2 + 1), tmp; for (int b = 0; b <= W / 2; b++) { tmp.clear(); for (int f = 4; f < F - 4; f += 4) { float m = std::abs(X[f][b]); if (m > 1e-9f) tmp.push_back(m); } if (tmp.size() < 8) { noise[b] = 0; continue; } size_t k = tmp.size() * 15 / 100; std::nth_element(tmp.begin(), tmp.begin() + k, tmp.end()); noise[b] = tmp[k] * 1.9f; }
    for (int f = 0; f < F; f++) if (!want[f]) X[f].assign(W, cpx(0, 0));
    std::vector<std::vector<float> > G(F, std::vector<float>(W / 2 + 1)); for (int f = 0; f < F; f++) if (want[f]) for (int b = 0; b <= W / 2; b++) { float m = 0; int c = 0; for (int k = -2; k <= 2; k++) if (b + k >= 0 && b + k <= W / 2) { m += std::norm(X[f][b + k]); c++; } m = sqrtf(m / c); float r = noise[b] * amount / (m + 1e-9f); G[f][b] = std::max(0.03f, 1 - r * r); }
    for (int b = 0; b <= W / 2; b++) { float g = 0; for (int f = 0; f < F; f++) { g = std::max(G[f][b], g * 0.72f); G[f][b] = g; } }   // let tails ring out instead of chopping them
    Buf o(s.size(), 0.0f); for (int f = 0; f < F; f++) { if (!want[f]) continue; for (int b = 0; b < W; b++) X[f][b] *= G[f][b <= W / 2 ? b : W - b]; fft(X[f].data(), W, true); for (int i = 0; i < W; i++) { long p = (long)(f - 3) * H + i; if (p >= 0 && p < (long)o.size()) o[p] += X[f][i].real() * win[i] / 1.5f; } }
    s.swap(o);
}

// ------------------------------------------------------------------ pictures
struct Img { int w, h; std::vector<uint8_t> p; Img(int W, int H) : w(W), h(H), p(W * H * 3, 10) {} void set(int x, int y, int r, int g, int b) { if (x < 0 || y < 0 || x >= w || y >= h) return; uint8_t* q = &p[(y * w + x) * 3]; q[0] = (uint8_t)r; q[1] = (uint8_t)g; q[2] = (uint8_t)b; } };
static void be(std::vector<uint8_t>& o, uint32_t v) { for (int i = 3; i >= 0; i--) o.push_back((uint8_t)(v >> (i * 8))); }
static bool savePng(const std::string& path, const Img& m) {
    uint32_t ct[256]; for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; ct[i] = c; }
    std::vector<uint8_t> raw, z, o; for (int y = 0; y < m.h; y++) { raw.push_back(0); raw.insert(raw.end(), m.p.begin() + y * m.w * 3, m.p.begin() + (y + 1) * m.w * 3); }
    z.push_back(0x78); z.push_back(1); for (size_t i = 0; i < raw.size();) { size_t n = std::min<size_t>(65535, raw.size() - i); z.push_back(i + n >= raw.size()); z.push_back(n & 255); z.push_back((uint8_t)(n >> 8)); z.push_back(~n & 255); z.push_back((uint8_t)(~n >> 8)); z.insert(z.end(), raw.begin() + i, raw.begin() + i + n); i += n; }
    uint32_t a = 1, b = 0; for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; } be(z, b << 16 | a);
    const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; o.assign(sig, sig + 8);
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { be(o, (uint32_t)d.size()); size_t s = o.size(); o.insert(o.end(), t, t + 4); o.insert(o.end(), d.begin(), d.end()); uint32_t c = ~0u; for (size_t i = s; i < o.size(); i++) c = ct[(c ^ o[i]) & 255] ^ (c >> 8); be(o, ~c); };
    std::vector<uint8_t> h; be(h, m.w); be(h, m.h); h.push_back(8); h.push_back(2); h.push_back(0); h.push_back(0); h.push_back(0); chunk("IHDR", h); chunk("IDAT", z); chunk("IEND", std::vector<uint8_t>());
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; fwrite(o.data(), 1, o.size(), f); fclose(f); return true;
}
// 3x5 digits and a few letters are enough to label a sheet
static void label(Img& m, int x, int y, const std::string& s) {
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 700; bi.bmiHeader.biHeight = -18; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm) { DeleteDC(dc); return; } HGDIOBJ ob = SelectObject(dc, bm); HFONT fo = CreateFontA(14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, NONANTIALIASED_QUALITY, FIXED_PITCH, "Consolas"); HGDIOBJ of = SelectObject(dc, fo); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255)); TextOutA(dc, 0, 1, s.c_str(), (int)s.size()); GdiFlush();
    for (int j = 0; j < 18; j++) for (int i = 0; i < 700; i++) if (((uint32_t*)bits)[j * 700 + i] & 0xffffff) m.set(x + i, y + j, 255, 255, 255); SelectObject(dc, of); SelectObject(dc, ob); DeleteObject(fo); DeleteObject(bm); DeleteDC(dc);
}
// A row: spectrogram (log frequency, 60 Hz to 20 kHz) with the level under it and a tick every second (or tenth).
static void row(Img& m, int x0, int y0, int w, const Buf& s, const std::string& name) {
    const int SH = 150, EH = 44, W = 1024; double dur = s.size() / (double)RATE; std::vector<cpx> X(W); float pk = 1e-6f; for (float v : s) pk = std::max(pk, fabsf(v));
    for (int x = 0; x < w; x++) { long c = (long)(x * (double)s.size() / w); for (int i = 0; i < W; i++) { long p = c + i - W / 2; X[i] = p >= 0 && p < (long)s.size() ? s[p] / pk * (0.5f - 0.5f * cosf(2 * PI * i / W)) : 0; } fft(X.data(), W, false);
        for (int y = 0; y < SH; y++) { float f = 60 * powf(20000 / 60.0f, 1 - y / (float)SH), b = f * W / RATE; int i = (int)b; float mag = std::abs(X[i]) * (1 - b + i) + std::abs(X[i + 1]) * (b - i), v = (20 * log10f(mag / 200 + 1e-7f) + 80) / 80; v = std::min(1.0f, std::max(0.0f, v)); m.set(x0 + x, y0 + 18 + y, (int)(255 * std::min(1.0f, v * 1.7f)), (int)(255 * std::max(0.0f, v * 1.6f - 0.5f)), (int)(255 * std::max(0.0f, v < 0.4f ? v * 1.4f : v * 2.2f - 1.2f))); }
        long c1 = (long)((x + 1) * (double)s.size() / w); float e = 0; for (long k = c; k < c1; k++) e = std::max(e, fabsf(s[k]) / pk); int h = (int)(EH * std::min(1.0f, std::max(0.0f, (20 * log10f(e + 1e-6f) + 60) / 60))); for (int y = 0; y < h; y++) m.set(x0 + x, y0 + 18 + SH + EH - y, 90, 200, 170); }
    double st = dur > 3 ? 1 : 0.1; for (double t = 0; t < dur; t += st) { int x = (int)(t / dur * w); for (int y = 0; y < 7; y++) m.set(x0 + x, y0 + 18 + SH + EH - y, 255, 255, 255); if (((int)(t / st + .5)) % 5 == 0) for (int y = 0; y < 14; y++) m.set(x0 + x, y0 + 18 + SH + EH - y, 255, 255, 80); } label(m, x0 + 2, y0, name);
}
static const int ROWH = 222;

static float dB(float x) { return 20 * log10f(x + 1e-7f); }
static void survey(const std::string& raw, const std::string& out) {
    std::vector<std::string> names; WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((raw + "\\*.wav").c_str(), &fd); if (h != INVALID_HANDLE_VALUE) { do names.push_back(fd.cFileName); while (FindNextFileA(h, &fd)); FindClose(h); } std::sort(names.begin(), names.end());
    std::vector<Buf> bufs(names.size()); std::vector<std::string> info(names.size()); std::vector<std::string> rep(names.size()); std::atomic<int> nx(0); std::vector<std::thread> th; int T = std::max(1, std::min(8, (int)std::thread::hardware_concurrency() - 2));
    for (int t = 0; t < T; t++) th.emplace_back([&] { for (int i; (i = nx++) < (int)names.size();) { char b[256]; if (!loadWav(raw + "\\" + names[i], bufs[i], &info[i])) { rep[i] = names[i] + ": not a readable wav\n"; bufs[i].clear(); continue; }
        const Buf& s = bufs[i]; const int H = 240; std::vector<float> e; for (size_t p = 0; p + H <= s.size(); p += H) { float a = 0; for (int k = 0; k < H; k++) a = std::max(a, fabsf(s[p + k])); e.push_back(a); } std::vector<float> so = e; std::sort(so.begin(), so.end()); if (so.empty()) continue; float fl = so[so.size() / 10], pk = so.back();
        snprintf(b, 256, "%s: %s, floor %.0f dB, peak %.0f dB\n  hits (start s, peak dB, ms until 20 dB down): ", names[i].c_str(), info[i].c_str(), dB(fl), dB(pk)); rep[i] = b; int cnt = 0;
        for (size_t k = 3; k + 4 < e.size() && cnt < 60; k++) { float before = std::max(e[k - 1], std::max(e[k - 2], e[k - 3])), after = std::max(e[k], std::max(e[k + 1], e[k + 2])); if (after > before * 2.5f && after > fl * 5 && after > pk * 0.05f) { size_t q = k; float mx = after; for (; q < e.size(); q++) { mx = std::max(mx, e[q]); if (e[q] < mx * 0.1f) break; } snprintf(b, 256, "%.3f %.0f %d | ", k * H / (double)RATE, dB(mx), (int)((q - k) * 5)); rep[i] += b; cnt++; k += 11; } } rep[i] += "\n"; } });
    for (auto& t : th) t.join(); th.clear(); FILE* f = fopen((out + "\\survey.txt").c_str(), "w"); if (f) { for (auto& r : rep) fputs(r.c_str(), f); fclose(f); }
    const int PER = 5; int pages = ((int)names.size() + PER - 1) / PER; nx = 0; for (int t = 0; t < T; t++) th.emplace_back([&] { for (int p; (p = nx++) < pages;) { Img m(1500, ROWH * PER); for (int k = 0; k < PER && p * PER + k < (int)names.size(); k++) if (!bufs[p * PER + k].empty()) row(m, 0, k * ROWH, 1500, bufs[p * PER + k], names[p * PER + k] + "  " + info[p * PER + k]); char b[64]; snprintf(b, 64, "\\survey_%02d.png", p); savePng(out + b, m); } }); for (auto& t : th) t.join();
    printf("surveyed %d recordings\n", (int)names.size());
}

// ------------------------------------------------------------------ cutting
struct Layer { std::string file; float start, len, gain, at, hp, lp, dn, decay, in, out, rate; bool snap; };
struct Clip { std::string name; bool loop; std::vector<Layer> layers; Buf s; };
static void biquad(Buf& s, float fc, bool high) {   // 12 dB/oct Butterworth
    float w = 2 * PI * fc / RATE, cs = cosf(w), al = sinf(w) / 1.41421f, a0 = 1 + al, b1 = high ? -(1 + cs) / a0 : (1 - cs) / a0, b0 = fabsf(b1) / 2, a1 = -2 * cs / a0, a2 = (1 - al) / a0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    for (float& v : s) { float y = b0 * v + b1 * x1 + b0 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = v; y2 = y1; y1 = y; v = y; }
}
static float peakOf(const Buf& s) { float p = 1e-7f; for (float v : s) p = std::max(p, fabsf(v)); return p; }
static float rms30(const Buf& s) { const int W = 1440; double best = 0, a = 0; for (size_t i = 0; i < s.size(); i++) { a += s[i] * (double)s[i]; if (i >= W) a -= s[i - W] * (double)s[i - W]; best = std::max(best, a); } return (float)sqrt(best / W); }
static int cut(const std::string& raw, const char* list, const char* out, const char* sheets) {
    std::vector<Clip> clips; FILE* f = fopen(list, "r"); if (!f) { printf("no %s\n", list); return 1; } char l[512]; int ln = 0;
    while (fgets(l, sizeof l, f)) { ln++; char a[64], opt[8][32]; float st, le, ga; if (l[0] == '#') continue; int n = sscanf(l, "%63s", a); if (n < 1) continue;
        if (!strcmp(a, "clip") || !strcmp(a, "loop")) { Clip c; c.loop = a[0] == 'l'; char nm[64]; if (sscanf(l, "%*s %11s", nm) != 1) { printf("line %d: clip without a name\n", ln); fclose(f); return 1; } c.name = nm; clips.push_back(c); continue; }
        n = sscanf(l, "%63s %f %f %f %31s %31s %31s %31s %31s %31s %31s %31s", a, &st, &le, &ga, opt[0], opt[1], opt[2], opt[3], opt[4], opt[5], opt[6], opt[7]); if (n < 4 || clips.empty()) { printf("line %d: cannot read '%s'\n", ln, l); fclose(f); return 1; }
        Layer y = { a, st, le, ga, 0, 0, 0, 0, 0, 1, 40, 1, true }; for (int i = 0; i < n - 4; i++) { char* e = strchr(opt[i], '='); float v = e ? (float)atof(e + 1) : 0; if (e) *e = 0; std::string k = opt[i];
            if (k == "at") y.at = v; else if (k == "hp") y.hp = v; else if (k == "lp") y.lp = v; else if (k == "dn") y.dn = v; else if (k == "decay") y.decay = v; else if (k == "in") y.in = v; else if (k == "out") y.out = v; else if (k == "rate") y.rate = v; else if (k == "nosnap") y.snap = false; else { printf("line %d: what is %s?\n", ln, opt[i]); fclose(f); return 1; } }
        clips.back().layers.push_back(y); } fclose(f);
    typedef std::pair<std::string, float> Key; std::map<Key, Buf> src; for (auto& c : clips) for (auto& y : c.layers) src[Key(y.file, y.dn)]; std::vector<std::pair<const Key, Buf>*> work; for (auto& e : src) work.push_back(&e); std::atomic<int> nx(0), bad(0); std::vector<std::thread> th;
    for (int t = 0; t < 6; t++) th.emplace_back([&] { for (int i; (i = nx++) < (int)work.size();) { if (!loadWav(raw + "\\" + work[i]->first.first + ".wav", work[i]->second)) { printf("cannot read %s\n", work[i]->first.first.c_str()); bad++; } else { std::vector<std::pair<float, float> > need; for (auto& c : clips) for (auto& y : c.layers) if (Key(y.file, y.dn) == work[i]->first) need.push_back(std::make_pair(y.start, y.start + y.len * y.rate + 0.6f)); denoise(work[i]->second, work[i]->first.second, need); } } }); for (auto& t : th) t.join(); if (bad) return 1;
    for (auto& c : clips) { for (auto& y : c.layers) {
            const Buf& s = src[Key(y.file, y.dn)]; const float XF = 0.5f; long pre = (long)(0.03f * RATE), a = (long)(y.start * RATE), want = (long)((y.len + (c.loop ? XF : 0)) * RATE * y.rate), a0 = std::max<long>(0, a - pre); if (a + want > (long)s.size()) want = (long)s.size() - a; if (want < 100) { printf("%s: cut is outside %s\n", c.name.c_str(), y.file.c_str()); return 1; }
            Buf b(s.begin() + a0, s.begin() + a + want); if (y.hp > 0) biquad(b, y.hp, true); if (y.lp > 0) biquad(b, y.lp, false); long skip = a - a0;
            if (y.snap && !c.loop) { float pk = 0; long lim = std::min<long>((long)b.size(), skip + RATE / 10); for (long i = skip; i < lim; i++) pk = std::max(pk, fabsf(b[i])); long i = skip; while (i < lim && fabsf(b[i]) < pk * 0.1f) i++; skip = std::max<long>(0, i - 72); } b.erase(b.begin(), b.begin() + skip);
            if (y.rate != 1) { Buf q((size_t)(b.size() / y.rate)); for (size_t i = 0; i < q.size(); i++) { float p = i * y.rate; size_t k = (size_t)p; float fr = p - k; q[i] = b[k] * (1 - fr) + (k + 1 < b.size() ? b[k + 1] : 0) * fr; } b.swap(q); }
            if (c.loop) { long X = (long)(XF * RATE), n = (long)b.size() - X; for (long i = 0; i < X; i++) { float t = i / (float)X; b[i] = b[i] * sqrtf(t) + b[n + i] * sqrtf(1 - t); } b.resize(n); }
            else { long n = (long)b.size(), fi = std::max<long>(1, (long)(y.in * RATE / 1000)), fo = std::max<long>(1, std::min<long>(n, (long)(y.out * RATE / 1000))); for (long i = 0; i < n; i++) { float g = 1; if (i < fi) g *= i / (float)fi; if (i > n - fo) { float t = (n - i) / (float)fo; g *= t * t * (3 - 2 * t); } if (y.decay > 0) g *= expf(-(i / (float)RATE) / y.decay); b[i] *= g; } }
            float g = y.gain / peakOf(b); size_t at = (size_t)(y.at * RATE); if (c.s.size() < at + b.size()) c.s.resize(at + b.size(), 0.0f); for (size_t i = 0; i < b.size(); i++) c.s[at + i] += b[i] * g; }
        float g = 0.98f / peakOf(c.s); for (float& v : c.s) v *= g; }
    f = fopen(out, "wb"); if (!f) { printf("cannot write %s\n", out); return 1; } uint32_t n = (uint32_t)clips.size(); fwrite("HSND", 1, 4, f); fwrite(&n, 4, 1, f); size_t tot = 0;
    for (auto& c : clips) { char nm[12] = {}; strncpy(nm, c.name.c_str(), 11); uint32_t h[2] = { (uint32_t)c.s.size(), c.loop ? 1u : 0u }; fwrite(nm, 1, 12, f); fwrite(h, 4, 2, f); std::vector<int16_t> q(c.s.size()); for (size_t i = 0; i < q.size(); i++) q[i] = (int16_t)lrintf(c.s[i] * 32767); fwrite(q.data(), 2, q.size(), f); tot += q.size(); printf("  %-9s %.2f s  loudest 30 ms %.3f\n", c.name.c_str(), c.s.size() / (float)RATE, rms30(c.s)); }
    fclose(f); printf("cut %u clips, %.1f s, %.1f MB\n", n, tot / (float)RATE, tot * 2 / 1048576.0);
    if (sheets) { const int PER = 10; for (int p = 0; p * PER < (int)clips.size(); p++) { Img m(1500, ROWH * 5); for (int k = 0; k < PER && p * PER + k < (int)clips.size(); k++) { Clip& c = clips[p * PER + k]; char b[96]; snprintf(b, 96, "%s  %.2f s", c.name.c_str(), c.s.size() / (float)RATE); row(m, (k & 1) * 755, (k / 2) * ROWH, 740, c.s, b); } char b[64]; snprintf(b, 64, "\\clips_%d.png", p); savePng(std::string(sheets) + b, m); } }
    return 0;
}

int main(int c, char** v) {
    if (c >= 5 && !strcmp(v[1], "cut")) return cut(v[2], v[3], v[4], c > 5 ? v[5] : 0);
    if (c >= 4 && !strcmp(v[1], "survey")) { survey(v[2], v[3]); return 0; }
    printf("bake survey <rawdir> <outdir>\n"); return 1;
}
