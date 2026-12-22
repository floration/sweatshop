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

// each instrument and each effect is a job of its own, spread over half the cores
struct Job { std::string log; std::vector<std::string> bad; };
static std::string str(const char* fmt, ...) { char b[200]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return b; }
static void instJob(int i, Job& j) {
    Engine* e = new Engine(); e->init(); Cmd m = {}; m.a = m.b = -1; m.c = i; m.nd = emptyNode(); e->preview(m); Level l = measure(e, 1), t = measure(e, 8); j.log += str("  %-14s  %.3f   %.4f  %.5f\n", PRE[i].name, l.peak, l.rms, t.tail);
    if (l.bad || t.bad || l.peak < 0.03f || l.peak > 0.99f || t.tail > 0.01f) j.bad.push_back(str("%s sounds right", PRE[i].name)); delete e;
    // every knob at both ends
    for (int k = 0; k < KNOBS * 2; k++) {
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
static void testSound() {
    LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq); std::vector<Job> job(NPRE + FX_COUNT); volatile LONG next = 0; std::vector<std::thread> pool; int nt = tmax(1, (int)std::thread::hardware_concurrency() / 2);
    for (int k = 0; k < nt; k++) pool.emplace_back([&] { fastFloats(); for (;;) { int i = InterlockedIncrement(&next) - 1; if (i >= (int)job.size()) return; if (i < NPRE) instJob(i, job[i]); else fxJob(i - NPRE, job[i]); } }); for (auto& t : pool) t.join();
    for (int i = 0; i < (int)job.size(); i++) { if (!i) fprintf(tlog, "\ninstrument        peak    rms     after 9 s\n"); if (i == NPRE) fprintf(tlog, "\neffect            peak    rms\n"); fputs(job[i].log.c_str(), tlog); for (auto& s : job[i].bad) check(false, s.c_str()); }
    { Project q; demoProject(q); Engine* e = new Engine(); e->init(); e->P = q; e->play(true, 0, 0); QueryPerformanceCounter(&a); Level l = measure(e, 30); QueryPerformanceCounter(&b); double load = (b.QuadPart - a.QuadPart) / (double)fq.QuadPart / 30; fprintf(tlog, "\nstarter song: peak %.3f rms %.4f, uses %.1f%% of one core\n", l.peak, l.rms, load * 100); check(!l.bad && l.peak < 1 && l.rms > 0.03f && load < 0.5, "the starter song plays"); delete e; }
    { Project q; demoProject(q); q.track.clear(); volatile float pr = 0; bool ok = bounceWav(q, 1, "test_results\\bounce.wav", &pr); FILE* f = fopen("test_results\\bounce.wav", "rb"); long n = 0; if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fclose(f); } double s = (n - 44) / (double)(SR * 4), w = songSeconds(q, 1); fprintf(tlog, "wav: %.2f s for %.2f s of music\n", s, w); check(ok && s >= w - 0.05 && s < w + 12, "a WAV comes out at the right length"); }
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
    tlog = fopen("test_results\\selftest.log", "wb"); if (!tlog) return 1; fastFloats(); check(g.fontOk && g.capH == 9, "Determination loads at 12 px"); fprintf(tlog, "%d instruments\n", NPRE);
    at(640, 60); tick(2); shot("01_start");
    pos.playing = true; g_want = true; pos.seq = cur = 2; pos.block = 2; pos.rep = 1; pos.tick = 230; g_song = true; for (int i = 0; i < 7; i++) lev[i] = 0.3f; shot("02_playing"); pos.playing = g_want = g_song = false; pos.block = -1; memset(lev, 0, sizeof lev);
    float x, y;
    cur = 1; tick(); onClock(5, 2, 72, x, y); click(x, y); Node* n = selNode(); check(n && n->n == 4 && n->note[3] == 72 && tab == 0, "clicking a used spoke adds to the chord"); shot("03_node");
    click(x, y, true); check(pattern(5).s[2].n == 3, "right-click erases one note"); undo(); check(pattern(5).s[2].n == 4, "undo"); redo(); check(pattern(5).s[2].n == 3, "redo");
    onClock(4, 5, 45, x, y); at(x, y); press(); { float x2, y2; onClock(4, 9, 45, x2, y2); at(x2, y2); } release(); n = &pattern(4).s[5]; check(n->on && n->note[0] == 45 && n->len == 4, "dragging on makes the note longer");
    onClock(4, 5, 45, x, y); at(x, y); press(); { float x2, y2; onClock(4, 7, 40, x2, y2); at(x2, y2); } release(); check(!pattern(4).s[5].on && pattern(4).s[7].on && pattern(4).s[7].note[0] == 40, "dragging a note moves it");
    onClock(0, 1, 60, x, y); at(x, y); press(); onClock(0, 2, 60, x, y); at(x, y); onClock(0, 3, 60, x, y); at(x, y); release(); check(pattern(0).s[1].on && pattern(0).s[2].on && pattern(0).s[3].on, "dragging paints hits");
    x = scrX(P.c[5].x); y = scrY(P.c[5].y); click(x, y); check(selC == 5 && tab == 1, "the middle selects the circle"); shot("04_circle");
    at(x, y); press(); at(x + 30, y - 10); float ox = P.c[5].x; release(); check(fabsf(ox) > 10, "and drags it"); undo(); check(fabsf(P.c[5].x) < 0.01f, "undo puts it back");
    { Rc r = { LW - RIGHTW + 20, TOP + 60, 0, 0 }; click(r.x + 40, r.y); check(g_pop.open, "the sound list opens"); shot("05_sounds"); int before = P.c[selC].inst; click(LW - RIGHTW - 200, TOP + 150); check(!g_pop.open && (selC < 0 || P.c[selC].inst != before), "and picks a sound"); undo(); }
    int cnt = (int)P.c.size(); at(60, TOP + 22 + 19 + 8); press(); at(300, 100); shot("06_dragging_in"); release(); check((int)P.c.size() == cnt + 1 && selC == cnt && P.c[cnt].inst == 0, "dragging an instrument in makes a circle"); delCircle(); check(!P.c[cnt].used, "delete");
    selC = 6; tab = 1; tick(); click(82 + 37 + 26 * 3 + 10, LH - BOT + 40); check(P.seq[cur].pat[6] == 3, "pattern buttons"); undo();
    { size_t t = P.track.size(); float bx = 86; for (const Block& b : P.track) bx += blockW(b) + 3; click(bx + 20, LH - BOT + 75); check(P.track.size() == t + 1 && P.track.back().seq == cur, "add to the track"); at(100, LH - BOT + 75); in.wheel = 1; tick(); check(P.track[0].rep == 2, "the wheel adds repeats"); at(100, LH - BOT + 75); press(); at(86 + blockW(P.track[0]) + 3 + blockW(P.track[1]) - 6.0f, LH - BOT + 75); release(); check(P.track[1].seq == 0 && P.track[1].rep == 2, "blocks can be dragged"); }
    { selC = 0; tab = 1; selS = -1; tick(); float bx = LW - RIGHTW + 40, by = TOP + 80; click(bx, by); check(P.c[0].poly && pattern(0).s[0].note[0] == 60, "a kick can be chromatic"); shot("13_chromatic_kick"); click(bx + 120, by); check(!P.c[0].poly && pattern(0).s[0].tune == 0, "and one-shot again"); undo(); undo(); selC = 5; tab = 1; tick(); click(bx + 120, by); check(!P.c[5].poly && pattern(5).s[0].tune == 0 && pattern(5).s[2].tune == 3, "a synth can be one-shot and keeps its tune"); undo(); check(P.c[5].poly && pattern(5).s[0].n == 3, "undo brings the chords back"); }
    selC = 2; tab = 1; g_edit.id = 0; click(LW - RIGHTW + 40, TOP + 40); in.chars = "\b\b\bTick"; tick(); in.keys.push_back(VK_RETURN); tick(); check(!strcmp(P.c[2].name, "Tick"), "renaming");
    setFx(P.c[2].fx[0], FX_CRUSH); setFx(P.c[2].fx[1], FX_DELAY); setFx(P.c[2].fx[2], FX_TAPE); setFx(P.c[2].fx[3], FX_LP); shot("07_full_rack"); selC = 5; tab = 1; for (int i = 0; i < 4; i++) setFx(P.c[5].fx[i], FX_PHASER); shot("08_tallest_panel");
    { std::string f = "test_results\\roundtrip.ggt", f2 = "test_results\\roundtrip2.ggt"; Project q; bool ok = saveProject(P, f.c_str()) && loadProject(q, f.c_str()) && saveProject(q, f2.c_str()); std::string s[2]; for (int i = 0; i < 2; i++) { FILE* z = fopen(i ? f2.c_str() : f.c_str(), "rb"); int c; if (z) { while ((c = fgetc(z)) != EOF) s[i] += (char)c; fclose(z); } } check(ok && s[0].size() > 500 && s[0] == s[1], "save, load, save again gives the same file"); }
    newSong(); tick(); shot("09_empty"); undo(); g_refit = true; TW = 1150; TH = 720; shot("10_smallest"); TW = 2560; TH = 1440; g_refit = true; shot("11_big"); TW = 1920; TH = 1080; g_refit = true; shot("12_1080p"); testSound();
    testBlocks(); testLive();
    fprintf(tlog, "\n%s (%d failed)\n", tfails ? "SELFTEST FAILED" : "SELFTEST PASSED", tfails); fclose(tlog); return tfails ? 1 : 0;
}
