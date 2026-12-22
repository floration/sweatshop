// selftest.h - "ggtracker.exe --selftest" (build.bat runs it when obj\autotest exists): drives the real interface with made-up
// input, silently and with the window hidden, writes screenshots to test_results\ and measures every instrument and effect.
#pragma once
#include <algorithm>
#include <thread>

static FILE* tlog; static int tfails;
static void check(bool ok, const char* what) { fprintf(tlog, "%s  %s\n", ok ? "ok  " : "FAIL", what); fflush(tlog); if (!ok) tfails++; }

// a small PNG writer: "up" filter, then fixed-Huffman deflate that only knows runs of one byte
static void writePng(const char* path, const std::vector<u8>& rgb, u32 w, u32 h) {
    std::vector<u8> raw; for (u32 y = 0; y < h; y++) { raw.push_back(2); for (u32 x = 0; x < w * 3; x++) raw.push_back((u8)(rgb[y * w * 3 + x] - (y ? rgb[(y - 1) * w * 3 + x] : 0))); }
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); u32 bits = 0; int nb = 0;
    auto put1 = [&](u32 v, int n) { for (int i = 0; i < n; i++) { bits |= (v >> i & 1) << nb; if (++nb == 8) { z.push_back((u8)bits); bits = 0; nb = 0; } } };
    auto huff = [&](u32 v, int n) { for (int i = n - 1; i >= 0; i--) put1(v >> i & 1, 1); };
    auto sym = [&](int s) { if (s < 144) huff(48 + s, 8); else if (s < 256) huff(400 + s - 144, 9); else if (s < 280) huff(s - 256, 7); else huff(192 + s - 280, 8); };
    put1(1, 1); put1(1, 2);
    for (size_t i = 0; i < raw.size();) { size_t n = 1; while (n < 259 && i + n < raw.size() && raw[i + n] == raw[i]) n++; sym(raw[i]); if (n == 259) { sym(285); huff(0, 5); i += 259; } else i++; }
    sym(256); if (nb) z.push_back((u8)bits);
    u32 a = 1, b = 0; for (u8 c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; } u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> k * 8));
    FILE* f = fopen(path, "wb"); if (!f) return;
    auto chunk = [&](const char* t, const std::vector<u8>& d) {
        std::vector<u8> q(t, t + 4); q.insert(q.end(), d.begin(), d.end()); u32 c = ~0u; for (u8 e : q) { c ^= e; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1; } c = ~c; u32 n = (u32)d.size();
        for (int k = 3; k >= 0; k--) fputc(n >> k * 8 & 255, f); fwrite(q.data(), 1, q.size(), f); for (int k = 3; k >= 0; k--) fputc(c >> k * 8 & 255, f);
    };
    static const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd; for (int k = 3; k >= 0; k--) hd.push_back((u8)(w >> k * 8)); for (int k = 3; k >= 0; k--) hd.push_back((u8)(h >> k * 8));
    hd.push_back(8); hd.push_back(2); hd.push_back(0); hd.push_back(0); hd.push_back(0); chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
}
static float TW = 1280, TH = 720;
static void tick(int n = 1) { for (int i = 0; i < n; i++) { g_time += 1 / 60.0; frame(1 / 60.0f, TW, TH); } }
static void shot(const char* name) { tick(); check(g.v.size() < Renderer::MAXV, F("%s fits the vertex buffer (%d)", name, (int)g.v.size())); std::vector<u8> px; R.shot(g.v, g_push, (u32)TW, (u32)TH, px); writePng(F("test_results\\%s.png", name), px, (u32)TW, (u32)TH); }
static void at(float x, float y) { in.px = x * g.s; in.py = y * g.s; tick(); }
static void press(bool r = false) { if (r) in.rd = in.rp = true; else in.ld = in.lp = true; tick(); }
static void release() { in.ld = in.rd = false; tick(); tick(); }
static void click(float x, float y, bool r = false) { at(x, y); press(r); release(); }
static void onClock(int c, int step, int note, float& x, float& y) { u8 L[32]; int n = lanes(P.c[c], L); float a = step * TAU / pattern(c).div, r = laneR(P.c[c], L, n, note) * zoom; x = scrX(P.c[c].x) + sinf(a) * r; y = scrY(P.c[c].y) - cosf(a) * r; }

struct Level { float peak, rms, tail; bool bad; };
static Level measure(Engine* e, float sec) { Level m = {}; float b[1024]; double sum = 0; int n = 0, N = (int)(sec * SR / 512); for (int k = 0; k < N; k++) { e->render(b, 512); float pk = 0; for (int i = 0; i < 1024; i++) { if (!(b[i] == b[i])) m.bad = true; pk = tmax(pk, fabsf(b[i])); sum += b[i] * b[i]; n++; } m.peak = tmax(m.peak, pk); m.tail = pk; } m.rms = (float)sqrt(sum / n); return m; }

// the four stages of the 48 dB split at 400 and 800 Hz that testMono measures with
static SvfC svfcFast(float hz, int stage) { static const float Q[4] = { 0.0198f, 0.1738f, 0.458f, 0.8298f }; static const SvfC K[2][4] = { { svfc(400, Q[0]), svfc(400, Q[1]), svfc(400, Q[2]), svfc(400, Q[3]) }, { svfc(800, Q[0]), svfc(800, Q[1]), svfc(800, Q[2]), svfc(800, Q[3]) } }; return K[hz > 500][stage]; }

// each instrument and each effect is a job of its own, spread over half the cores
struct Job { std::string log; std::vector<std::string> bad; };
static std::string str(const char* fmt, ...) { char b[200]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return b; }
static void instJob(int i, Job& j) {
    Engine* e = new Engine(); e->init(); Cmd m = {}; m.a = m.b = -1; m.c = i; m.nd = emptyNode(); e->preview(m); Level l = measure(e, 1), t = measure(e, 8); j.log += str("  %-14s  %.3f   %.4f  %.5f\n", PRE[i].name, l.peak, l.rms, t.tail);
    if (l.bad || t.bad || l.peak < 0.03f || l.peak > 0.99f || t.tail > (PRE[i].cat > CAT_BELL ? 0.02f : 0.01f)) j.bad.push_back(str("%s sounds right", PRE[i].name)); delete e;
    // every knob at both ends
    for (int k = 0; k < KNOBS * 2 && KNOBNAME[PRE[i].kind][k / 2]; k++) {
        Project q; blankProject(q); q.c.push_back(newCircle(q, i, 0, 0)); q.c[0].k[k / 2] = (float)(k & 1); Engine* z = new Engine(); z->init(); z->P = q; Cmd c = {}; c.a = 0; c.b = -1; c.c = -1; c.nd = emptyNode(); c.nd.note[0] = q.c[0].lo; c.nd.len = 4; z->preview(c); Level u = measure(z, 0.7f); const char* kn = KNOBNAME[PRE[i].kind][k / 2];
        if (u.bad || u.peak > 1) j.bad.push_back(str("%s survives knob %s at %d", PRE[i].name, kn, k & 1)); if (u.peak < 0.002f) j.log += str("     quiet: %s with %s at %d (%.4f)\n", PRE[i].name, kn, k & 1, u.peak); delete z;
    }
}
static void fxJob(int t, Job& j) {
    for (int v = 0; v < 3; v++) {
        Project q; demoProject(q); for (Circle& c : q.c) memset(c.fx, 0, sizeof c.fx); setFx(q.mfx[0], t); if (v) for (u8& p : q.mfx[0].p) p = v == 1 ? 0 : 255; Engine* e = new Engine(); e->init(); e->P = q; e->play(false, 1, 0); Level l = measure(e, 3); j.log += str("  %-14s  %.3f   %.4f  %s\n", FXD[t].name, l.peak, l.rms, v ? v == 1 ? "all at 0" : "all at max" : "");
        if (l.bad || l.peak > 1) j.bad.push_back(str("%s stays sane", FXD[t].name)); if (!v && l.rms < 0.02f) j.bad.push_back(str("%s can be heard", FXD[t].name)); delete e;
    }
}
static void crew(int n, const std::function<void(int)>& f) {
    volatile LONG next = 0; std::vector<std::thread> pool; int nt = clampi((int)std::thread::hardware_concurrency() / 2, 1, 10);
    for (int k = 0; k < nt; k++) pool.emplace_back([&] { fastFloats(); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE); for (;;) { int i = InterlockedIncrement(&next) - 1; if (i >= n) return; f(i); } }); for (auto& t : pool) t.join();
}
static void testSound() {
    LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq); std::vector<Job> job(NPRE + FX_COUNT); crew((int)job.size(), [&](int i) { if (i < NPRE) instJob(i, job[i]); else fxJob(i - NPRE, job[i]); });
    for (int i = 0; i < (int)job.size(); i++) { if (!i) fprintf(tlog, "\ninstrument        peak    rms     after 9 s\n"); if (i == NPRE) fprintf(tlog, "\neffect            peak    rms\n"); fputs(job[i].log.c_str(), tlog); for (auto& s : job[i].bad) check(false, s.c_str()); }
    { Project q; demoProject(q); Engine* e = new Engine(); e->init(); e->P = q; e->play(true, 0, 0); QueryPerformanceCounter(&a); Level l = measure(e, 30); QueryPerformanceCounter(&b); double load = (b.QuadPart - a.QuadPart) / (double)fq.QuadPart / 30; fprintf(tlog, "\nstarter song: peak %.3f rms %.4f, uses %.1f%% of one core\n", l.peak, l.rms, load * 100); check(!l.bad && l.peak < 1 && l.rms > 0.03f && load < 0.5, "the starter song plays"); delete e; }
    { Project q; demoProject(q); q.track.clear(); volatile float pr = 0; bool ok = bounceWav(q, 1, "test_results\\bounce.wav", &pr); FILE* f = fopen("test_results\\bounce.wav", "rb"); long n = 0; if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fclose(f); } double s = (n - 44) / (double)(SR * 4), w = songSeconds(q, 1); fprintf(tlog, "wav: %.2f s for %.2f s of music\n", s, w); check(ok && s >= w - 0.05 && s < w + 12, "a WAV comes out at the right length"); }
}

// every filter curve as LP and as HP: the curve itself, and loud noise through it at the far ends of both sliders
static void testFilters() {
    fprintf(tlog, "\ncurve (dB at 50, 200, 500, 1k, 2k, 8k)      LP at 500 Hz                             HP at 500 Hz                         loudest\n"); static const float AT[6] = { 50, 200, 500, 1000, 2000, 8000 }; std::string line[CV_COUNT]; bool odd[CV_COUNT] = {}, flat[CV_COUNT] = {};
    crew(CV_COUNT, [&](int t) {
        std::string s = str("  %-8s", CURVE[t].name); float db[2][61], pk = 0;
        for (int h = 0; h < 2; h++) { Filt f = {}; f.type[h] = (u8)t; f.cut[h] = h ? 129 : 143; f.res[h] = 60; filtCurve(f, db[h], 61); s += "   "; for (float a : AT) s += str(" %6.1f", db[h][(int)lroundf(log10f(a / 20) / 3 * 60)]); }
        for (int k = 0; k < 16; k++) { FiltPair p; memset(&p, 0, sizeof p); Filt f = {}; int h = k & 1; f.type[h] = (u8)t; f.cut[h] = k & 2 ? 255 : k & 4 ? 128 : 1; f.res[h] = k & 8 ? 255 : 0; u32 r = 77; float a[BL], b[BL], o = 0; for (int i = 0; i < 400; i++) { for (int j = 0; j < BL; j++) a[j] = b[j] = i & 32 ? rnd01(r) * 1.8f - 0.9f : 0.9f * sinf((i * BL + j) * 0.0072f); if (i == 200) f.cut[h] = 90; p.run(f, a, b, BL); for (float v : a) { if (!(fabsf(v) < 4)) odd[t] = true; o = tmax(o, fabsf(v)); } } p.release(); pk = tmax(pk, o); }
        line[t] = s + str("   %5.2f\n", pk); flat[t] = t <= CV_SCREAM && (db[0][52] > db[0][8] - 6 || db[1][8] > db[1][52] - 6);
    });
    bool sane = true, slopes = true; for (int t = 0; t < CV_COUNT; t++) { fputs(line[t].c_str(), tlog); sane &= !odd[t]; slopes &= !flat[t]; } check(sane, "every filter curve stays finite and under 4x with loud noise at the far ends"); check(slopes, "the plain curves are lowpasses and highpasses");
    // an 808 with a node filter, a circle filter and an effect filter gets darker each time
    float hi[4]; for (int k = 0; k < 4; k++) { Project q; blankProject(q); q.c.push_back(newCircle(q, findPre("808 BLOWN"), 0, 0)); Cmd c = {}; c.a = 0; c.b = -1; c.c = -1; c.nd = emptyNode(); c.nd.note[0] = 45; if (k == 1) c.nd.flt.cut[0] = 160; if (k == 2) q.c[0].flt.cut[0] = 160; if (k == 3) q.c[0].fx[0].flt.cut[0] = 160; Engine* e = new Engine(); e->init(); e->P = q; e->preview(c); Svf v = {}; SvfC h = svfc(3000, 0.3f); double sum = 0; float o[256]; for (int i = 0; i < 200; i++) { e->render(o, 128); for (int j = 0; j < 128; j++) { v.run(o[j * 2], h); float x = v.hp(o[j * 2], h); sum += x * x; } } hi[k] = (float)sqrt(sum); delete e; }
    fprintf(tlog, "808 BLOWN above 3 kHz: %.3f, filtered on the node %.3f, the circle %.3f, the first effect %.3f\n", hi[0], hi[1], hi[2], hi[3]); check(hi[1] < hi[0] * 0.9f && hi[2] < hi[0] * 0.5f && hi[3] < hi[0] * 0.95f, "LP works on nodes, circles and effect slots");
}
// how far apart left and right are, below 400 Hz and above 800: every 808 as it comes, then panned with a widener and a reverb on the song
static void testMono() {
    fprintf(tlog, "\n808 (side against middle, dB)   below 400   above 800   the same, panned with a wide master   length to -30 dB\n"); std::vector<std::string> row(NPRE); std::vector<float> worst(NPRE, -200.0f), wide(NPRE, -200.0f);
    crew(NPRE, [&](int i) {
        if (!is808(i)) return; std::string s = str("  %-14s               ", PRE[i].name); float len = 0;
        for (int v = 0; v < 2; v++) {
            Project q; blankProject(q); q.c.push_back(newCircle(q, i, 0, 0)); if (v) { q.c[0].pan = 0.7f; setFx(q.mfx[0], FX_WIDE); setFx(q.mfx[1], FX_REVERB); } Cmd c = {}; c.a = 0; c.b = -1; c.c = -1; c.nd = emptyNode(); c.nd.note[0] = 33; c.nd.pan = v ? -60 : 0; Engine* e = new Engine(); e->init(); e->P = q; e->preview(c);
            Svf f[4][4]; memset(f, 0, sizeof f); double sum[4] = {}; float o[256], top = 0; for (int b = 0; b < 1125; b++) { e->render(o, 128); float pk = 0; for (int j = 0; j < 128; j++) { float m = (o[j * 2] + o[j * 2 + 1]) * 0.5f, d = (o[j * 2] - o[j * 2 + 1]) * 0.5f; pk = tmax(pk, fabsf(m)); for (int z = 0; z < 4; z++) { float x = z & 1 ? d : m; for (int y = 0; y < 4; y++) { SvfC k = svfcFast(z < 2 ? 400.0f : 800.0f, y); f[z][y].run(x, k); x = z < 2 ? f[z][y].lp : f[z][y].hp(x, k); } sum[z] += x * x; } } top = tmax(top, pk); if (!v && pk > top * 0.0316f) len = (b + 1) * 128.0f / SR; } delete e;
            float lo = (float)(10 * log10(sum[1] / tmax(sum[0], 1e-12) + 1e-12)), hi = (float)(10 * log10(sum[3] / tmax(sum[2], 1e-12) + 1e-12)); s += str("%7.1f     %7.1f     ", lo, hi); worst[i] = tmax(worst[i], lo); if (!v) wide[i] = hi;
        } row[i] = s + str("      %.2f s\n", len);
    });
    {   // all twenty in a row, a bar each, to listen to
        Project q; blankProject(q); q.seq.clear(); int f = findPre("808 CLASSIC"); for (int i = 0; i < 20; i++) { q.c.push_back(newCircle(q, f + i, 0, 0)); put(q.c[i], 0, 0, 90, 33, 2); put(q.c[i], 0, 6, 80, 33, 1); put(q.c[i], 0, 10, 90, 36, 2); Seq s = newSeq(PRE[f + i].name, 1); s.pat[i] = 0; q.seq.push_back(s); Block b = { (u8)i, 1 }; q.track.push_back(b); }
        check(bounceWav(q, 0, "test_results\\808s.wav", 0), "a WAV with all the 808s");
    }
    int n = 0, nw = 0; float w = -200; for (int i = 0; i < NPRE; i++) if (is808(i)) { fputs(row[i].c_str(), tlog); n++; nw += wide[i] > -25; w = tmax(w, worst[i]); } check(n == 20, "twenty 808s"); check(w < -30, F("all of them are mono down low, panned or not (worst %.1f dB)", w)); check(nw >= 8, F("and %d of them are wide up high", nw));
}
// the trap drums: how loud, how long, how bright, and which other one of its kind each is closest to (energy in 8 bands over 3 spans of time)
static void testDrums() {
    struct Row { float peak, len, bright, v[24]; std::vector<float> pcm; }; std::vector<Row> R_(NPRE); const int N = SR * 6 / 5;
    crew(NPRE, [&](int i) {
        if (PRE[i].cat <= CAT_808 || PRE[i].cat > CAT_BELL) return; Row& r = R_[i]; r.pcm.resize(N * 2 + 256); Engine* e = new Engine(); e->init(); Cmd m = {}; m.a = m.b = -1; m.c = i; m.nd = emptyNode(); e->preview(m); for (int k = 0; k < N; k += 128) e->render(&r.pcm[k * 2], 128); delete e;
        Svf f[8] = {}; SvfC c[8]; for (int b = 0; b < 8; b++) c[b] = svfc(60 * exp2f(b * 1.1f), 0.4f); double en[24] = {}, all = 0, hz = 0, tot = 0; r.peak = 0; for (int k = 0; k < N; k++) r.peak = tmax(r.peak, fabsf(r.pcm[k * 2])); float env = 0;
        for (int k = 0; k < N; k++) { float s = r.pcm[k * 2]; env = tmax(fabsf(s), env * 0.998f); if (env > r.peak * 0.0316f) r.len = (float)k / SR; int span = k < SR * 0.012f ? 0 : k < SR * 0.06f ? 1 : 2; for (int b = 0; b < 8; b++) { f[b].run(s, c[b]); double z = f[b].bp * c[b].k; z *= z; en[span * 8 + b] += z; all += z; hz += z * b; } tot += s * s; }
        r.bright = 60 * exp2f((float)(hz / tmax(all, 1e-12)) * 1.1f); for (int b = 0; b < 24; b++) r.v[b] = (float)(10 * log10(en[b] / tmax(all, 1e-12) + 1e-5));
    });
    fprintf(tlog, "\ntrap drums            peak   -30 dB at   middle of it   nearest\n"); std::vector<short> pcm; float least = 99; int count[CAT_COUNT] = {}; bool same = false; for (int i = 0; i < NPRE; i++) for (int j = 0; j < i; j++) same |= !strcmp(PRE[i].name, PRE[j].name);
    for (int cat = CAT_TKICK; cat <= CAT_BELL; cat++) {
        const int step = (int)(SR * (cat == CAT_BELL ? 0.42f : 0.30f)); std::vector<float> mix; for (int i = 0; i < NPRE; i++) {
            if (PRE[i].cat != cat) continue; Row& r = R_[i]; size_t at = (size_t)count[cat]++ * step * 2; if (mix.size() < at + N * 2) mix.resize(at + N * 2); for (int k = 0; k < N * 2; k++) mix[at + k] += r.pcm[k] * 1.4f * tmin(1.0f, (N * 2 - k) / 9600.0f);
            int near_ = -1; float best = 1e9f; for (int j = 0; j < NPRE; j++) if (j != i && PRE[j].cat == cat) { float d = 0; for (int b = 0; b < 24; b++) d += (r.v[b] - R_[j].v[b]) * (r.v[b] - R_[j].v[b]); d = sqrtf(d / 24); if (d < best) { best = d; near_ = j; } }
            least = tmin(least, best); fprintf(tlog, "  %-18s  %.3f   %5.0f ms     %6.0f Hz    %4.1f dB  %s\n", PRE[i].name, r.peak, r.len * 1000, r.bright, best, PRE[near_].name);
        }
        for (float v : mix) pcm.push_back((short)(clampf(v, -1, 1) * 32700));
    }
    check(count[CAT_TKICK] == 20 && count[CAT_TSNARE] == 20 && count[CAT_THAT] == 20 && count[CAT_FINGER] == 15 && count[CAT_BELL] == 20, "20 kicks, 20 snares, 20 hats, 15 snaps, 20 cowbells"); check(!same, "no two sounds share a name"); check(least > 1, F("no two are the same sound (closest pair %.1f dB apart)", least)); check(writeWav("test_results\\drums.wav", pcm), F("a WAV with all of them, %.1f s", pcm.size() / 2.0 / SR));
}
// the melodic sounds: one held note each. How loud, how bright, how wide, how far off pitch (dry, scanned around the note), how much
// two hits of the same note differ, and which other melodic sound of any drawer is closest (10 bands over 4 spans of time)
static void testMelodic() {
    struct Row { float peak, rms, bright, wide, cents, twins, v[40]; std::vector<float> pcm; }; std::vector<Row> R_(NPRE); const int N = SR * 2; std::vector<int> all; for (int i = 0; i < NPRE; i++) if (PRE[i].cat > CAT_BELL) all.push_back(i);
    crew((int)all.size(), [&](int z) {
        const int i = all[z]; Row& r = R_[i]; std::vector<float> dry[2]; const int note = PRE[i].lo + 12; const float hz = mtof((float)note);
        for (int k = 0; k < 3; k++) {      // as it comes, then twice without effects or figures
            Project q; blankProject(q); q.c.push_back(newCircle(q, i, 0, 0)); Circle& c = q.c[0]; if (k) { memset(c.fx, 0, sizeof c.fx); memset(&c.flt, 0, sizeof c.flt); c.plain = 1; c.glide = 0; } Cmd m = {}; m.a = 0; m.b = -1; m.c = -1; m.nd = emptyNode(); m.nd.note[0] = (u8)note; m.nd.len = 11;
            Engine* e = new Engine(); e->init(); e->P = q; e->rng = 0x9E3779B9u + k * 7919; e->preview(m); std::vector<float>& o = k ? dry[k - 1] : r.pcm; o.resize(N * 2 + 256); for (int s = 0; s < N; s += 128) e->render(&o[s * 2], 128); delete e;
        }
        Svf f[10] = {}; SvfC c[10]; for (int b = 0; b < 10; b++) c[b] = svfc(45 * exp2f(b * 0.88f), 0.45f); double en[40] = {}, sum = 0, tot = 0, side = 0, cen = 0; r.peak = 0;
        for (int s = 0; s < N; s++) { const float l = r.pcm[s * 2], rr = r.pcm[s * 2 + 1], x = (l + rr) * 0.5f, t = (float)s / SR; r.peak = tmax(r.peak, tmax(fabsf(l), fabsf(rr))); tot += x * x; side += (l - rr) * (l - rr) * 0.25f; const int span = t < 0.05f ? 0 : t < 0.25f ? 1 : t < 0.9f ? 2 : 3; for (int b = 0; b < 10; b++) { f[b].run(x, c[b]); double e = f[b].bp * c[b].k; e *= e; en[span * 10 + b] += e; sum += e; cen += e * b; } }
        r.rms = (float)sqrt(tot / N); r.bright = 45 * exp2f((float)(cen / tmax(sum, 1e-12)) * 0.88f); r.wide = (float)(10 * log10(side / tmax(tot, 1e-12) + 1e-9)); for (int b = 0; b < 40; b++) r.v[b] = (float)(10 * log10(en[b] / tmax(sum, 1e-12) + 1e-5));
        double best = 0; r.cents = 0; const int A0 = (int)(SR * 0.25f), A1 = (int)(SR * 0.95f); for (int h = 1; h <= 3; h++) for (int ct = -80; ct <= 80; ct += 4) { const double w = TAU * hz * h * pow(2.0, ct / 1200.0) / SR; double a = 0, b = 0; for (int s = A0; s < A1; s += 4) { const double win = 0.5 - 0.5 * cos(TAU * (s - A0) / (A1 - A0)), x = (dry[0][s * 2] + dry[0][s * 2 + 1]) * win; a += x * cos(w * s); b += x * sin(w * s); } const double p = a * a + b * b; if (p > best) { best = p; r.cents = (float)ct; } }
        double d = 0, p = 1e-12; for (int s = 0; s < N * 2; s++) { const double u = dry[0][s] - dry[1][s]; d += u * u; p += (double)dry[0][s] * dry[0][s] + (double)dry[1][s] * dry[1][s]; } r.twins = (float)(10 * log10(d / p + 1e-9));
    });
    fprintf(tlog, "\ntrims that would even them out:\n"); for (int i : all) fprintf(tlog, "    { \"%s\", %.2ff },\n", PRE[i].name, LOOK.trim[i] * tmin(0.36f / R_[i].peak, 0.085f / R_[i].rms));
    fprintf(tlog, "\nmelodic trap              peak    rms   middle of it   sides     off pitch   two hits differ   nearest\n"); float least = 99, off = 0, same = 99; int count[CAT_COUNT] = {}; std::vector<short> pcm; std::vector<float> mix; const int step = (int)(SR * 1.12f); size_t at_ = 0;
    for (int i : all) {
        Row& r = R_[i]; int nr = -1; float best = 1e9f; for (int j : all) if (j != i) { float d = 0; for (int b = 0; b < 40; b++) d += (r.v[b] - R_[j].v[b]) * (r.v[b] - R_[j].v[b]); d = sqrtf(d / 40); if (d < best) { best = d; nr = j; } }
        least = tmin(least, best); off = tmax(off, fabsf(r.cents)); same = tmin(same, r.twins); count[PRE[i].cat]++; fprintf(tlog, "  %-22s  %.3f  %.4f   %6.0f Hz   %6.1f dB   %+4.0f cents    %6.1f dB      %4.1f dB  %s\n", PRE[i].name, r.peak, r.rms, r.bright, r.wide, r.cents, r.twins, best, PRE[nr].name);
        if (mix.size() < at_ + N * 2) mix.resize(at_ + N * 2); for (int s = 0; s < N * 2; s++) mix[at_ + s] += r.pcm[s] * tmin(1.0f, (N * 2 - s) / 40000.0f); at_ += step * 2;
    }
    for (size_t s = 0; s + 7 < mix.size(); s += 4) pcm.push_back((short)(clampf((mix[s] + mix[s + 1] + mix[s + 2] + mix[s + 3]) * 0.40f, -1, 1) * 32700));      // half the rate and mono, to keep it small enough to send
    int few = 99; for (int k = CAT_ABASS; k < CAT_COUNT; k++) few = tmin(few, count[k]); check(few >= 7, F("%d melodic sounds, every drawer has at least %d", (int)all.size(), few)); check(least > 1, F("no two are the same sound (closest pair %.1f dB apart)", least)); check(off <= 28, F("all of them are in tune (furthest off %.0f cents)", off)); check(same > -45, F("no note comes out exactly the same twice (closest %.1f dB)", same)); check(writeWav("test_results\\melodic.wav", pcm, SR / 2, 1), F("a WAV with all of them, %.0f s", pcm.size() * 2.0 / SR));
}
// rolls four beats of every mood: all eight roles filled, no combination or melodic sound twice, clean and light enough to play. The first ones go into two WAVs
static void testRoll() {
    fprintf(tlog, "\nrolled beats\n"); struct Roll { Project q; int mood, made[8]; Level l; double load; }; std::vector<Roll*> all; bool full = true, tune = true; int again = 0; memset(g_rolled, 0, sizeof g_rolled); g_rollRng = 0x51F15EEDu;
    for (const char* s : MOODPICK) { std::string t(s); size_t a = 0; while (a < t.size()) { size_t b = t.find(',', a); if (b == std::string::npos) b = t.size(); if (findPre(t.substr(a, b - a).c_str()) < 0) check(false, F("%s exists", t.substr(a, b - a).c_str())); a = b + 1; } } for (const Fig& f : FIGS) if (findPre(f.name) < 0) check(false, f.name); for (const Kit& k : KITS) if (findPre(k.name) < 0) check(false, k.name);
    for (int k = 0; k < 4; k++) for (int m = 0; m < M_COUNT; m++) {
        Roll* r = new Roll(); blankProject(r->q); r->q.bpm = MOODS[m].bpm; r->q.seq[0].bars = 4; r->mood = m; full &= rollBeat(r->q, m, 0, r->made); for (int i = 0; i < 8; i++) { if (r->made[i] < 0) { full = false; fprintf(tlog, "     %s: nothing for role %d\n", MOODNAME[m], i); continue; } const Circle& c = r->q.c[r->made[i]]; if (c.poly) for (const Node& n : c.p[0].s) if (n.on) for (int j = 0; j < n.n; j++) tune &= inScale(r->q, n.note[j]) && n.note[j] >= c.lo && n.note[j] <= c.lo + c.range; }
        for (Roll* o : all) { int same = 0; for (int i = 0; i < 8; i++) if (o->made[i] >= 0 && r->made[i] >= 0) same += o->q.c[o->made[i]].inst == r->q.c[r->made[i]].inst; again = tmax(again, same); } all.push_back(r);
    }
    crew((int)all.size(), [&](int i) { Roll& r = *all[i]; Engine* e = new Engine(); e->init(); e->P = r.q; e->play(false, 0, 0); FILETIME a, b, c, d, u; GetThreadTimes(GetCurrentThread(), &a, &b, &c, &d); r.l = measure(e, 9); GetThreadTimes(GetCurrentThread(), &a, &b, &c, &u); r.load = (((u64)u.dwHighDateTime << 32 | u.dwLowDateTime) - ((u64)d.dwHighDateTime << 32 | d.dwLowDateTime)) * 1e-7 / 9; delete e; });
    bool ok = true; double load = 0; for (Roll* r : all) { ok &= !r->l.bad && r->l.peak < 1 && r->l.rms > 0.03f; load = tmax(load, r->load); std::string s; for (int k : r->made) if (k >= 0) s += std::string(s.empty() ? "" : ", ") + PRE[r->q.c[k].inst].name; fprintf(tlog, "  %-7s peak %.2f rms %.3f, %4.1f%% of a core   %s\n", MOODNAME[r->mood], r->l.peak, r->l.rms, r->load * 100, s.c_str()); }
    check(full, "every mood has a sound for all eight roles"); check(tune, "every note is in the scale and on its rings"); check(again <= 3, F("no two beats share more than %d of their sounds", again)); check(ok, "they play cleanly"); check(load < 0.4, F("the heaviest takes %.0f%% of a core", load * 100));
    std::vector<short> out[2]; crew(2, [&](int w) { for (int m = w * 3; m < w * 3 + 3; m++) { Engine* e = new Engine(); e->init(); e->P = all[m]->q; e->play(false, 0, 0); const int n = (int)(songSeconds(e->P, 0) * SR) / 512; float o[1024]; for (int k = 0; k < n; k++) { e->render(o, 512); const float g = tmin(1.0f, (n - k) / 40.0f); for (float v : o) out[w].push_back((short)(clampf(v * g, -1, 1) * 32700)); } delete e; } });
    check(writeWav("test_results\\moods1.wav", out[0]) && writeWav("test_results\\moods2.wav", out[1]), "two WAVs with a beat in every mood"); for (Roll* r : all) delete r; memset(g_rolled, 0, sizeof g_rolled);
}
// counts and times the hits of one circle with a node on its first step (or on all of them)
static void testSpin() {
    auto hits = [](int div, int turn, bool all, float bpm, float sec, double& uneven) {
        Project q; blankProject(q); q.bpm = bpm; q.c.push_back(newCircle(q, 0, 0, 0)); q.c[0].p[0].div = (u8)div; q.c[0].p[0].turn = (u8)turn; for (int i = 0; i < (all ? div : 1); i++) q.c[0].p[0].s[i].on = 1; q.seq[0].pat[0] = 0; q.seq[0].bars = 4;
        Engine* e = new Engine(); e->init(); e->P = q; e->play(false, 0, 0); std::vector<double> at; float o[32]; u32 last = 0; int N = (int)(sec * SR) / 16;
        for (int i = 0; i < N; i++) { e->render(o, 16); if (e->ids != last) { last = e->ids; double late = 0; for (Voice& v : e->v) if (v.live && v.id == last * 8) late = v.wait > 0 ? v.wait : -v.t * SR; at.push_back(i * 16 + 16 + late); } } delete e;
        uneven = 0; for (size_t i = 1; i < at.size(); i++) uneven = tmax(uneven, fabs(at[i] - at[i - 1] - (at.back() - at[0]) / (at.size() - 1))); return (int)at.size();
    };
    // 24 s at 120 bpm is 12 bars, so 192 sixteenths: a little less than that, to stop short of the next hit
    static const struct { int div, turn; bool all; float bpm; int want; } T[] = { { 16, SPIN16, false, 120, 12 }, { 8, SPIN16, false, 120, 24 }, { 6, SPIN16, false, 120, 32 }, { 6, SPIN16, false, 240, 64 }, { 6, 1, true, 120, 72 }, { 7, 1, true, 120, 84 }, { 5, 0, true, 120, 120 }, { 5, 7, false, 120, 20 }, { 12, 11, false, 120, 12 }, { 31, 0, true, 120, 744 } };
    double un[10]; int got[10]; crew(10, [&](int i) { got[i] = hits(T[i].div, T[i].turn, T[i].all, T[i].bpm, 23.99f, un[i]); });
    fprintf(tlog, "\n"); for (int i = 0; i < 10; i++) { auto& t = T[i]; double u = un[i]; int n = got[i]; check(n == t.want && u < 40, F("%d x %s at %.0f bpm: %d hits in 12 bars of 120 (want %d), uneven by %.1f samples", t.div, SPINNAME[t.turn], t.bpm, n, t.want, u)); }
}
// how long 10 ms blocks of the starter song take: it's the slowest one that makes sound break up, not the average
static void testBlocks() {
    LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq); Project q; demoProject(q); Engine* e = new Engine(); e->init(); e->P = q; e->play(true, 0, 0); std::vector<double> ms; float o[960];
    for (int i = 0; i < 6000; i++) { if (i == 5000) e->stop(); QueryPerformanceCounter(&a); e->render(o, 480); QueryPerformanceCounter(&b); ms.push_back((b.QuadPart - a.QuadPart) * 1000.0 / fq.QuadPart); } delete e;
    double tailAvg = 0; for (int i = 5000; i < 6000; i++) tailAvg += ms[i] / 1000; std::sort(ms.begin(), ms.end()); fprintf(tlog, "10 ms blocks: middle %.2f ms, 99%% under %.2f ms, slowest %.2f ms, fading out after stop %.2f ms\n", ms[3000], ms[5940], ms.back(), tailAvg);
}
// the real sound device, at volume 0, with the interface drawing and the song being edited the whole time
static void testLive() {
    Project q; demoProject(q); q.master = 0; P = q; A.start(q); if (!A.ok) { fprintf(tlog, "no sound device here, live output not tried\n"); return; }
    float l[MAXC + 1]; Cmd c = {}; c.type = CMD_PLAY; c.a = 1; A.send(c); Sleep(500); A.drops = 0; A.worst = 0; A.least = 1 << 20; LONG n0 = A.blocks; Pos a = A.where(q.bpm, l); double t0 = GetTickCount64() / 1000.0; int fr = 0; double back = 0, last = a.tick;
    while (GetTickCount64() / 1000.0 - t0 < 8) { tick(); q.c[0].pan = 0.1f * sinf(fr * 0.1f); A.setProject(q); Pos p = A.where(q.bpm, l); if (p.tick < last && last - p.tick < BAR / 2) back = tmax(back, last - p.tick); last = p.tick; fr++; Sleep(8); }
    double sec = GetTickCount64() / 1000.0 - t0; fprintf(tlog, "live: %.1f s, %ld blocks, %ld dropouts, slowest block %.2f ms, %d frames drawn, hand jumped back at most %.2f ticks\n", sec, A.blocks - n0, A.drops, (double)A.worst, fr, back);
    double speed = (A.blocks - n0) * 0.01 / sec; fprintf(tlog, "queue never below %.0f ms of 80, running at %.3fx speed\n", A.least / 48.0, speed); check(A.drops == 0 && A.least >= 2400, "no dropouts, with plenty in hand"); check(speed > 0.98 && speed < 1.02, "right speed");
    A.stall = 50; Sleep(400); fprintf(tlog, "with a faked 50 ms hiccup: %ld dropouts, queue down to %.0f ms\n", A.drops, A.least / 48.0); check(A.drops == 0 && A.stall == 0 && A.least < 2400, "a 50 ms hiccup can't be heard"); check(back < 0.5, "the hand never jumps back"); c.type = CMD_STOP; A.send(c); Sleep(200); check(!A.where(q.bpm, l).playing, "and it stops"); A.stop();
}

static int selftest() {
    tlog = fopen("test_results\\selftest.log", "wb"); if (!tlog) return 1; fastFloats(); check(g.fontOk && g.bake[0][0].b[0]['H' - 32].h == 9, "Chopin Light loads, capitals 9 px high"); fprintf(tlog, "font atlas %d x %d\n", (int)Draw::AW, g.atlasH); { static const struct { const char *in, *out; } N[] = { { "SNARE ACCENT", "Snare Accent" }, { "808S", "808s" }, { "FM KEYS", "FM Keys" }, { "808 LO-FI", "808 Lo-Fi" }, { "7TH", "7th" }, { "C#4", "C#4" }, { "LP: takes the highs", "LP: takes the highs" }, { "\1TNT", "TNT" } }; for (auto& n : N) check(!strcmp(Draw::cased(n.in), n.out), F("%s is shown as %s", n.in, n.out)); } fprintf(tlog, "%d instruments\n", NPRE);
    genre = G_BASICS; openCat = CAT_DRUM; at(640, 60); tick(2); shot("01_start");
    pos.playing = true; g_want = true; pos.seq = cur = 2; pos.block = 2; pos.rep = 1; pos.tick = pos.run = 230; g_song = true; for (int i = 0; i < 7; i++) lev[i] = 0.3f; shot("02_playing"); pos.playing = g_want = g_song = false; pos.block = -1; memset(lev, 0, sizeof lev);
    float x, y;
    cur = 1; tick(); onClock(5, 2, 72, x, y); click(x, y); Node* n = selNode(); check(n && n->n == 4 && n->note[3] == 72 && tab == 0, "clicking a used spoke adds to the chord"); shot("03_node");
    click(x, y, true); check(pattern(5).s[2].n == 3, "right-click erases one note"); undo(); check(pattern(5).s[2].n == 4, "undo"); redo(); check(pattern(5).s[2].n == 3, "redo");
    onClock(4, 5, 45, x, y); at(x, y); press(); { float x2, y2; onClock(4, 9, 45, x2, y2); at(x2, y2); } release(); n = &pattern(4).s[5]; check(n->on && n->note[0] == 45 && n->len == 4, "dragging on makes the note longer");
    onClock(4, 5, 45, x, y); at(x, y); press(); { float x2, y2; onClock(4, 7, 40, x2, y2); at(x2, y2); } release(); check(!pattern(4).s[5].on && pattern(4).s[7].on && pattern(4).s[7].note[0] == 40, "dragging a note moves it");
    onClock(0, 1, 60, x, y); at(x, y); press(); onClock(0, 2, 60, x, y); at(x, y); onClock(0, 3, 60, x, y); at(x, y); release(); check(pattern(0).s[1].on && pattern(0).s[2].on && pattern(0).s[3].on, "dragging paints hits");
    x = scrX(P.c[5].x); y = scrY(P.c[5].y); click(x, y); check(selC == 5 && tab == 1, "the middle selects the circle"); shot("04_circle");
    at(x, y); press(); at(x + 30, y - 10); float ox = P.c[5].x; release(); check(fabsf(ox) > 10, "and drags it"); undo(); check(fabsf(P.c[5].x) < 0.01f, "undo puts it back");
    { Rc r = { LW - RIGHTW + 20, TOP + 60, 0, 0 }; click(r.x + 40, r.y); check(g_pop.open, "the sound list opens"); shot("05_sounds"); int before = P.c[selC].inst; click(LW - RIGHTW - 200, TOP + 150); check(!g_pop.open && (selC < 0 || P.c[selC].inst != before), "and picks a sound"); undo(); }
    int cnt = (int)P.c.size(); at(60, TOP + 45 + 19 + 8); press(); at(300, 100); shot("06_dragging_in"); release(); check((int)P.c.size() == cnt + 1 && selC == cnt && P.c[cnt].inst == 0, "dragging an instrument in makes a circle"); delCircle(); check(!P.c[cnt].used, "delete");
    selC = 6; tab = 1; tick(); click(82 + 37 + 26 * 3 + 10, LH - BOT + 40); check(P.seq[cur].pat[6] == 3, "pattern buttons"); undo();
    { size_t t = P.track.size(); float bx = 86; for (const Block& b : P.track) bx += blockW(b) + 3; click(bx + 20, LH - BOT + 75); check(P.track.size() == t + 1 && P.track.back().seq == cur, "add to the track"); at(100, LH - BOT + 75); in.wheel = 1; tick(); check(P.track[0].rep == 2, "the wheel adds repeats"); at(100, LH - BOT + 75); press(); at(86 + blockW(P.track[0]) + 3 + blockW(P.track[1]) - 6.0f, LH - BOT + 75); release(); check(P.track[1].seq == 0 && P.track[1].rep == 2, "blocks can be dragged"); }
    { selC = 0; tab = 1; selS = -1; tick(); float bx = LW - RIGHTW + 40, by = TOP + 80; click(bx, by); check(P.c[0].poly && pattern(0).s[0].note[0] == 60, "a kick can be chromatic"); shot("13_chromatic_kick"); click(bx + 120, by); check(!P.c[0].poly && pattern(0).s[0].tune == 0, "and one-shot again"); undo(); undo(); selC = 5; tab = 1; tick(); click(bx + 120, by); check(!P.c[5].poly && pattern(5).s[0].tune == 0 && pattern(5).s[2].tune == 3, "a synth can be one-shot and keeps its tune"); undo(); check(P.c[5].poly && pattern(5).s[0].n == 3, "undo brings the chords back"); }
    {   // steps: the - and + in the middle, the lock, and nodes surviving a trip to fewer steps and back
        g_refit = true; tick(); Pattern& p = pattern(0); Pattern was = p; int nu = (int)undoL.size(); float hx = scrX(P.c[0].x), hy = scrY(P.c[0].y) + 14; click(hx - 17, hy); check(p.div == 8 && !P.c[0].unlocked && turnLen(p) == 96, "locked: - halves the steps, and the trip"); click(hx + 17, hy); check(p.div == 16 && !memcmp(&was, &p, sizeof p), "+ brings back the same pattern");
        click(541 + 85 + 30, LH - BOT + 40); check(P.c[0].unlocked, "the lock button unlocks"); click(hx - 17, hy); check(p.div == 15, "unlocked: - takes one off"); while (p.div > 6) click(hx - 17, hy); check(turnLen(p) == 72, "6 sixteenths is a beat and a half");
        pos.playing = true; pos.seq = cur; pos.run = pos.tick = 300; at(hx - 17, hy); shot("14_six_steps"); pos.playing = false; click(541 + 40, LH - BOT + 40); check(g_pop.open && g_pop.items.size() == 32, "unlocked: the list has every number"); shot("15_steps_list"); in.lp = false; g_pop.open = false; tick(); toggleLock(0); check(p.div == 8 && !P.c[0].unlocked, "locking again goes to the nearest of 2 4 8 16 32"); while ((int)undoL.size() > nu) undo(); check(!memcmp(&was, &pattern(0), sizeof was), "undo all of it");
    }
    selC = 2; tab = 1; g_edit.id = 0; click(LW - RIGHTW + 40, TOP + 40); in.chars = "\b\b\bTick"; tick(); in.keys.push_back(VK_RETURN); tick(); check(!strcmp(P.c[2].name, "Tick"), "renaming");
    setFx(P.c[2].fx[0], FX_CRUSH); setFx(P.c[2].fx[1], FX_DELAY); setFx(P.c[2].fx[2], FX_TAPE); setFx(P.c[2].fx[3], FX_LP); shot("07_full_rack"); selC = 5; tab = 1; for (int i = 0; i < 4; i++) setFx(P.c[5].fx[i], FX_PHASER); shot("08_tallest_panel");
    {   // the panel is too tall now: the scroll bar gets to the bottom, and the buttons there work
        at(LW - 4, TOP + 60); press(); at(LW - 4, LH - BOT - 4); release(); check(g_scroll[1] > 50, "the settings scroll"); shot("16_scrolled"); int before = 0, after = 0; for (Circle& c : P.c) before += c.used; click(LW - RIGHTW + 40, LH - BOT - 14); for (Circle& c : P.c) after += c.used; check(after == before + 1, "and DUPLICATE at the bottom can be clicked"); undo(); g_scroll[1] = 0;
    }
    {   // the trap tab: a blank map, an 808 dragged in, a pattern, filters through the interface
        std::vector<Project> keep = undoL; Project was = P; newSong(); tick(); click(40, TOP + 30); check(genre == G_TRAP && openCat == CAT_808, "the TRAP tab opens"); shot("17_trap_empty"); static const char* W[3] = { "808 BLOWN", "808 CATHEDRAL", "808 METAL" }; static const float WX[3] = { 330, 560, 850 };
        for (int k = 0; k < 3; k++) { int i = findPre(W[k]) - findPre("808 CLASSIC"); at(60, listTop() + 19 + 16 * i + 8.0f); press(); at(WX[k], k & 1 ? 420.0f : 230.0f); release(); check((int)P.c.size() == k + 1 && !strcmp(P.c[k].name, W[k]) && P.c[k].lowmono && P.c[k].mono && P.c[k].fx[0].type, F("%s comes with its effects", W[k])); }
        static const int ST[6] = { 0, 3, 6, 8, 11, 14 }, NT[6] = { 33, 33, 36, 33, 40, 38 }; for (int k = 0; k < 3; k++) for (int i = 0; i < 6; i++) put(P.c[k], 0, ST[i], 90, NT[(i + k) % 6], i % 3 ? 1.0f : 3.0f); selC = 0; tab = 1; g_refit = true; tick(2); float fy = -1; for (float y = TOP + 200; y < LH - BOT; y += 4) { at(LW - RIGHTW + 20, y); if (g_hint.find("LP: takes the highs out of this circle") == 0) { fy = y; break; } } check(fy > 0, "a circle has an LP slider");
        click(LW - RIGHTW + 60, fy + 4); check(P.c[0].flt.cut[0] > 60 && !P.c[0].flt.cut[1], "it can be turned"); click(LW - RIGHTW + 200, fy + 4); check(g_pop.open && g_pop.items.size() == CV_COUNT, "the curve list opens"); shot("18_curves"); in.lp = false; g_pop.open = false; tick(); P.c[0].flt.type[0] = CV_COMBP; P.c[0].flt.res[0] = 200; P.c[0].flt.cut[0] = 110; pos.playing = true; pos.seq = 0; pos.run = pos.tick = 100; lev[0] = lev[1] = lev[2] = 0.3f; tick(); shot("19_trap_808s"); pos.playing = false; memset(lev, 0, sizeof lev);
        P.c[0].p[0].s[0].flt.cut[1] = 120; P.c[0].p[0].s[0].flt.type[1] = CV_VOWEL; selS = 0; tab = 0; tick(); shot("20_node_filter"); Project q; bool ok = saveProject(P, "test_results\\trap.ggt") && loadProject(q, "test_results\\trap.ggt"); check(ok && !memcmp(&q.c[0], &P.c[0], sizeof(Circle) - sizeof P.c[0].p) && !memcmp(&q.c[0].p[0].s[0].flt, &P.c[0].p[0].s[0].flt, sizeof(Filt)) && !memcmp(q.c[2].fx, P.c[2].fx, sizeof q.c[2].fx), "filters and effects are saved and loaded");
        tab = 1; selS = -1; tick(); applyKit(P.c[0], P.c[0].inst); int old = P.c[0].inst; P.c[0].inst = (u16)findPre("KICK"); applyKit(P.c[0], old); check(!fxAny(P.c[0].fx) && !filtOn(P.c[0].flt) && !P.c[0].lowmono, "swapping an 808 away takes its own effects along");
        // the other drawers: each opens and fits above the song, and a small beat out of all of them
        for (int k = CAT_TKICK; k < CAT_COUNT; k++) { openCat = -1; g_listY = 0; tick(2); click(60, listTop() + 19 * (k - CAT_808) + 8.0f); tick(2); int n = 0; for (int i = 0; i < NPRE; i++) n += PRE[i].cat == k; const float head = 19.0f * (k - CAT_808), end = head + 19 + 16 * n; check(openCat == k && head >= g_listY && end <= g_listY + LH - BOT - listTop() - 2, F("%s opens with all %d in view", CATNAME[k], n)); }
        shot("22_scrolled_list"); at(60, 400); in.wheel = 9; tick(2); check(g_listY == 0, "the wheel scrolls the list");
        // a mood leaves only what fits it, and rolling deals eight sounds and a beat
        newSong(); for (int m = 0; m < M_COUNT; m++) { click(30.0f + m % 3 * 55, TOP + 45 + 9.0f + m / 3 * 20); int n = 0; for (int i = 0; i < NPRE; i++) n += PRE[i].cat >= CAT_808 && fits(i); check(mood == m && n >= 35, F("%s has %d sounds", MOODNAME[m], n)); if (m == M_CHILL) { openCat = CAT_EPNO; g_bring = openCat; tick(2); shot("23_mood_list"); } }
        click(30.0f + 2 * 55, TOP + 45 + 29.0f); check(mood < 0, "clicking the mood again shows everything"); click(30.0f + 55, TOP + 45 + 9.0f); click(80, TOP + 45 + 49.0f); { int n = 0; for (const Circle& c : P.c) n += c.used && patUsed(c.p[0]); check(n == 8 && !strncmp(P.seq[cur].name, "MELODY", 6) && P.bpm == 142, "ROLL A BEAT fills a blank map"); } shot("24_rolled"); click(80, TOP + 45 + 49.0f); check(P.seq.size() == 2 && cur == 1 && P.c.size() == 16, "and again next to it, as a sequence of its own"); undo(); check(P.seq.size() == 1, "undo takes it back"); mood = -1;
        newSong(); { P.c.push_back(newCircle(P, findPre("CHORD RHODES NINTH"), 0, 0)); P.seq[0].pat[0] = 0; put(P.c[0], 0, 0, 85, 57, 8); selC = 0; tab = 1; openCat = CAT_FIG; g_bring = CAT_FIG; g_refit = true; tick(2); shot("25_chord_sound"); float fy = -1; for (float y = TOP + 100; y < LH - BOT; y += 4) { at(LW - RIGHTW + 60, y); if (g_hint.find("One note plays") == 0) { fy = y; break; } } click(LW - RIGHTW + 60, fy + 4); check(fy > 0 && P.c[0].plain, "a sound's own chord can be switched off"); Project q; check(saveProject(P, "test_results\\trap.ggt") && loadProject(q, "test_results\\trap.ggt") && q.c[0].plain && q.c[0].inst == P.c[0].inst, "  and that's saved"); }
        openCat = CAT_BELL; g_listY = 0; newSong(); static const char* B[5] = { "KICK SNAPPY", "SNARE ACCENT", "HAT SPLASHY", "SNAP HALL", "COWBELL PHONK" }; for (int k = 0; k < 5; k++) { int i = findPre(B[k]); P.c.push_back(newCircle(P, i, k < 4 ? -330.0f + 220 * k : 0.0f, k < 4 ? 180.0f : -120.0f)); P.seq[0].pat[k] = 0; for (int s = k == 1 ? 8 : k == 3 ? 4 : 0; s < 16; s += k == 0 ? 6 : k == 1 ? 16 : k == 2 ? 2 : k == 3 ? 8 : 3) put(P.c[k], 0, s, 85, k == 4 ? s == 6 ? 72 : s == 9 ? 76 : 69 : 60); } g_refit = true; selC = 4; tab = 1; tick(2); shot("21_trap_drums"); P = was; undoL = keep; genre = G_BASICS; openCat = CAT_DRUM; fresh(); tick();
    }
    { std::string f = "test_results\\roundtrip.ggt", f2 = "test_results\\roundtrip2.ggt"; Project q; bool ok = saveProject(P, f.c_str()) && loadProject(q, f.c_str()) && saveProject(q, f2.c_str()); std::string s[2]; for (int i = 0; i < 2; i++) { FILE* z = fopen(i ? f2.c_str() : f.c_str(), "rb"); int c; if (z) { while ((c = fgetc(z)) != EOF) s[i] += (char)c; fclose(z); } } check(ok && s[0].size() > 500 && s[0] == s[1], "save, load, save again gives the same file"); }
    {   // a song saved before steps had lengths: 16 in a bar, 12 in a bar, and one that has to stay squeezed (24 in 2 bars is 1/8T, 6 in a bar is 1/4T, 3 in a bar has no name)
        std::string z(" 0 0 0 0"), fx = z + z + z + z; FILE* f = fopen("test_results\\old.ggt", "wb"); fprintf(f, "ggtracker 1\nsong 100 0 0.8 9 1 1 1%s\ncircle 0 0 0 0 0 48 12 0 0 105 0.75 0 0 .5 .5 .5 .5 .5 .5 .5 .5%s\ninst KICK\nname KICK\npat 0 16 1\nnode 0 80 100 1 0 0 1%s 1 60\npat 1 12 1\nnode 0 80 100 1 0 0 1%s 1 60\npat 2 3 1\nnode 0 80 100 1 0 0 1%s 1 60\nseq 4 0:0\nname A\n", fx.c_str(), fx.c_str(), fx.c_str(), fx.c_str(), fx.c_str()); fclose(f);
        Project q; bool ok = loadProject(q, "test_results\\old.ggt") && q.c.size() == 1; check(ok && q.c[0].unlocked && q.c[0].p[0].turn == SPIN16 && q.c[0].p[1].turn == 11 && q.c[0].p[2].turn == 1, "old songs load with the same timing"); if (ok) for (int i = 0; i < 3; i++) check(turnLen(q.c[0].p[i]) == BAR && q.c[0].p[i].s[0].on, "  still one bar");
    }
    newSong(); tick(); shot("09_empty"); undo(); g_refit = true; TW = 1150; TH = 720; shot("10_smallest"); TW = 2560; TH = 1440; g_refit = true; shot("11_big"); TW = 1920; TH = 1080; g_refit = true; shot("12_1080p"); testSound();
    testFilters(); testMono(); testDrums(); testMelodic(); testRoll(); testSpin(); testBlocks(); testLive();
    fprintf(tlog, "\n%s (%d failed)\n", tfails ? "SELFTEST FAILED" : "SELFTEST PASSED", tfails); fclose(tlog); return tfails ? 1 : 0;
}
