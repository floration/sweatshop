// process.h - calibration frames, stacking, background extraction, stretching and the client's quality report.
#pragma once
#include "sim.h"
#include "canvas.h"

// ============================================================ calibration masters for one night
// Darks are shot at the end of the night (uncooled sensors are colder then, so the dark current no longer matches).
static void makeCalibration(SimCtx& S, NightCal& cal, float exp, int nDark, int nFlat, int nBias, float tEnd, bool panel, RNG& rng) {
    const Rig& r = S.rig; int W = S.W, H = S.H, C = S.C, N = W * H; float kk = r.k * r.k;
    cal.nDark = nDark; cal.nFlat = nFlat; cal.nBias = nBias; cal.exp = exp; cal.skyFlat = !panel;
    float Tend = nightTemp(S.cond, tEnd, S.day);
    float sensT = CAMERAS[r.camera].cooled < 0 ? r.sensorT : r.sensorT + (Tend - S.cond.T0);
    cal.darkT = sensT;
    float dr = darkRate(r, sensT);
    cal.bias.clear(); cal.biasL.clear(); cal.dark.clear(); cal.darkL.clear(); cal.flat.clear(); cal.flatL.clear();
    if (nBias > 0) {
        cal.bias.assign(C * N, 0); cal.biasL.assign(C * LM * LM, 0);
        float sd = r.rn / sqrtf((float)nBias);
        for (int i = 0; i < C * N; i++) cal.bias[i] = r.bias + sd / r.k * rng.gauss();
        for (int i = 0; i < C * LM * LM; i++) cal.biasL[i] = r.bias + sd * rng.gauss();
    }
    if (nDark > 0) {
        cal.dark.assign(C * N, 0); cal.darkL.assign(C * LM * LM, 0);
        for (int p = 0; p < N; p++) {
            float e = dr * exp * S.hot[p] + S.glow[p] * exp; float sd = sqrtf((e + r.rn * r.rn) / (kk * nDark));
            for (int ch = 0; ch < C; ch++) cal.dark[ch * N + p] = r.bias + e + sd * rng.gauss();
        }
        for (int p = 0; p < LM * LM; p++) {
            float e = dr * exp * S.hotL[p] + S.glowL[p] * exp; float sd = sqrtf((e + r.rn * r.rn) / nDark);
            for (int ch = 0; ch < C; ch++) cal.darkL[ch * LM * LM + p] = r.bias + e + sd * rng.gauss();
        }
        cal.darkNoise = sqrtf((dr * exp + r.rn * r.rn) / nDark);
    }
    if (nFlat > 0) {
        // flats: the panel (or dawn sky) at about half full well. Its own unevenness is baked into the master.
        float level = r.fw * 0.5f;
        float unev = panel ? r.flatUnev : 0.035f; float ang = rng.f() * 2 * PI;
        bool sub = nBias > 0 || nDark > 0;   // subtract the offset from the flats (bias or dark-flats)
        cal.flat.assign(C * N, 1); cal.flatL.assign(LM * LM, 1);
        double mean = 0;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            float nx = (x + 0.5f) / W - 0.5f, ny = (y + 0.5f) / H - 0.5f;
            float u = 1 + unev * 2 * (nx * cosf(ang) + ny * sinf(ang));
            float v = S.flat[y * W + x] * u * level;
            for (int ch = 0; ch < C; ch++) {
                float sd = sqrtf(v / (kk * nFlat));
                float m = v + sd * rng.gauss() + (sub ? 0 : r.bias);
                cal.flat[ch * N + y * W + x] = m;
            }
            mean += S.flat[y * W + x] * u * level + (sub ? 0 : r.bias);
        }
        mean /= N;
        for (auto& v : cal.flat) v = (float)(v / mean);
        for (int y = 0; y < LM; y++) for (int x = 0; x < LM; x++) {
            float v = S.flatL[y * LM + x] * level; float sd = sqrtf(v / nFlat);
            cal.flatL[y * LM + x] = (float)((v + sd * rng.gauss() + (sub ? 0 : r.bias)) / mean);
        }
    }
    cal.lightT = r.sensorT;
}

// ============================================================ stacking
enum StackMethod { SM_AVERAGE, SM_MEDIAN, SM_SIGMA };
static const char* STACK_NAMES[] = { "Average", "Median", "Sigma-clip" };
struct StackSettings { bool useDark = true, useFlat = true, useBias = true; int method = SM_SIGMA; bool bgExtract = false; float maxFwhmRel = 3.0f; bool rejClouds = false; };
struct StackOut { int W = 0, H = 0, C = 0, n = 0; std::vector<float> img, L; float totalExp = 0; std::vector<int> used; };

struct Project {
    int target = 0; Rig rig; ProjectGeom g; int W = 0, H = 0, C = 0;
    std::vector<Frame> frames; std::vector<NightCal> cals; std::vector<int> calSite; std::vector<int> nightDay;
    bool dithered = false; float maxDriftPx = 0; float gradG = 0; int bortle = 9;
    int subsTotal = 0;
};

static void calibrateDisplay(const Project& P, const Frame& F, const StackSettings& st, std::vector<float>& out) {
    int N = P.W * P.H, C = P.C; out = F.d;
    const NightCal& cal = P.cals[F.night];
    const std::vector<float>* sub = 0;
    if (st.useDark && !cal.dark.empty()) sub = &cal.dark; else if (st.useBias && !cal.bias.empty()) sub = &cal.bias;
    if (sub) for (int i = 0; i < C * N; i++) out[i] -= (*sub)[i];
    if (st.useFlat && !cal.flat.empty()) for (int i = 0; i < C * N; i++) out[i] /= tmax(0.05f, cal.flat[i]);
}
static void calibrateLoupe(const Project& P, const Frame& F, const StackSettings& st, std::vector<float>& out) {
    int LL = LOUPE * LOUPE, C = P.C; out = F.L;
    const NightCal& cal = P.cals[F.night];
    const std::vector<float>* sub = 0;
    if (st.useDark && !cal.darkL.empty()) sub = &cal.darkL; else if (st.useBias && !cal.biasL.empty()) sub = &cal.biasL;
    for (int p = 0; p < LL; p++) {
        int q = (p / LOUPE + LMARG + F.lsy) * LM + (p % LOUPE + LMARG + F.lsx);
        for (int ch = 0; ch < C; ch++) {
            float v = out[ch * LL + p];
            if (sub) v -= (*sub)[ch * LM * LM + q];
            if (st.useFlat && !cal.flatL.empty()) v /= tmax(0.05f, cal.flatL[q]);
            out[ch * LL + p] = v;
        }
    }
}

// sample frame image at the position where reference-sky pixel (x, y) landed
static inline bool regSample(const Frame& F, const float* img, int W, int H, float x, float y, float& v) {
    float px = x + 0.5f, py = y + 0.5f;
    if (F.regRot != 0) { float cs = cosf(F.regRot), sn = sinf(F.regRot); float ux = px - F.pivX, uy = py - F.pivY; px = F.pivX + ux * cs - uy * sn; py = F.pivY + ux * sn + uy * cs; }
    px += F.regX - 0.5f; py += F.regY - 0.5f;
    int ix = (int)floorf(px), iy = (int)floorf(py); if (ix < 0 || iy < 0 || ix >= W - 1 || iy >= H - 1) return false;
    float fx = px - ix, fy = py - iy;
    v = lerpf(lerpf(img[iy * W + ix], img[iy * W + ix + 1], fx), lerpf(img[(iy + 1) * W + ix], img[(iy + 1) * W + ix + 1], fx), fy);
    return true;
}

static float combine(float* v, int n, int method) {
    if (n <= 0) return NAN;
    if (method == SM_AVERAGE || n < 3) { double s = 0; for (int i = 0; i < n; i++) s += v[i]; return (float)(s / n); }
    if (method == SM_MEDIAN) { std::nth_element(v, v + n / 2, v + n); float m = v[n / 2]; if (n % 2 == 0) { float a = *std::max_element(v, v + n / 2); m = 0.5f * (m + a); } return m; }
    // sigma clip: iterate twice around the median with kappa 2.5
    std::nth_element(v, v + n / 2, v + n); float med = v[n / 2];
    double s = 0, s2 = 0; for (int i = 0; i < n; i++) { s += v[i]; s2 += (double)v[i] * v[i]; }
    float sd = (float)sqrt(tmax(0.0, s2 / n - sq((float)(s / n))));
    for (int it = 0; it < 2; it++) {
        double a = 0, a2 = 0; int m = 0;
        for (int i = 0; i < n; i++) if (fabsf(v[i] - med) <= 2.5f * sd + 1e-3f) { a += v[i]; a2 += (double)v[i] * v[i]; m++; }
        if (m == 0) return med;
        med = (float)(a / m); sd = (float)sqrt(tmax(0.0, a2 / m - (double)med * med));
        if (it == 1) return med;
    }
    return med;
}

static bool frameAccepted(const Project& P, const Frame& F, const StackSettings& st, float bestFwhm) {
    if (F.rejected) return false;
    if (F.fwhm > bestFwhm * st.maxFwhmRel) return false;
    if (st.rejClouds && F.trans < 0.7f) return false;
    return true;
}

static void stackFrames(const Project& P, const std::vector<int>& idx, const StackSettings& st, StackOut& out) {
    int W = P.W, H = P.H, C = P.C, N = W * H, LL = LOUPE * LOUPE;
    out.W = W; out.H = H; out.C = C; out.n = (int)idx.size(); out.used = idx;
    out.img.assign(C * N, NAN); out.L.assign(C * LL, NAN); out.totalExp = 0;
    if (idx.empty()) return;
    int n = (int)idx.size();
    std::vector<std::vector<float>> cal(n), calL(n);
    for (int i = 0; i < n; i++) {
        calibrateDisplay(P, P.frames[idx[i]], st, cal[i]);
        calibrateLoupe(P, P.frames[idx[i]], st, calL[i]);
        out.totalExp += P.frames[idx[i]].exp * P.frames[idx[i]].nsub;
    }
    std::vector<float> vals(n);
    for (int ch = 0; ch < C; ch++) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int m = 0;
        for (int i = 0; i < n; i++) { float v; if (regSample(P.frames[idx[i]], &cal[i][ch * N], W, H, (float)x, (float)y, v)) vals[m++] = v; }
        out.img[ch * N + y * W + x] = combine(vals.data(), m, st.method);
    }
    for (int ch = 0; ch < C; ch++) for (int p = 0; p < LL; p++) {
        for (int i = 0; i < n; i++) vals[i] = calL[i][ch * LL + p];
        out.L[ch * LL + p] = combine(vals.data(), n, st.method);
    }
    // fill invalid (uncovered) display pixels with the median so stretching works; they get flagged dark later
    for (int ch = 0; ch < C; ch++) {
        std::vector<float> ok; ok.reserve(N); for (int p = 0; p < N; p++) if (out.img[ch * N + p] == out.img[ch * N + p]) ok.push_back(out.img[ch * N + p]);
        float med = 0; if (!ok.empty()) { std::nth_element(ok.begin(), ok.begin() + ok.size() / 2, ok.end()); med = ok[ok.size() / 2]; }
        for (int p = 0; p < N; p++) if (!(out.img[ch * N + p] == out.img[ch * N + p])) out.img[ch * N + p] = med;
    }
}

// ============================================================ background extraction: fit a quadratic surface to sky samples
static float lastBgModelAtLoupe[3];
static void extractBackground(StackOut& s, const ProjectGeom& g) {
    int W = s.W, H = s.H, N = W * H; const int GX = 12, GY = 8;
    for (int ch = 0; ch < s.C; ch++) {
        float* im = &s.img[ch * N];
        std::vector<float> med(GX * GY);
        for (int gy = 0; gy < GY; gy++) for (int gx = 0; gx < GX; gx++) {
            std::vector<float> v;
            for (int y = gy * H / GY; y < (gy + 1) * H / GY; y++) for (int x = gx * W / GX; x < (gx + 1) * W / GX; x++) v.push_back(im[y * W + x]);
            std::nth_element(v.begin(), v.begin() + v.size() / 4, v.end()); med[gy * GX + gx] = v[v.size() / 4];   // lower quartile: avoids stars and nebula
        }
        // reject cells far above the overall median (the target itself)
        std::vector<float> sorted = med; std::sort(sorted.begin(), sorted.end());
        float m0 = sorted[sorted.size() / 2], mad = 0; { std::vector<float> d; for (float v : med) d.push_back(fabsf(v - m0)); std::sort(d.begin(), d.end()); mad = d[d.size() / 2] * 1.4826f + 1e-3f; }
        // least squares on 1, x, y, x2, xy, y2
        double A[6][7] = {};
        for (int gy = 0; gy < GY; gy++) for (int gx = 0; gx < GX; gx++) {
            float v = med[gy * GX + gx]; if (v > m0 + 2.0f * mad) continue;
            float x = (gx + 0.5f) / GX - 0.5f, y = (gy + 0.5f) / GY - 0.5f; double b[6] = { 1, x, y, x * x, x * y, y * y };
            for (int i = 0; i < 6; i++) { for (int j = 0; j < 6; j++) A[i][j] += b[i] * b[j]; A[i][6] += b[i] * v; }
        }
        for (int i = 0; i < 6; i++) A[i][i] += 1e-6;
        for (int i = 0; i < 6; i++) { int p = i; for (int j = i + 1; j < 6; j++) if (fabs(A[j][i]) > fabs(A[p][i])) p = j; for (int k = 0; k < 7; k++) std::swap(A[i][k], A[p][k]);
            double d = A[i][i]; if (fabs(d) < 1e-12) continue; for (int k = 0; k < 7; k++) A[i][k] /= d;
            for (int j = 0; j < 6; j++) if (j != i) { double f = A[j][i]; for (int k = 0; k < 7; k++) A[j][k] -= f * A[i][k]; } }
        double c[6]; for (int i = 0; i < 6; i++) c[i] = A[i][6];
        auto model = [&](float x, float y) { return (float)(c[0] + c[1] * x + c[2] * y + c[3] * x * x + c[4] * x * y + c[5] * y * y); };
        float ped = model(0, 0);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float fx = (x + 0.5f) / W - 0.5f, fy = (y + 0.5f) / H - 0.5f; im[y * W + x] -= model(fx, fy) - ped; }
        float lm = model(g.loupeX / W - 0.5f, g.loupeY / H - 0.5f) - ped; lastBgModelAtLoupe[ch] = lm;
        for (int p = 0; p < LOUPE * LOUPE; p++) s.L[ch * LOUPE * LOUPE + p] -= lm;
    }
}

// ============================================================ stretch (midtone transfer function, like a screen stretch)
struct StretchSettings { float black = 0, strength = 0.14f, sat = 1.3f; bool linked = false; };
struct ChanStats { float med, mad, black, white, m; };
static float mtf(float m, float x) { if (x <= 0) return 0; if (x >= 1) return 1; return (m - 1) * x / ((2 * m - 1) * x - m); }

static void computeStretch(const StackOut& s, const StretchSettings& ss, ChanStats cs[3]) {
    int N = s.W * s.H;
    for (int ch = 0; ch < s.C; ch++) {
        std::vector<float> v(s.img.begin() + ch * N, s.img.begin() + (ch + 1) * N);
        std::nth_element(v.begin(), v.begin() + N / 2, v.end()); float med = v[N / 2];
        for (auto& a : v) a = fabsf(a - med); std::nth_element(v.begin(), v.begin() + N / 2, v.end()); float mad = v[N / 2] * 1.4826f + 1e-6f;
        std::vector<float> w(s.img.begin() + ch * N, s.img.begin() + (ch + 1) * N);
        size_t hi = (size_t)(N * 0.9995); std::nth_element(w.begin(), w.begin() + hi, w.end()); float white = w[hi];
        size_t top = (size_t)tmax(0, N - 30); std::nth_element(w.begin(), w.begin() + top, w.end()); white = tmax(white, w[top]);
        size_t p9 = (size_t)(N * 0.999); std::nth_element(w.begin(), w.begin() + p9, w.end());
        cs[ch].med = med; cs[ch].mad = mad;
        cs[ch].black = med - (2.8f - ss.black * 4.0f) * mad;
        cs[ch].white = tmax(white, med + 30 * mad);
        cs[ch].m = w[p9];   // temporarily: 99.9th percentile, used for colour calibration
    }
    if (s.C == 3) {
        // colour calibration: scale R and B so their bright signal matches G; background neutral
        float g0 = cs[1].med, gs = tmax(1e-6f, cs[1].m - g0);
        float B = cs[1].black, Wt = cs[1].white;
        for (int ch = 0; ch < 3; ch++) {
            if (ch == 1) continue;
            float sc = ss.linked ? 1.0f : clampf(gs / tmax(1e-6f, cs[ch].m - cs[ch].med), 0.4f, 2.5f);
            cs[ch].black = cs[ch].med + (B - g0) / sc;
            cs[ch].white = cs[ch].black + (Wt - B) / sc;
        }
    }
    for (int ch = 0; ch < s.C; ch++) {
        float x = (cs[ch].med - cs[ch].black) / tmax(1e-6f, cs[ch].white - cs[ch].black);
        cs[ch].m = clampf(mtf(ss.strength, clampf(x, 1e-5f, 0.999f)), 1e-5f, 0.9999f);
    }
}
// map a linear value to 0..1 display
static inline float stretchVal(float v, const ChanStats& c) { return mtf(c.m, clampf((v - c.black) / tmax(1e-6f, c.white - c.black), 0, 1)); }

static void renderStretched(const float* img, int W, int H, int C, const ChanStats cs[3], float sat, std::vector<u32>& out, const float* tint = 0) {
    int N = W * H; out.resize(N);
    for (int p = 0; p < N; p++) {
        float r, g, b;
        if (C == 1) { float v = stretchVal(img[p], cs[0]); r = g = b = v; if (tint) { r = v * tint[0]; g = v * tint[1]; b = v * tint[2]; } }
        else {
            r = stretchVal(img[p], cs[0]); g = stretchVal(img[N + p], cs[1]); b = stretchVal(img[2 * N + p], cs[2]);
            float l = 0.3f * r + 0.55f * g + 0.15f * b; r = l + (r - l) * sat; g = l + (g - l) * sat; b = l + (b - l) * sat;
            float hi = clampf((tmax(r, tmax(g, b)) - 0.92f) / 0.08f, 0, 1);   // clipped cores go white, not one colour
            r += (1 - r) * hi; g += (1 - g) * hi; b += (1 - b) * hi;
        }
        out[p] = RGBf(clampf(r, 0, 1), clampf(g, 0, 1), clampf(b, 0, 1));
    }
}

// ============================================================ analysis: what the client measures
struct Report {
    float snr = 0, fwhm = 0, ecc = 0, fit = 0, fill = 0, bgLevel = 0, blackClip = 0, cast = 0;
    bool color = false, narrow = false; int nFrames = 0; float hours = 0;
    std::vector<std::string> issues, notes; int score = 0;
};

static float framingFit(const TargetDef& T, const ProjectGeom& g, float fovW, float fovH, float* fill) {
    // fraction of the target's outline inside the frame
    if (T.kind == TK_WIDE_ORION || T.kind == TK_WIDE_CYGNUS) { if (fill) *fill = tmin(1.0f, fovW / (T.majA * 60)); return clampf(tmin(fovW / (T.majA * 60 * 0.85f), fovH / (T.minA * 60 * 0.85f)), 0, 1); }
    float R = T.majA * 30, Rm = T.minA * 30, pa = deg2rad(T.pa); int in = 0, tot = 0;
    for (int i = 0; i < 64; i++) {
        float a = i / 64.0f * 2 * PI; float u = cosf(a) * R, v = sinf(a) * Rm;
        float x = u * cosf(pa) - v * sinf(pa), y = u * sinf(pa) + v * cosf(pa);
        tot++; if (fabsf(x - g.fx) < fovW * 0.5f && fabsf(y - g.fy) < fovH * 0.5f) in++;
    }
    if (fill) *fill = tmin(1.0f, (2 * R) / tmin(fovW, fovH * 1.5f));
    return (float)in / tot;
}

static Report analyse(const Project& P, const StackOut& s, const StackSettings& st, const StretchSettings& ss, const ChanStats cs[3], const std::vector<int>& filtersUsed) {
    Report R; const TargetDef& T = TARGETS[P.target]; const Rig& r = P.rig;
    R.nFrames = (int)s.used.size(); R.hours = s.totalExp / 3600.0f;
    if (s.used.empty()) { R.issues.push_back("No frames to stack."); return R; }
    // SNR at the evaluation point: CCD equation summed over frames. Master-dark noise is the same in every frame,
    // so it does not average down.
    double S = 0, V = 0; float fw = 0, ec = 0; int nsubs = 0; float darkN2 = 0;
    for (int i : s.used) {
        const Frame& F = P.frames[i]; S += F.sEval * F.nsub; V += F.varEval * F.nsub; nsubs += F.nsub; fw += F.fwhm * F.nsub; ec += F.ecc * F.nsub;
        const NightCal& cal = P.cals[F.night];
        if (st.useDark && cal.nDark > 0) darkN2 = tmax(darkN2, sq(cal.darkNoise) * P.C);
    }
    float methodEff = st.method == SM_MEDIAN ? 0.8f : st.method == SM_SIGMA ? 0.97f : 1.0f;
    double meanS = S / nsubs, meanV = V / nsubs;
    R.snr = (float)(meanS / sqrt(meanV / nsubs + darkN2)) * methodEff;
    R.fwhm = fw / nsubs; R.ecc = ec / nsubs;
    R.fit = framingFit(T, P.g, r.fovW, r.fovH, &R.fill);
    // colour / narrowband
    bool hasR = false, hasG = false, hasB = false, hasHa = false, hasO = false;
    for (int f : filtersUsed) { if (f == 3) hasR = true; if (f == 4) hasG = true; if (f == 5) hasB = true; if (f == 6) hasHa = true; if (f == 7) hasO = true; if (f == 2) { hasHa = hasO = true; } }
    R.color = P.C == 3 || (hasR && hasG && hasB) || (hasHa && hasO);
    float haResp = 0; for (int c = 0; c < r.C; c++) haResp += r.resp[c][BHA];
    R.narrow = hasHa || (haResp > 0.3f && !r.dslr);
    for (int f : filtersUsed) if (f == 2 || f == 6) R.narrow = true;
    if (r.dslr && r.acc[ACC_ASTROMOD]) R.narrow = R.narrow || false;
    // processing checks on the stretched image
    int N = s.W * s.H; int clip = 0; float bgs = 0;
    for (int ch = 0; ch < s.C; ch++) {
        bgs += stretchVal(cs[ch].med, cs[ch]);
        for (int p = 0; p < N; p += 3) if (s.img[ch * N + p] <= cs[ch].black) clip++;
    }
    R.bgLevel = bgs / s.C; R.blackClip = (float)clip / (N / 3 * s.C);
    if (s.C == 3) { float a = stretchVal(cs[0].med, cs[0]), b = stretchVal(cs[1].med, cs[1]), c = stretchVal(cs[2].med, cs[2]); R.cast = tmax(fabsf(a - b), tmax(fabsf(a - c), fabsf(b - c))); }

    // artifacts, explained
    bool anySat = false, anyPlane = false, cloudy = false, dewy = false, satCore = false; float maxDrift = 0;
    for (int i : s.used) { const Frame& F = P.frames[i]; anySat |= F.sat; anyPlane |= F.plane; cloudy |= F.trans < 0.65f; dewy |= F.dew > 0.25f; satCore |= F.satCore; maxDrift = tmax(maxDrift, sqrtf(F.regX * F.regX + F.regY * F.regY) * r.k); }
    bool darkUsed = false, flatUsed = false, biasUsed = false;
    for (int i : s.used) { const NightCal& c = P.cals[P.frames[i].night]; darkUsed |= st.useDark && c.nDark > 0; flatUsed |= st.useFlat && c.nFlat > 0; biasUsed |= st.useBias && c.nBias > 0; }
    bool moved = P.dithered || maxDrift > 4;
    if (!darkUsed && !(st.method != SM_AVERAGE && moved && R.nFrames >= 5)) R.issues.push_back("Hot pixels: no darks, and nothing moved them between frames for rejection to remove.");
    if (!darkUsed && r.ampGlow > 0) R.issues.push_back("Amp glow in the corner: only dark frames remove it.");
    if ((anySat || anyPlane) && (st.method == SM_AVERAGE || R.nFrames < 5)) R.issues.push_back(anySat ? "Satellite trail: averaging keeps 1/N of it. Sigma-clip or median throws it out." : "Aircraft lights: averaging keeps them. Use rejection.");
    if (!flatUsed && r.vignette > 0.06f) R.issues.push_back("Vignetting and dust donuts: no flat frames to divide them out.");
    else if (flatUsed && !darkUsed && !biasUsed) R.notes.push_back("Flats without bias: the offset made the flat correction weak (residual vignetting).");
    if (!st.bgExtract && P.gradG > 0.04f) R.issues.push_back("Light-pollution gradient across the frame: run background extraction.");
    if (R.ecc > 0.55f) R.issues.push_back(fmt("Stars are trailed (eccentricity %.2f): tracking error during each exposure.", R.ecc));
    if (satCore && T.kind != TK_WIDE_CYGNUS && T.kind != TK_WIDE_ORION) R.notes.push_back("The brightest part of the target hit full well (clipped). Shorter subs keep it.");
    if (dewy) R.issues.push_back("Dew on the optics: soft, haloed stars and fading signal.");
    if (cloudy && !st.rejClouds) R.notes.push_back("Cloudy frames were stacked: they add noise and blotches.");
    if (R.blackClip > 0.03f) R.issues.push_back(fmt("Black point clipped %.0f%% of the image: faint detail thrown away.", R.blackClip * 100));
    if (R.bgLevel > 0.4f) R.issues.push_back("Over-stretched: background is grey and noisy.");
    if (R.bgLevel < 0.03f) R.issues.push_back("Under-stretched: the image is nearly black.");
    if (s.C == 3 && R.cast > 0.06f) R.issues.push_back("Colour cast in the background (light pollution is orange): unlink the channels to neutralise.");
    return R;
}
