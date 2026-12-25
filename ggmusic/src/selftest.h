// selftest.h - "ggmusic.exe --selftest" (build.bat runs it when obj\autotest exists): drives the real interface with made-up
// input, silently and with the window hidden, writes screenshots to test_results\ and measures every instrument and paint.
#pragma once
#include <thread>

static FILE* tlog; static int tfails;
static void check(bool ok, const char* what) { fprintf(tlog, "%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) tfails++; }

// a small PNG writer: "up" filter, then fixed-Huffman deflate that only knows runs of one byte
static void writePng(const char* path, const std::vector<u8>& rgb, u32 w, u32 h) {
    std::vector<u8> raw; for (u32 y = 0; y < h; y++) { raw.push_back(2); for (u32 x = 0; x < w * 3; x++) raw.push_back((u8)(rgb[y * w * 3 + x] - (y ? rgb[(y - 1) * w * 3 + x] : 0))); }
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); u32 bits = 0; int nb = 0;
    auto put = [&](u32 v, int n) { for (int i = 0; i < n; i++) { bits |= (v >> i & 1) << nb; if (++nb == 8) { z.push_back((u8)bits); bits = 0; nb = 0; } } };
    auto huff = [&](u32 v, int n) { for (int i = n - 1; i >= 0; i--) put(v >> i & 1, 1); };
    auto sym = [&](int s) { if (s < 144) huff(48 + s, 8); else if (s < 256) huff(400 + s - 144, 9); else if (s < 280) huff(s - 256, 7); else huff(192 + s - 280, 8); };
    put(1, 1); put(1, 2);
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
static void shot(const char* name) { tick(); std::vector<u8> px; R.shot(g.v, g_push, (u32)TW, (u32)TH, px); char p[128]; snprintf(p, sizeof p, "test_results\\%s.png", name); writePng(p, px, (u32)TW, (u32)TH); }
static void at(float x, float y) { in.px = x; in.py = y; }
static void press(bool right = false) { if (right) in.rdown = in.rp = true; else in.ldown = in.lp = true; tick(); }
static void release() { bool r = in.rdown; in.ldown = in.rdown = false; if (r) in.rr = true; else in.lr = true; tick(); }
static void click(float x, float y) { at(x, y); tick(); press(); release(); }
static void cellAt(int c, int r) { at(cellX(c) * g.s, cellY(r) * g.s); }
static void stroke(int c0, int r0, int c1, int r1, bool right = false) { cellAt(c0, r0); tick(); press(right); for (int k = 1; k <= 10; k++) { cellAt(c0 + (c1 - c0) * k / 10, r0 + (r1 - r0) * k / 10); tick(); } release(); }
static int painted(int m) { int n = 0; for (int c = 0; c < COLS; c++) for (int r = 0; r < ROWS; r++) n += S.cell[m][c][r] != 0; return n; }
static void tool(int t) { click(2.0f + t % 5 * 25 + 12, MENUH + 4 + t / 5 * 25 + 12); check(g_tool == t, "clicking a tool button picks it"); }

static void measure(const Song& s, float& peak, float& rms, bool& bad) {
    Engine* e = new Engine(); e->init(); e->song = s; e->start(); float b[1024]; double sum = 0; peak = 0; bad = false; int n = 0;
    for (int k = 0; k < 44100 * 6 / 512; k++) { e->render(b, 512); for (int i = 0; i < 1024; i++) { if (!(b[i] == b[i])) bad = true; peak = tmax(peak, fabsf(b[i])); sum += b[i] * b[i]; n++; } }
    rms = (float)sqrt(sum / n); delete e;
}

static void selftest() {
    tlog = fopen("test_results\\selftest.log", "wb"); if (!tlog) return;
    at(600, 300); tick(2); shot("01_start");
    g_vis = true; g_playing = true; g_head = 5.2f; g_bar = 1; shot("02_playing"); g_head = 0.3f; g_bar = 2; shot("03_playing_beat");
    g_show = true; g_head = 4.3f; tick(3); shot("04_show"); g_head = 8.2f; tick(4); shot("05_show_later"); g_show = false; g_playing = g_vis = false;

    memset(S.cell[0], 0, sizeof S.cell[0]); g_colr[0] = I_KEYS;
    tool(T_PENCIL); stroke(2, 10, 12, 10); check(painted(0) == 11, "a pencil line of 11 cells"); check(onset(S, 0, 2, 10) && !onset(S, 0, 3, 10), "a line of keys is one long note");
    stroke(4, 10, 6, 10, true); check(painted(0) == 8, "the right button rubs out"); doUndo(); check(painted(0) == 11, "undo"); doRedo(); check(painted(0) == 8, "redo");
    g_colr[0] = I_PAD; g_fx = FX_RAINBOW; tool(T_BRUSH); g_size = 5; stroke(18, 8, 30, 16);
    g_colr[0] = I_PLUCK; g_pat = 6; g_fx = FX_FIRE; stroke(34, 8, 46, 20); g_pat = 0;
    g_colr[0] = I_BELL; g_fx = FX_PLASMA; tool(T_LINE); stroke(34, 26, 60, 20);
    g_colr[0] = I_VOX; g_fx = FX_CANDY; tool(T_SPRAY); cellAt(8, 22); press(); tick(40); shot("06_tools"); release();
    g_colr[0] = I_KEYS; g_fx = FX_CHROME; tool(T_BALL); cellAt(4, 27); press(); release(); tick(50); shot("07_ball"); tick(300); check(grows.empty(), "the ball finishes");
    g_colr[0] = I_PLUCK; g_fx = FX_NONE; tool(T_TREE); cellAt(50, 2); press(); release(); tick(60); shot("08_tree"); tick(400); check(grows.empty(), "the tree finishes growing");
    g_colr[0] = I_BASS; g_fx = FX_DISCO; tool(T_SPOOK); cellAt(20, 24); press(); tick(90); shot("09_possessed"); release();
    tool(T_BOMB); cellAt(24, 12); press(); release(); tick(50); shot("10_bomb"); int before = painted(0); tick(38); shot("11_boom"); check(bombs.empty() && painted(0) < before, "the bomb blows paint about"); tick(60);
    tool(T_DRAIN); cellAt(40, 14); press(); tick(60); shot("12_drain"); release();
    tool(T_STAMP); click(20, MENUH + 86 + 20); check(g_stamp == 0, "beat stamp"); cellAt(3, 12); tick(); shot("13_stamp"); before = painted(0); press(); release(); check(painted(0) != before, "stamping paints");
    tool(T_SELECT); stroke(16, 5, 30, 18); check(Z.on, "a selection"); before = painted(0); stroke(20, 10, 24, 12); check(Z.on && Z.x0 == 20, "the selection moved"); shot("14_select"); (void)before;
    tool(T_HAND); u8 was = S.cell[0][20][12]; stroke(10, 10, 15, 10); check(S.cell[0][25][12] == was, "the hand slides the page");
    tool(T_FILL); memset(S.cell[0], 0, sizeof S.cell[0]); g_pat = 8; g_colr[0] = I_KEYS; g_fx = 0; cellAt(5, 5); press(); release(); check(painted(0) == 16 * 15, "filling with stabs"); shot("15_fill"); g_pat = 0;
    click(LW - RIGHTW + 5 + 26 + 12, MENUH + 4 + 11 + 220 + 11 + 12); check(S.moment == 1 && painted(1) == 240, "page 2 starts as a copy");
    for (int p = 0; p < 6 + 28 * 2; p++) for (int k = 0; k < 12; k++) for (int b = 0; b < 4; b++) { S.path = tmin(p, 6); S.key = k; if (p >= 6) { S.mineScale = (p - 6) % 4; S.mine[b] = (p - 6) / 4 % 7; S.mineSev = (p - 6) / 28; } for (int r = 1; r < ROWS; r++) if (noteFor(S, I_KEYS, b, r) <= noteFor(S, I_KEYS, b, r - 1) || noteFor(S, I_BASS, b, r) <= noteFor(S, I_BASS, b, r - 1)) { check(false, "higher rows are higher notes"); fprintf(tlog, "      path %d key %d bar %d row %d\n", p, k, b, r); } }
    // the record press, and other window sizes
    defaultSong(); g_pressedAt = -100; g_show = true; g_bouncing = true; memset(&g_job, 0, sizeof g_job); g_job.progress = 0.55f; g_job.head = 1.1f; g_job.bar = 2; g_job.playing = 1; g_job.ff = 6; tick(3); shot("16_pressing"); g_bouncing = false; g_show = false;
    TW = 1920; TH = 1080; at(900, 500); shot("17_1080p"); TW = 1084; TH = 681; shot("18_smallest"); TW = 2560; TH = 1440; shot("19_1440p"); TW = 1280; TH = 720;
    // sound: every colour with every shader paint, and six dreamed pages, a few at a time on threads of their own
    struct Job { Song s; char name[40]; float pk, rm, lo; bool bad; }; std::vector<Job> jobs;
    for (int i = 0; i < I_COUNT; i++) for (int f = 0; f < FX_COUNT; f++) { blankSong(); for (int c = 0; c < COLS; c += 4) for (int k = 0; k < 3; k++) S.cell[0][c + k][HOMEROW[i]] = mkCell(i, f); Job j; j.s = S; j.lo = 0.006f; snprintf(j.name, 40, "%s, %s", NAMES[i], FXNAME[f]); jobs.push_back(j); }
    for (int k = 0; k < 6; k++) { blankSong(); S.path = k; dream(0); Job j; j.s = S; j.lo = 0.03f; snprintf(j.name, 40, "dream %d", k); jobs.push_back(j); }
    int nth = (int)clampf((float)std::thread::hardware_concurrency() / 2, 1, 6); std::vector<std::thread> th;
    for (int t = 0; t < nth; t++) th.emplace_back([&, t] { for (size_t i = t; i < jobs.size(); i += nth) measure(jobs[i].s, jobs[i].pk, jobs[i].rm, jobs[i].bad); });
    for (std::thread& t : th) t.join();
    for (const Job& j : jobs) { fprintf(tlog, "%-18s peak %.3f rms %.3f\n", j.name, j.pk, j.rm); if (j.bad || j.rm < j.lo || j.rm > 0.45f) check(false, "that sounds wrong"); }
    blankSong(); memset(S.cell[0], mkCell(I_PAD, FX_RAINBOW), sizeof S.cell[0]); float pk, rm; bool bad; LARGE_INTEGER q0, q1, fq; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&q0); measure(S, pk, rm, bad); QueryPerformanceCounter(&q1);
    double sec = (double)(q1.QuadPart - q0.QuadPart) / fq.QuadPart; fprintf(tlog, "solid wall of paint: peak %.3f rms %.3f, 6 s rendered in %.2f s\n", pk, rm, sec); check(!bad && sec < 3, "a solid wall of paint keeps up");
    // a real WAV: two chained pages, read back from disk
    { blankSong(); dream(0); dream(2); S.chain = 1; check(bounceWav(S, "test_results\\bounce.wav"), "the WAV gets written"); std::vector<short> w(1 << 23); FILE* f = fopen("test_results\\bounce.wav", "rb"); size_t n = f ? fread(w.data(), 2, w.size(), f) : 0; if (f) fclose(f);
      double half[2] = { 0, 0 }; for (size_t i = 22; i < n; i++) half[i * 2 / (n + 1)] += (double)w[i] * w[i]; double want = 8 * 16 * 60.0 / S.bpm / 4, got = n / 2 / 44100.0; fprintf(tlog, "WAV: %.1f s of file for %.1f s of music, rms %.0f then %.0f\n", got, want, sqrt(half[0] / (n / 2 + 1)), sqrt(half[1] / (n / 2 + 1)));
      check(got > want && got < want + 6 && half[0] > 0 && sqrt(half[1] / (n / 2 + 1)) > 500, "it is the right length and both pages sound"); }
    // undo stops a growing tree
    blankSong(); g_pat = 0; tool(T_TREE); cellAt(20, 2); press(); release(); tick(20); doUndo(); tick(200); check(painted(0) == 0, "undo takes back a tree that is still growing");
    // an old ring song
    OldS3 o; memset(&o, 0, sizeof o); o.magic = 0x334D4747u; o.ntr = 2; o.bpm = 100; o.tr[0].inst = I_KICK; o.tr[0].on[0][0] = 1; o.tr[0].vol = 1; o.tr[1].inst = I_KEYS; o.tr[1].on[0][4] = 1; o.tr[1].val[0][4] = 2; o.tr[1].vol = 1;
    std::vector<u8> d((u8*)&o, (u8*)&o + sizeof o); check(fromRings(d) && songOk(S) && S.cell[0][0][1] && S.cell[0][52][16], "a song from the ring days loads");
    // your own mood: made by right-clicking a chord, then its scale and sevenths
    blankSong(); S.path = 1; at(CVX + 20 * CELL, CVY - 10); tick(); press(true); release();
    check(S.path == 6 && S.mine[0] == 0 && S.mine[1] == 6 && S.mine[2] == 3 && S.mineSev, "right-clicking a chord makes the mood your own");
    click(95, MENUH + 86 + 80 + 44 + 11 + 63 + 10); check(S.mineScale == 1, "the scale of your own mood"); doUndo(); doUndo(); check(S.path == 1, "undo gives the old mood back");
    S.path = 6; g_rng = 99; dream(0); shot("20_mine"); TW = 1100; TH = 680; shot("21_mine_smallest"); TW = 1280; TH = 720; tick();
    // song codes
    dream(2); S.mute[I_HAT] = 1; S.loose = 0.4f; S.chain = 1; S.moment = 2; Song back; std::string code = songCode(S); fprintf(tlog, "song code for two dreamed pages: %d letters\n", (int)code.size());
    check(parseCode(("look at this " + code + " !").c_str(), back) && !memcmp(back.cell, S.cell, sizeof S.cell) && back.path == 6 && back.mute[I_HAT] && back.chain && back.moment == 2 && fabsf(back.loose - 0.4f) < 0.003f, "a song code brings the song back");
    { std::string c = code; c[60] = c[60] == 'A' ? 'B' : 'A'; check(!parseCode(c.c_str(), back), "a mistyped code is refused"); check(!parseCode(code.substr(0, code.size() / 2).c_str(), back), "half a code is refused"); check(!parseCode("GGM2:", back), "an empty code is refused"); }
    // saves: this version's, and the one from before there was a mood of your own
    { Song was = S; check(writeSong("test_results\\test.sav"), "the song saves"); blankSong(); check(readSong("test_results\\test.sav") && !memcmp(&S, &was, sizeof S), "and loads back the same");
      Song v4 = was; v4.magic = SONG_MAGIC4; v4.path = 3; FILE* f = fopen("test_results\\test4.sav", "wb"); if (f) { fwrite(&v4, offsetof(Song, mine), 1, f); fclose(f); }
      blankSong(); check(readSong("test_results\\test4.sav") && S.path == 3 && S.magic == SONG_MAGIC && !memcmp(S.cell, was.cell, sizeof S.cell) && S.mine[1] == 5, "a song from the version before loads"); }
    // painting on one page while the chain plays another, and a bomb that stays on the page it was lit on
    blankSong(); dream(0); dream(1); S.chain = 1; g_vis = g_playing = true; g_head = 4; g_bar = 1; g_pm = 0; S.moment = 0; tick();
    click(LW - RIGHTW + 5 + 26 + 12, MENUH + 4 + 11 + 220 + 11 + 12); check(S.moment == 1 && g_pin && g_pm == 0, "turning the page while the chain plays"); at(600, 200); shot("22_chain_edit");
    tool(T_BOMB); cellAt(24, 14); press(); release(); Song lit = S; click(LW - RIGHTW + 5 + 12, MENUH + 4 + 11 + 220 + 11 + 12); check(S.moment == 0 && !g_pin, "back to following the chain");
    tick(100); check(bombs.empty() && !memcmp(S.cell[0], lit.cell[0], sizeof S.cell[0]) && memcmp(S.cell[1], lit.cell[1], sizeof S.cell[1]), "a bomb goes off on its own page"); g_vis = g_playing = false; tick();
    // the MIDI file beside the WAV: a header, then as many whole tracks as it says
    { std::vector<u8> d(1 << 20); FILE* f = fopen("test_results\\bounce.mid", "rb"); size_t n = f ? fread(d.data(), 1, d.size(), f) : 0; if (f) fclose(f); size_t at_ = 14; int trk = 0;
      while (at_ + 8 <= n && !memcmp(&d[at_], "MTrk", 4)) { at_ += 8 + (d[at_ + 4] << 24 | d[at_ + 5] << 16 | d[at_ + 6] << 8 | d[at_ + 7]); trk++; }
      fprintf(tlog, "MIDI: %d bytes, %d tracks\n", (int)n, trk); check(n > 14 && !memcmp(&d[0], "MThd", 4) && at_ == n && trk == d[11] && trk > 3, "a MIDI file goes with the WAV"); }
    fprintf(tlog, "%s: %d failed\n", tfails ? "SELFTEST FAILED" : "SELFTEST OK", tfails); fclose(tlog);
}
