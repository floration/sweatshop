// fit.h - the search: looks inside the ranges in materials.h for the values that sound closest to the recordings. Part of analyze.h.
#pragma once
static char letterOf(int g);
struct P2_ { int i; float f; };   // between which two points of the curve a band lies

// The radiation curve needs no searching: given what the physics plays, the best curve for all notes together can be worked out. Hills narrower than
// an octave cost something, more so when there is only one recording to learn from, so it can't trace a single spectrum line by line.
static void solveCurve(const std::vector<Feat>& s, const std::vector<const Feat*>& r, const float* base, float* add) {
    const int R = (int)s.size(), N = NCV; double c[NCV] = {}; std::vector<double> off(R, 0); const double kap = R >= 4 ? 0.010 : R >= 2 ? 0.025 : 0.050, lim = R >= 2 ? 18 : 12; static const std::vector<P2_> at = [] { std::vector<P2_> a; for (int b = 0; b < FBN; b++) { float x = clampf(2 * log2f(fbHz(b) / 40), 0, NCV - 1.001f); P2_ q = { (int)x, x - (int)x }; a.push_back(q); } return a; }();
    for (int it = 0; it < 6; it++) {
        double A[NCV][NCV + 1] = {}, W = 0; for (int i = 0; i < R; i++) {
            double w[FTN][FBN], sw = 0, so = 0; for (int t = 0; t < FTN; t++) for (int b = 0; b < FBN; b++) { const double e = tmax(s[i].raw[t][b], -90.0f) + c[at[b].i] * (1 - at[b].f) + c[at[b].i + 1] * at[b].f - r[i]->db[t][b]; w[t][b] = smooth(-62, -30, tmax(s[i].db[t][b], r[i]->db[t][b])) / (3 + fabs(e - off[i])); sw += w[t][b]; so += w[t][b] * e; } if (sw < 1e-9) continue; off[i] = so / sw;
            for (int t = 0; t < FTN; t++) for (int b = 0; b < FBN; b++) { const double w1 = w[t][b] / sw, e = tmax(s[i].raw[t][b], -90.0f) - r[i]->db[t][b] - off[i], f1 = at[b].f, f0 = 1 - f1; const int k = at[b].i; A[k][k] += w1 * f0 * f0; A[k][k + 1] += w1 * f0 * f1; A[k + 1][k] += w1 * f0 * f1; A[k + 1][k + 1] += w1 * f1 * f1; A[k][N] -= w1 * f0 * e; A[k + 1][N] -= w1 * f1 * e; W += w1; }
        }
        const double l2 = kap * W / N * 4, l0 = 0.004 * W / N; for (int k = 0; k < N; k++) { A[k][k] += l0; A[k][N] -= l0 * base[k]; } for (int k = 1; k < N - 1; k++) { const double D[3] = { 1, -2, 1 }; double z = base[k - 1] - 2 * base[k] + base[k + 1]; for (int p = 0; p < 3; p++) { for (int q = 0; q < 3; q++) A[k - 1 + p][k - 1 + q] += l2 * D[p] * D[q]; A[k - 1 + p][N] -= l2 * D[p] * z; } }
        for (int k = 0; k < N; k++) { int p = k; for (int i = k + 1; i < N; i++) if (fabs(A[i][k]) > fabs(A[p][k])) p = i; if (p != k) for (int j = 0; j <= N; j++) std::swap(A[p][j], A[k][j]); if (fabs(A[k][k]) < 1e-14) return; for (int i = 0; i < N; i++) if (i != k) { const double q = A[i][k] / A[k][k]; for (int j = k; j <= N; j++) A[i][j] -= q * A[k][j]; } } for (int k = 0; k < N; k++) c[k] = tmax(-lim, tmin(lim, base[k] + A[k][N] / A[k][k])) - base[k];
    }
    for (int k = 0; k < N; k++) add[k] = (float)c[k];
}
static void recolor(Feat& f, const float* c) { float mx = -1e9f; for (int t = 0; t < FTN; t++) for (int b = 0; b < FBN; b++) { f.raw[t][b] += curveAt(c, fbHz(b)); mx = tmax(mx, f.raw[t][b]); } for (int t = 0; t < FTN; t++) for (int b = 0; b < FBN; b++) { f.raw[t][b] -= mx; f.db[t][b] = tmax(-66.0f, f.raw[t][b]); } }

// playing harder has to be louder at every step and never duller, on the notes the self-test will ask for
static float dynCost(int g, const Mat& m) {
    float c = 0; for (const Dyn& d : DYNS) { if (groupOfNote(d.kind, (int)d.note) != g) continue; static const float VS[4] = { .1f, .4f, .7f, 1 }; float db[4], br[4]; const float f = noteHz(d.note); for (int v = 0; v < 4; v++) { const int nh = isKit(d.kind) && !strstr(d.name, "nare") ? 4 : 1; std::vector<float> x; db[v] = br[v] = 0; for (int h = 0; h < nh; h++) { x = simulate(d.kind, d.note, VS[v], m, nh > 1 ? 1.5f : 0.8f, false, 100, 0, 4 + h); db[v] += loudOf(x) / nh; br[v] += brightOf(x) / nh; } if (!isKit(d.kind)) c += 0.15f * tmax(0.0f, fabsf(1200 * log2f(tmax(1.0f, pitchOf(x, f)) / f)) - 13); }
        for (int v = 1; v < 4; v++) c += 2 * tmax(0.0f, 0.8f - (db[v] - db[v - 1])); const float span = db[3] - db[0]; const bool amped = d.kind == K_ELECTRIC || d.kind == K_BASS || d.kind == K_ORGAN; c += 0.5f * tmax(0.0f, (amped ? 7.0f : 11.5f) - span) + 0.5f * tmax(0.0f, span - 45); if (!strstr(d.name, "nare")) c += 25 * tmax(0.0f, 1.02f - br[3] / tmax(1.0f, br[0])); } return c;
}
// the average distance, with extra weight on anything still further than 5 dB. The best curve for these values goes into m
static thread_local bool t_keep = false;   // score the curve as it stands, without working out a new one
static float groupScore(int g, Mat& m, const std::vector<RefData>& rd, float beat = 1e9f, std::vector<float>* each = 0) {
    float s = 0; std::vector<Feat> f;   /* the recordings first; the rules can only add, so a guess that already lost isn't asked to play them */ std::vector<const Feat*> r; for (int i = 0; i < NREF; i++) if (REFS[i].grp == g && rd[i].ok) { f.push_back(features(simulate(REFS[i].kind, REFS[i].note, REFS[i].vel, m, 1.45f, true))); r.push_back(&rd[i].f); if (!f.back().ok) return s + 40; } if (f.empty()) return s;
    float add[NCV]; memset(add, 0, sizeof add); if (!t_keep) solveCurve(f, r, m.cv[g], add); for (int k = 0; k < NCV; k++) m.cv[g][k] += add[k]; float t = 0, cm = 0, cv = 0; for (float q : m.cv[g]) cm += q / NCV; for (float q : m.cv[g]) cv += sq(q - cm) / NCV; s += 0.12f * tmax(0.0f, sqrtf(cv) - 7);   /* the curve is there to finish the picture, not to paint it: a tone that is mostly curve costs */ if (each) each->clear(); for (size_t i = 0; i < f.size(); i++) { recolor(f[i], add); const float d = distOf(f[i], *r[i]); if (each) each->push_back(d); t += d + 0.3f * envDist(f[i], *r[i]) + 5 * tmax(0.0f, d - 4.7f); } s += t / f.size(); if (s > beat) return s; s += dynCost(g, m); if (s > beat) return s; return s + speakCost(g, m);
}

// how were the recordings made? The same values played through each setup, each with its own best curve
static void surveySetups(FILE* o, const Mat& m, const std::vector<RefData>& rd) {
    std::vector<float> d(G_N * 3, 0); parFor(G_N * 3, 10, [&](int i) { const int g = i / 3; t_setup = i % 3; Mat z = m; std::vector<float> e; groupScore(g, z, rd, -1, &e); t_setup = -1; for (float x : e) d[i] += x / e.size(); });
    fprintf(o, "\nHow the recordings were made: average distance with the microphone 85 cm away in the studio, 12 cm away, or no room at all\n"); for (int g = 0; g < G_N; g++) fprintf(o, "%c %-16s %5.1f %5.1f %5.1f   uses %d\n", letterOf(g), GRPS[g].name, d[g * 3], d[g * 3 + 1], d[g * 3 + 2], SETUP[g]);
}

// CMA-ES: a cloud of guesses that learns which values matter, which belong together and which way is down
struct Cma {
    int n, mu; double sig, cc, cs, c1, cm, dp, chi, mueff; std::vector<double> m, pc, ps, C, B, D, w;
    void init(const std::vector<double>& x, double s, int lam) { n = (int)x.size(); m = x; sig = s; mu = lam / 2; w.resize(mu); double a = 0, b = 0; for (int i = 0; i < mu; i++) a += w[i] = log(mu + 0.5) - log(i + 1.0); for (double& q : w) { q /= a; b += q * q; } mueff = 1 / b; cc = (4 + mueff / n) / (n + 4 + 2 * mueff / n); cs = (mueff + 2) / (n + mueff + 5); c1 = 2 / ((n + 1.3) * (n + 1.3) + mueff); cm = tmin(1 - c1, 2 * (mueff - 2 + 1 / mueff) / ((n + 2.0) * (n + 2.0) + mueff)); dp = 1 + 2 * tmax(0.0, sqrt((mueff - 1) / (n + 1)) - 1) + cs; chi = sqrt((double)n) * (1 - 1.0 / (4 * n) + 1.0 / (21.0 * n * n)); pc.assign(n, 0); ps.assign(n, 0); C.assign(n * n, 0); for (int i = 0; i < n; i++) C[i * n + i] = 1; eigen(); }
    void eigen() {   // Jacobi rotations; twenty-odd values at most
        std::vector<double> A = C; B.assign(n * n, 0); D.resize(n); for (int i = 0; i < n; i++) B[i * n + i] = 1; for (int sw = 0; sw < 30; sw++) { double o = 0; for (int p = 0; p < n; p++) for (int q = p + 1; q < n; q++) o += A[p * n + q] * A[p * n + q]; if (o < 1e-18) break; for (int p = 0; p < n; p++) for (int q = p + 1; q < n; q++) { const double g = A[p * n + q]; if (fabs(g) < 1e-15) continue; const double th = (A[q * n + q] - A[p * n + p]) / (2 * g), t = (th < 0 ? -1 : 1) / (fabs(th) + sqrt(th * th + 1)), c = 1 / sqrt(t * t + 1), s = t * c; for (int k = 0; k < n; k++) { const double a = A[k * n + p], b = A[k * n + q]; A[k * n + p] = c * a - s * b; A[k * n + q] = s * a + c * b; } for (int k = 0; k < n; k++) { const double a = A[p * n + k], b = A[q * n + k]; A[p * n + k] = c * a - s * b; A[q * n + k] = s * a + c * b; } for (int k = 0; k < n; k++) { const double a = B[k * n + p], b = B[k * n + q]; B[k * n + p] = c * a - s * b; B[k * n + q] = s * a + c * b; } } } for (int i = 0; i < n; i++) D[i] = sqrt(tmax(1e-14, A[i * n + i]));
    }
    std::vector<double> ask(u32& rs) const { std::vector<double> z(n), x(m); for (int i = 0; i < n; i++) z[i] = D[i] * rndG(rs); for (int i = 0; i < n; i++) for (int k = 0; k < n; k++) x[i] += sig * B[i * n + k] * z[k]; return x; }
    void tell(const std::vector<std::vector<double>>& x, const std::vector<int>& ord) {
        std::vector<double> old = m, y(n), t(n, 0); for (int i = 0; i < n; i++) { m[i] = 0; for (int k = 0; k < mu; k++) m[i] += w[k] * x[ord[k]][i]; y[i] = (m[i] - old[i]) / sig; } for (int k = 0; k < n; k++) { for (int i = 0; i < n; i++) t[k] += B[i * n + k] * y[i]; t[k] /= D[k]; } double pn = 0; for (int i = 0; i < n; i++) { double q = 0; for (int k = 0; k < n; k++) q += B[i * n + k] * t[k]; ps[i] = (1 - cs) * ps[i] + sqrt(cs * (2 - cs) * mueff) * q; pn += ps[i] * ps[i]; } pn = sqrt(pn); const bool h = pn / chi < 1.6 + 2.0 / (n + 1); for (int i = 0; i < n; i++) pc[i] = (1 - cc) * pc[i] + (h ? sqrt(cc * (2 - cc) * mueff) * y[i] : 0);
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { double r = 0; for (int k = 0; k < mu; k++) r += w[k] * (x[ord[k]][i] - old[i]) * (x[ord[k]][j] - old[j]) / (sig * sig); C[i * n + j] = (1 - c1 - cm) * C[i * n + j] + c1 * (pc[i] * pc[j] + (h ? 0 : cc * (2 - cc) * C[i * n + j])) + cm * r; } sig = tmin(0.6, sig * exp(cs / dp * (pn / chi - 1))); eigen();
    }
    double spread() const { double d = 0; for (double q : D) d = tmax(d, q); return d * sig; }
};
static char letterOf(int g) { return (char)(g < 26 ? 'a' + g : 'A' + g - 26); }
#define X(g) #g,
static const char* GNAME[] = { GROUPS(X) };
#undef X
// what the last search left on disk, which may be newer than what this program was built with
static Mat fittedOnDisk() {
    Mat m = fittedMat(); FILE* h = fopen("src\\fitted.h", "r"); if (!h) return m; Mat z; char l[1024]; bool any = false; while (fgets(l, sizeof l, h)) {
        char n[40]; float v; if (sscanf(l, "FIT(%39[^,], %f", n, &v) == 2) { for (int k = 0; k < MAT_N; k++) if (!strcmp(n, MATI[k].name)) { z[k] = MATI[k].hi > MATI[k].lo ? clampf(v, MATI[k].lo, MATI[k].hi) : v; any = true; } }
        else if (sscanf(l, "CURVE(%39[^,]", n) == 1) for (int g = 0; g < G_N; g++) if (!strcmp(n, GNAME[g])) { char* p = strchr(l, ','); for (int k = 0; k < NCV && p; k++) { z.cv[g][k] = strtof(p + 1, &p); p = strchr(p, ','); } } }
    fclose(h); return any ? z : m;
}
static void writeFitted(int only, const Mat& found) {   // changes only this group's lines
    Mat m = fittedOnDisk(); for (int k = GRPS[only].a; k < GRPS[only].b; k++) m[k] = found[k]; m[GRPS[only].gain] = found[GRPS[only].gain]; memcpy(m.cv[only], found.cv[only], sizeof m.cv[only]);
    FILE* h = fopen("src\\fitted.h", "w"); if (!h) return; fprintf(h, "// found by gginstruments.exe --fit: the material values that bring the simulation closest to the recordings\n"); for (int k = 0; k < MAT_N; k++) if (m[k] != MATI[k].def) fprintf(h, "FIT(%s, %.6ef)\n", MATI[k].name, m[k]);
    for (int g = 0; g < G_N; g++) { bool any = false; for (float c : m.cv[g]) any |= c != 0; if (!any) continue; fprintf(h, "CURVE(%s", GNAME[g]); for (float c : m.cv[g]) fprintf(h, ", %.2ff", c); fprintf(h, ")\n"); } fclose(h);
}
static Mat runFit(const char* only, double secs) {   // spends about this many seconds, carries on from the last result and writes src\fitted.h
    HANDLE one = CreateMutexA(0, FALSE, "gginstruments_search"); WaitForSingleObject(one, INFINITE);   // two searches at once would write over each other
    double t0 = nowS(); FILE* o = fopen("obj\\fit.txt", "w"); if (!o) return fittedMat(); auto in = [&](int g) { return !only || !*only || strchr(only, letterOf(g)); }; int ng = 0; for (int g = 0; g < G_N; g++) ng += in(g) != 0; std::vector<RefData> rd(NREF); parFor(NREF, 10, [&](int i) { rd[i].ok = loadRef(REFS[i].path, rd[i].x); if (rd[i].ok) rd[i].f = features(rd[i].x); }); studyIR(); memTab(); Mat m = fittedOnDisk(); const int L = 20;
    for (int g = 0; g < G_N; g++) {
        if (!in(g)) continue; const Grp& G = GRPS[g]; bool have = false; for (int i = 0; i < NREF; i++) have |= REFS[i].grp == g && rd[i].ok; if (!have) { ng--; continue; } std::vector<int> id; int bk = -1; for (int k = G.a; k < G.b; k++) if (!strcmp(MATI[k].name + strlen(MATI[k].name) - 5, "_BODY")) bk = k; else if (MATI[k].hi > MATI[k].lo) id.push_back(k); const int n = (int)id.size();
        auto get = [&](const Mat& x) { std::vector<double> t(n); for (int i = 0; i < n; i++) { const MatInfo& q = MATI[id[i]]; t[i] = clampf(q.log ? logf(x[id[i]] / q.lo) / logf(q.hi / q.lo) : (x[id[i]] - q.lo) / (q.hi - q.lo), 0, 1); } return t; }; auto put = [&](Mat& x, const std::vector<double>& t) { for (int i = 0; i < n; i++) { const MatInfo& q = MATI[id[i]]; const float v = clampf((float)t[i], 0, 1); x[id[i]] = q.log ? q.lo * powf(q.hi / q.lo, v) : lerpf(q.lo, q.hi, v); } };
        Mat best = m; std::vector<float> e0, e1; t_keep = true; float bs = groupScore(g, best, rd, 1e9f, &e0), s0 = bs; t_keep = false; u32 rs = seedOf(g, GetTickCount()); int it = 0, starts = 1, still = 0; const double g0 = nowS(), g1 = g0 + (t0 + secs - g0) / tmax(1, ng--); Cma cm; cm.init(get(best), 0.15, L); float runBest = bs, mid = 1e9f; Mat cur = best;
        // which body: nothing to follow downhill there, so forty are tried and the one that suits the notes best is worked on
        auto bodies = [&] { const int B = 40; std::vector<Mat> c(B, best); std::vector<float> s(B); for (Mat& q : c) q[bk] = (float)((int)(rnd01(rs) * 999)); parFor(B, 10, [&](int i) { _mm_setcsr(_mm_getcsr() | 0x8040); s[i] = groupScore(g, c[i], rd); if (!(s[i] < 1e6f)) s[i] = 1e6f; }); int b = 0; for (int i = 1; i < B; i++) if (s[i] < s[b]) b = i; cur = c[b]; if (s[b] < bs) { bs = s[b]; best = c[b]; } }; if (bk >= 0) { bodies(); if (cur[bk] != best[bk]) cur = best; }
        while (nowS() < g1) {
            std::vector<std::vector<double>> x(L); std::vector<Mat> c(L, cur); std::vector<float> s(L); for (int i = 0; i < L; i++) { x[i] = cm.ask(rs); put(c[i], x[i]); } parFor(L, 10, [&](int i) { _mm_setcsr(_mm_getcsr() | 0x8040); s[i] = groupScore(g, c[i], rd, mid); if (!(s[i] < 1e6f)) s[i] = 1e6f; }); for (int i = 0; i < L; i++) if (s[i] < bs) { bs = s[i]; best = c[i]; }
            for (int i = 0; i < L; i++) for (double q : x[i]) { const double u = q < 0 ? -q : q > 1 ? q - 1 : 0; s[i] += (float)(20 * u * u); } std::vector<int> ord(L); for (int i = 0; i < L; i++) ord[i] = i; std::sort(ord.begin(), ord.end(), [&](int a, int b) { return s[a] < s[b]; }); still++; if (s[ord[0]] < runBest - 0.005f) { runBest = s[ord[0]]; still = 0; } cm.tell(x, ord); it++; mid = s[ord[L / 2]] + 0.3f;
            if (cm.spread() < 0.008 || still > 45) { starts++; cur = best; if (bk >= 0 && starts % 2 == 0) bodies(); std::vector<double> z = get(best); if (starts % 3 == 0) for (double& q : z) q = rnd01(rs); cm.init(z, starts % 3 == 0 ? 0.30 : starts % 3 == 1 ? 0.08 : 0.22, L); runBest = mid = 1e9f; still = 0; }
        }
        for (int i = 0; i < 4; i++) { Mat z = best; const float s = groupScore(g, z, rd); if (s < bs) { bs = s; best = z; } } t_keep = true; bs = groupScore(g, best, rd, 1e9f, &e1); t_keep = false; m = best;
        float note = 60, pk = 0; int kd = K_PIANO; for (int i = 0; i < NREF; i++) if (REFS[i].grp == g) { note = REFS[i].note; kd = REFS[i].kind; if (g != G_PIANO || note >= 60) break; } Mat u = best; u[G.gain] = 1; simulate(kd, note, .8f, u, 0.8f, false, 100, &pk); m[G.gain] = G.peakPa / tmax(pk, 1e-9f); fprintf(o, "%c %s: %.2f -> %.2f in %d rounds, %d starts, %.0f s\n   recordings:", letterOf(g), G.name, s0, bs, it, starts, nowS() - g0); int j = 0; for (int i = 0; i < NREF; i++) if (REFS[i].grp == g && rd[i].ok) { fprintf(o, " %s %.1f -> %.1f,", REFS[i].name, e0[j], e1[j]); j++; } fprintf(o, " rules: speaks %.2f, dynamics %.2f\n  ", speakCost(g, best), dynCost(g, best));
        for (int k : id) fprintf(o, " %s %.4g%s", MATI[k].name, m[k], m[k] <= MATI[k].lo + (MATI[k].hi - MATI[k].lo) * 1e-4f ? " (low end)" : m[k] >= MATI[k].hi * 0.999f ? " (high end)" : ""); if (bk >= 0) fprintf(o, " %s %.0f", MATI[bk].name, m[bk]); fprintf(o, "\n   curve"); for (float q : m.cv[g]) fprintf(o, " %.1f", q); fprintf(o, "\n"); fflush(o); writeFitted(g, m);
    }
    fclose(o); return m;
}
