// ggmusic - a paint program where the picture is the song. Left to right is time, bottom to top is low to high, the colour is
// the instrument, the pattern is the rhythm and the shader paint is the effect. Raw Win32 + Vulkan + WASAPI.
#include "base.h"
#include "render.h"
#include "synth.h"
#include "font_tubeway.h"
#include "icons.h"
#include <windowsx.h>

static Renderer R;
static Audio A;
static HWND g_hwnd;
static bool g_quit, g_test;
static char g_dir[MAX_PATH];
static double g_time;
static bool g_songReady;
static void saveSong();

void fatal(const char* fmt, ...) {
    char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    if (g_test) { FILE* f = fopen("test_results\\fatal.txt", "wb"); if (f) { fputs(b, f); fclose(f); } ExitProcess(1); }
    if (g_songReady) saveSong(); // whatever went wrong, keep the song
    MessageBoxA(0, b, "ggmusic", MB_ICONERROR); ExitProcess(1);
}

// ------------------------------------------------------------------ input
static struct Input { float px, py; bool ldown, rdown, lp, lr, rp, rr; float wheel; std::vector<int> keys; } in;
static bool keyDown(int vk) { return !g_test && (GetKeyState(vk) & 0x8000) != 0; }

// ------------------------------------------------------------------ drawing. Interface pixels, scaled up by a whole number.
struct Gfx {
    std::vector<QV> v; float s, ox, oy;
    float X(float x) const { return ox + x * s; }
    float Y(float y) const { return oy + y * s; }
    void raw(float cx, float cy, float ux, float uy, float hx, float hy, float ex, Col top, Col bot, Col c2, float t, float p1, float p2, float p3) {
        float qx = -uy, qy = ux, HX = hx + ex, HY = hy + ex, ku = hx > 0 ? HX / hx : 1, kv = hy > 0 ? HY / hy : 1;
        QV q[4]; int k = 0;
        for (int sy = -1; sy <= 1; sy += 2) for (int sx = -1; sx <= 1; sx += 2) {
            QV& o = q[k++]; o.x = cx + ux * HX * sx + qx * HY * sy; o.y = cy + uy * HX * sx + qy * HY * sy; o.u = sx * ku; o.v = sy * kv;
            Col c = sy < 0 ? top : bot; o.r = c.r; o.g = c.g; o.b = c.b; o.a = c.a; o.r2 = c2.r; o.g2 = c2.g; o.b2 = c2.b; o.a2 = c2.a; o.t = t; o.p1 = p1; o.p2 = p2; o.p3 = p3;
        }
        v.push_back(q[0]); v.push_back(q[1]); v.push_back(q[2]); v.push_back(q[2]); v.push_back(q[1]); v.push_back(q[3]);
    }
    float ex() const { return 7 * s; }
    void flat(float x, float y, float w, float h, Col top, Col bot) { raw(X(x + w / 2), Y(y + h / 2), 1, 0, w * s / 2, h * s / 2, 0, top, bot, C(0, 0, 0, 0), 0, 0, 0, 0); }
    void rect(float x, float y, float w, float h, Col c) { if (w > 0 && h > 0) flat(x, y, w, h, c, c); }
    void frame(float x, float y, float w, float h, Col c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c); }
    void paint(float x, float y, float w, float h, Col c, int fx) { if (!fx) rect(x, y, w, h, c); else raw(X(x + w / 2), Y(y + h / 2), 1, 0, w * s / 2, h * s / 2, 0, c, c, C(0, 0, 0, 0), 11, (float)fx, 0, 0); }
    // the classic bevels
    void up(float x, float y, float w, float h) {
        rect(x, y, w, h, C(0, 0, 0)); rect(x, y, w - 1, h - 1, C(1, 1, 1)); rect(x + 1, y + 1, w - 2, h - 2, C(0.5f, 0.5f, 0.5f)); rect(x + 1, y + 1, w - 3, h - 3, C(0.75f, 0.75f, 0.75f));
    }
    void down(float x, float y, float w, float h) {
        rect(x - 1, y - 1, w + 2, h + 2, C(1, 1, 1)); rect(x - 1, y - 1, w + 1, h + 1, C(0.5f, 0.5f, 0.5f)); rect(x, y, w, h, C(0.75f, 0.75f, 0.75f));
    }
    void orb(float cx, float cy, float r, Col c, float emis = 0, Col g = C(0, 0, 0, 0), int paint = 0) { raw(X(cx), Y(cy), 1, 0, r * s, r * s, ex(), c, c, g, 2, emis, (float)paint, 0); }
    void ellipse(float cx, float cy, float rx, float ry, float rot, Col c, float emis = 0, Col g = C(0, 0, 0, 0), int paint = 0) {
        raw(X(cx), Y(cy), cosf(rot), sinf(rot), rx * s, ry * s, ex(), c, c, g, 2, emis, (float)paint, 0);
    }
    void tube(float x0, float y0, float x1, float y1, float r, Col c) {
        float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy), ux = 1, uy = 0; if (L > 1e-4f) { ux = dx / L; uy = dy / L; }
        float hx = (L / 2 + r) * s, hy = r * s; raw(X((x0 + x1) / 2), Y((y0 + y1) / 2), ux, uy, hx, hy, ex(), c, c, C(0, 0, 0, 0), 8, r * s, hx, hy);
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { tube(x0, y0, x1, y1, w, c); }
    void arc(float cx, float cy, float r, float a0, float a1, float w, Col c) {
        int n = 8; float px = cx + cosf(a0) * r, py = cy + sinf(a0) * r;
        for (int i = 1; i <= n; i++) { float a = a0 + (a1 - a0) * i / n, x = cx + cosf(a) * r, y = cy + sinf(a) * r; line(px, py, x, y, w, c); px = x; py = y; }
    }
    // a googly eye: the pupil looks toward (lx, ly) in -1..1; blink squashes it shut
    void eye(float cx, float cy, float r, float lx, float ly, float blink) {
        if (blink > 0.5f) { line(cx - r * 0.8f, cy, cx + r * 0.8f, cy, r * 0.18f, C(0.02f, 0.02f, 0.05f)); return; }
        orb(cx, cy, r + 1.2f, C(0, 0, 0)); orb(cx, cy, r, C(1, 1, 1), 1, C(1, 1, 1));
        orb(cx + clampf(lx, -1, 1) * r * 0.42f, cy + clampf(ly, -1, 1) * r * 0.42f, r * 0.55f, C(0, 0, 0));
    }
    void glow(float cx, float cy, float r, Col c) { raw(X(cx), Y(cy), 1, 0, r * s, r * s, 0, c, c, C(0, 0, 0, 0), 4, 0, 0, 0); }
    void groove(float cx, float cy, float ro, float ri, Col c, Col) { raw(X(cx), Y(cy), 1, 0, ro * s, ro * s, ex(), c, c, C(0, 0, 0, 0), 3, ri / ro, 0, 0); }
    static int textW(const char* t, int k) { int w = 0; for (; *t; t++) { const TubeInfo& G = tubeGlyph(*t); w += G.rows ? G.x1 - G.x0 + 2 : 4; } return w ? (w - 1) * k : 0; }
    void text(float x, float y, int k, const char* t, Col c, int align = 0) {
        if (align) x -= align == 1 ? (float)(textW(t, k) / 2) : (float)textW(t, k);
        for (; *t; t++) {
            const TubeInfo& G = tubeGlyph(*t); if (!G.rows) { x += 4 * k; continue; }
            for (int gy = 0; gy < 7; gy++) for (int gx = G.x0; gx <= G.x1; gx++) {
                if (G.rows[gy][gx] != '#') continue; int e = gx; while (e < G.x1 && G.rows[gy][e + 1] == '#') e++;
                rect(x + (gx - G.x0) * k, y + (gy + G.drop) * k, (float)((e - gx + 1) * k), (float)k, c); gx = e;
            }
            x += (G.x1 - G.x0 + 2) * k;
        }
    }
    void icon(float x, float y, int id, int k = 1, bool gray = false) {
        const u32* p = iconPixels(id);
        for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++) {
            u32 q = p[r * 16 + c]; if (!q) continue; int e = c; while (e < 15 && p[r * 16 + e + 1] == q) e++;
            rect(x + c * k, y + r * k, (float)((e - c + 1) * k), (float)k, gray ? C(0.5f, 0.5f, 0.5f) : C((q >> 16 & 255) / 255.0f, (q >> 8 & 255) / 255.0f, (q & 255) / 255.0f)); c = e;
        }
    }
};
static Gfx g;
static float MX, MY, LW, LH;
static int CELL = 16; static float CVX, CVY;
static float cellX(int c) { return CVX + (c + 0.5f) * CELL; }
static float cellY(int r) { return CVY + (ROWS - 0.5f - r) * CELL; }

// ------------------------------------------------------------------ the song
static Song S;
static std::vector<Song> undoS, redoS;
static double lastSoft;
static void snap() { undoS.push_back(S); if (undoS.size() > 300) undoS.erase(undoS.begin()); redoS.clear(); }
static void snapSoft() { if (g_time - lastSoft > 0.7) snap(); lastSoft = g_time; }
static bool stopGrowing;
// g_pm: the page being heard. With CHAIN playing it can differ from the one on screen, once you turn to another to paint on it.
static bool g_playing, g_vis, g_rec; static float g_head, g_level, g_col; static int g_bar, g_pm; static bool g_pin;
static void syncMoment() { if (S.chain && g_vis) g_pin = S.moment != g_pm; else { g_pin = false; A.setMoment(S.moment); } }
static void doUndo() { if (undoS.empty()) return; stopGrowing = true; redoS.push_back(S); S = undoS.back(); undoS.pop_back(); syncMoment(); }
static void doRedo() { if (redoS.empty()) return; undoS.push_back(S); S = redoS.back(); redoS.pop_back(); syncMoment(); }

static u32 g_rng = 0x2545F491u;
static float rf() { return rnd01(g_rng); }
static int ri(int n) { return rndi(g_rng, n); }

// little musical ideas, used by the stamps and by Dream. put(step, row, length) paints on a 16-step bar.
struct Dot { int c, r; u8 v; };
typedef std::vector<Dot> Dots;
static void beatDots(Dots& d) {
    static const int P[6][5] = { { 0, 4, 8, 12, -1 }, { 0, 6, 8, 10, -1 }, { 0, 3, 8, 11, -1 }, { 0, 8, 10, -1, -1 }, { 0, 7, 8, 14, -1 }, { 0, 3, 6, 10, 12 } };
    auto put = [&](int c, int inst, int up) { Dot q = { c, HOMEROW[inst] + up, mkCell(inst, 0) }; d.push_back(q); };
    int k = ri(6), h = ri(3); for (int i = 0; i < 5 && P[k][i] >= 0; i++) put(P[k][i], I_KICK, 0);
    put(4, I_CLAP, 0); put(12, I_CLAP, 0); if (rf() < 0.35f) put(15, I_CLAP, 2);
    for (int s = 0; s < 16; s++) { if (h == 0 ? s % 4 == 2 : h == 1 ? s % 2 == 0 : (s % 4 == 2 || rf() < 0.3f)) put(s, I_HAT, s % 8 == 6 ? 1 : 0); }
    if (rf() < 0.6f) for (int s = 1; s < 16; s += 2) put(s, I_SHAKER, 0);
}
static void bassDots(Dots& d, u8 v, int base) {
    int s = 0; while (s < 16) {
        int len = 1 + ri(3), r = rf() < 0.6f || s == 0 ? 0 : rf() < 0.6f ? 3 : 5; if (s + len > 16) len = 16 - s;
        for (int k = 0; k < len; k++) { Dot q = { s + k, base + r, v }; d.push_back(q); }
        s += len + 1 + ri(3);
    }
}
static void chordDots(Dots& d, u8 v, int base) { for (int k = 0; k < 3; k++) for (int s = 0; s < 15; s++) { if (rf() < 0.0f) continue; Dot q = { s, base + k * 2, v }; d.push_back(q); } }
static void arpDots(Dots& d, u8 v, int base) { int top = 3 + ri(3), off = ri(3), every = rf() < 0.7f ? 2 : 1; for (int s = 0; s < 16; s += every) { int p = (s / every + off) % (top * 2); Dot q = { s, base + (p < top ? p : top * 2 - p), v }; d.push_back(q); } }
static void tuneDots(Dots& d, u8 v, int base) {
    int r = 1 + ri(4); for (int s = 0; s < 15;) { int len = 1 + ri(2) * 2; if (s + len > 15) len = 15 - s; for (int k = 0; k < len; k++) { Dot q = { s + k, base + r, v }; d.push_back(q); } r = (int)clampf((float)(r + ri(5) - 2), 0, 6); s += len + 1 + (rf() < 0.3f ? 2 : 0); }
}
static void picDots(Dots& d, u8 v, int which) {
    static const char* PIC[3][9] = { { ".##.##.", "#######", "#######", "#######", ".#####.", "..###..", "...#...", 0, 0 },
                                     { "..#####..", ".#.....#.", "#..#.#..#", "#..#.#..#", "#.......#", "#.#...#.#", "#..###..#", ".#.....#.", "..#####.." },
                                     { "....#....", "....#....", "...###...", "#########", ".#######.", "..#####..", "..#####..", ".##...##.", ".#.....#." } };
    int h = 0; while (h < 9 && PIC[which][h]) h++;
    for (int y = 0; y < h; y++) for (int x = 0; PIC[which][y][x]; x++) if (PIC[which][y][x] == '#') { Dot q = { x, h - 1 - y, v }; d.push_back(q); }
}
static void lay(int m, const Dots& d, int c0, int r0) { for (const Dot& q : d) { int c = q.c + c0, r = q.r + r0; if (c >= 0 && c < COLS && r >= 0 && r < ROWS) S.cell[m][c][r] = q.v; } }

// a whole page out of nowhere: a beat, a bass line, a bed of chords and something on top, each repeated with small changes
static void dream(int m) {
    memset(S.cell[m], 0, sizeof S.cell[m]);
    Dots beat, beat2, bass, ch, arp, tune, tune2; beatDots(beat); u32 keep = g_rng; beatDots(beat2); (void)keep;
    auto fx = [&](float p) { return rf() < p ? 1 + ri(FX_COUNT - 1) : 0; };
    int bedI = rf() < 0.6f ? I_PAD : I_VOX, arpI = rf() < 0.5f ? I_PLUCK : I_KEYS;
    bassDots(bass, mkCell(I_BASS, fx(0.2f)), 5); chordDots(ch, mkCell(bedI, fx(0.2f)), HOMEROW[I_PAD] + ri(2)); arpDots(arp, mkCell(arpI, fx(0.4f)), 17); tuneDots(tune, mkCell(I_BELL, fx(0.4f)), 21); tuneDots(tune2, mkCell(I_BELL, fx(0.4f)), 21);
    for (int b = 0; b < 4; b++) { lay(m, ch, b * 16, 0); lay(m, b == 3 ? beat2 : beat, b * 16, 0); lay(m, bass, b * 16, 0); if (b != 0 || rf() < 0.5f) lay(m, arp, b * 16, 0); lay(m, b & 1 ? tune2 : tune, b * 16, 0); }
}
static void mineDefaults(Song& t) { static const int M0[4] = { 0, 5, 3, 4 }; for (int k = 0; k < 4; k++) t.mine[k] = M0[k]; t.mineScale = 0; t.mineSev = 0; }
static void blankSong() {
    memset(&S, 0, sizeof S); S.magic = SONG_MAGIC; S.bpm = 92; S.key = 9; S.path = 2; S.swing = 0.2f; S.warm = 0.75f; S.space = 0.45f; S.master = 0.8f; S.dust = 0.08f;
    for (int i = 0; i < I_COUNT; i++) { S.vol[i] = 0.8f; S.tone[i] = 0.5f; }
    mineDefaults(S);
}
static void defaultSong() { blankSong(); g_rng = 7777; dream(0); g_rng = (u32)GetTickCount() | 1; }
static void savePath(char* out, const char* name) { snprintf(out, MAX_PATH, "%s\\%s", g_dir, name); }
// written to a temporary file first and then swapped in, so a crash halfway through never leaves a broken save
static bool writeSong(const char* p) {
    char t[MAX_PATH + 8]; snprintf(t, sizeof t, "%s.tmp", p); FILE* f = fopen(t, "wb"); if (!f) return false;
    size_t ok = fwrite(&S, sizeof S, 1, f); if (fclose(f) != 0) ok = 0;
    return ok == 1 && MoveFileExA(t, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
static Song g_saved; static double g_saveAt = -1;
static void saveSong() { if (g_test) return; char p[MAX_PATH]; savePath(p, "ggmusic.sav"); if (writeSong(p)) memcpy(&g_saved, &S, sizeof S); g_saveAt = -1; }
// a couple of seconds after anything changes, so a crash or a power cut costs almost nothing
static void autosave() { if (memcmp(&S, &g_saved, sizeof S) == 0) g_saveAt = -1; else if (g_saveAt < 0) g_saveAt = g_time + 2; else if (g_time > g_saveAt) saveSong(); }

// ---- songs from when ggmusic was rings with beads on them: three save formats, all brought to the last one, then painted
struct OldT1 { int inst, muted; float vol, tone; u8 on[16], val[16]; int lastVal; };
struct OldS1 { u32 magic; int ntr; OldT1 tr[6]; int bpm, key, path; float swing, warm, space, master; };
struct OldT2 { int inst, muted; float vol, tone, loose; u8 on[4][16], val[4][16]; int lastVal; };
struct OldS2 { u32 magic; int ntr; OldT2 tr[6]; int bpm, key, path; float swing, warm, space, master, dust; int moment, chain; };
struct OldT3 { int inst, muted; float vol, tone, loose; u8 on[4][16], val[4][16]; int lastVal, paint; };
struct OldS3 { u32 magic; int ntr; OldT3 tr[6]; int bpm, key, path; float swing, warm, space, master, dust; int moment, chain; };
static bool fromRings(const std::vector<u8>& d) {
    OldS3 o; memset(&o, 0, sizeof o); u32 mg; memcpy(&mg, d.data(), 4);
    if (d.size() == sizeof(OldS3) && mg == 0x334D4747u) memcpy(&o, d.data(), sizeof o);
    else if (d.size() == sizeof(OldS2) && mg == 0x324D4747u) {
        OldS2 q; memcpy(&q, d.data(), sizeof q); o.ntr = q.ntr; memcpy(&o.bpm, &q.bpm, sizeof(OldS2) - offsetof(OldS2, bpm));
        for (int i = 0; i < 6; i++) memcpy(&o.tr[i], &q.tr[i], sizeof(OldT2));
    } else if (d.size() == sizeof(OldS1) && mg == 0x314D4747u) {
        OldS1 q; memcpy(&q, d.data(), sizeof q); o.ntr = q.ntr; o.bpm = q.bpm; o.key = q.key; o.path = q.path; o.swing = q.swing; o.warm = q.warm; o.space = q.space; o.master = q.master;
        for (int i = 0; i < 6; i++) { OldT3& t = o.tr[i]; const OldT1& u = q.tr[i]; t.inst = u.inst; t.muted = u.muted; t.vol = u.vol; t.tone = u.tone; memcpy(t.on[0], u.on, 16); memcpy(t.val[0], u.val, 16); }
    } else return false;
    if (o.ntr < 0 || o.ntr > 6) return false;
    blankSong(); S.bpm = o.bpm; S.key = o.key; S.path = o.path; S.swing = o.swing; S.warm = o.warm; S.space = o.space; S.master = o.master; S.dust = o.dust; S.moment = o.moment; S.chain = o.chain;
    for (int i = 0; i < o.ntr; i++) {
        const OldT3& t = o.tr[i]; if (t.inst < 0 || t.inst >= I_COUNT) return false; int inst = t.inst; u8 v = mkCell(inst, t.paint & 7);
        S.mute[inst] = t.muted != 0; S.vol[inst] = t.vol; S.tone[inst] = t.tone; S.loose = tmax(S.loose, t.loose);
        for (int m = 0; m < 4; m++) for (int s = 0; s < 16; s++) {
            if (!t.on[m][s]) continue; int len = 1, chord = inst == I_PAD || inst == I_VOX;
            if (sustains(inst)) { int gap = 1; while (gap < 16 - s && !t.on[m][s + gap]) gap++; len = tmax(1, tmin(gap - 1, chord ? 16 : 3)); }
            for (int b = 0; b < 4; b++) for (int n = 0; n < (chord ? 3 : 1); n++) for (int k = 0; k < len; k++) {
                int r = HOMEROW[inst] + (isDrum(inst) ? 0 : t.val[m][s]) + n * 2; if (r < ROWS) S.cell[m][b * 16 + s + k][r] = v;
            }
        }
    }
    return true;
}
static bool songOk(const Song& t) {
    if (t.magic != SONG_MAGIC || t.path < 0 || t.path >= NPATH || t.key < 0 || t.key > 11 || t.bpm < 40 || t.bpm > 220 || t.moment < 0 || t.moment >= MOMENTS) return false;
    for (int m = 0; m < MOMENTS; m++) for (int c = 0; c < COLS; c++) for (int r = 0; r < ROWS; r++) if (cellInst(t.cell[m][c][r]) >= I_COUNT) return false;
    for (int k = 0; k < 4; k++) if (t.mine[k] < 0 || t.mine[k] > 6) return false;
    return t.mineScale >= 0 && t.mineScale < 4;
}
static bool readSong(const char* p) {
    FILE* f = fopen(p, "rb"); if (!f) return false;
    std::vector<u8> d; u8 b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f);
    if (d.size() < 4) return false;
    u32 mg; memcpy(&mg, d.data(), 4);
    if (d.size() == sizeof(Song)) memcpy(&S, d.data(), sizeof S);
    else if (d.size() == offsetof(Song, mine) && mg == SONG_MAGIC4) { blankSong(); memcpy(&S, d.data(), d.size()); S.magic = SONG_MAGIC; }
    else if (!fromRings(d)) return false;
    return songOk(S);
}
static bool loadSong() { char p[MAX_PATH]; savePath(p, "ggmusic.sav"); return readSong(p); }

#include "code.h"

// ------------------------------------------------------------------ widgets
static int activeId;
static const char* hint;
static char msg[160]; static double msgUntil;
static void say(const char* m) { snprintf(msg, sizeof msg, "%s", m); msgUntil = g_time + 3.5; }

static const Col ICOL[I_COUNT] = { C(0.93f, 0.08f, 0.1f), C(1.0f, 0.35f, 0.7f), C(1.0f, 0.8f, 0.0f), C(0.08f, 0.1f, 0.75f), C(0.0f, 0.62f, 0.6f), C(0.25f, 0.7f, 1.0f),
                                   C(0.1f, 0.65f, 0.15f), C(1.0f, 0.5f, 0.05f), C(0.55f, 0.15f, 0.85f), C(0.55f, 0.32f, 0.12f) };
static const char* NAMES[I_COUNT] = { "Kick", "Clap", "Hat", "Bass", "Keys", "Bell", "Pad", "Pluck", "Vox", "Shaker" };
static const char* FXNAME[FX_COUNT] = { "None", "Rainbow", "Fire", "Plasma", "Sparkle", "Chrome", "Disco", "Candy" };
static const char* FXTIP[FX_COUNT] = { "No shader: the plain sound", "Rainbow: every note strums up into a chord", "Fire: burnt, distorted", "Plasma: wobbles about", "Sparkle: twinkles echo up above each note",
                                       "Chrome: rings like metal", "Disco: chopped to bits", "Candy: boings up into each note" };
static const int NPAT = 15;
static const char* PATTIP[NPAT] = { "No pattern: solid paint", "Every other step", "On the beat", "Off the beat", "Gallop: 3 + 3 + 2", "Checker", "Up: paint turns into rising arpeggios", "Down: falling arpeggios",
                                    "Stabs: chords on the beat", "Polka dots", "Zigzag: up and down", "Freckles: scattered at random", "Lines: long held chords", "Dashes: three on, one off", "Tumble: 5 hits over 16 steps" };
static bool patOn(int p, int c, int r) {
    int z = c % 8 < 4 ? c % 8 : 8 - c % 8, s = c % 16;
    switch (p) {
    case 1: return c % 2 == 0; case 2: return c % 4 == 0; case 3: return c % 4 == 2; case 4: return c % 8 == 0 || c % 8 == 3 || c % 8 == 6; case 5: return (c + r) % 2 == 0;
    case 6: return (c - r + 64) % 4 == 0; case 7: return (c + r) % 4 == 0; case 8: return c % 4 == 0 && r % 2 == 0; case 9: return (c % 4 == 0 && r % 4 == 0) || (c % 4 == 2 && r % 4 == 2);
    case 10: return r % 5 == z; case 11: return ((c * 7349 + r * 9151 + c * r * 31) >> 3) % 5 == 0; case 12: return r % 3 == 0; case 13: return c % 4 != 3 && r % 2 == 0;
    case 14: return s == 0 || s == 3 || s == 6 || s == 10 || s == 13;
    }
    return true;
}

static const Col BLK = C(0, 0, 0), WHT = C(1, 1, 1), TXT = C(1, 1, 1), ACCENT = C(1, 0.85f, 0.1f), FACE = C(0.75f, 0.75f, 0.75f), GRY = C(0.5f, 0.5f, 0.5f), NAVY = C(0, 0, 0.5f);
static bool over(float x, float y, float w, float h) { return MX >= x && MX < x + w && MY >= y && MY < y + h; }
static bool free_(int id) { return activeId == 0 || activeId == id; }

static bool button(int id, float x, float y, float w, float h, const char* label, bool lit, const char* tip, int icon = -1) {
    bool hov = over(x, y, w, h) && free_(id); if (hov && tip) hint = tip; if (hov && in.lp) activeId = id;
    bool held = activeId == id && in.ldown && hov, dn = held || lit; float o = dn ? 1.0f : 0.0f;
    if (dn) { g.rect(x, y, w, h, WHT); g.rect(x, y, w - 1, h - 1, BLK); g.rect(x + 1, y + 1, w - 2, h - 2, lit && !held ? C(0.88f, 0.88f, 0.88f) : FACE); } else g.up(x, y, w, h);
    float tw = label ? (float)Gfx::textW(label, 1) : 0, iw = icon >= 0 ? 16.0f : 0, tot = tw + iw + (label && icon >= 0 ? 5 : 0), sx = floorf(x + (w - tot) / 2);
    if (icon >= 0) g.icon(sx + o, floorf(y + (h - 16) / 2) + o, icon);
    if (label) g.text(sx + tot - tw + o, floorf(y + (h - 7) / 2) + o, 1, label, BLK);
    return activeId == id && in.lr && hov;
}
static bool menuItem(int id, float& x, const char* label, const char* tip, bool on = true) {
    float w = (float)Gfx::textW(label, 1) + 12; bool hov = on && over(x, 1, w, 18) && free_(id); if (hov) { hint = tip; if (in.lp) activeId = id; }
    if (hov) g.rect(x, 1, w, 18, NAVY); g.text(x + 6, 6, 1, label, hov ? WHT : on ? BLK : GRY); bool c = hov && in.lr && activeId == id; x += w; return c;
}
// a trackbar: label left, value right, groove and thumb underneath
static bool slider(int id, float x, float y, float w, float& v, float lo, float hi, const char* label, const char* val, const char* tip) {
    bool hov = over(x - 2, y, w + 4, 26) && free_(id), ch = false; if (hov) hint = tip; if (hov && in.lp) { activeId = id; snap(); }
    if (activeId == id && in.ldown) { float nv = lo + clampf((MX - x - 4) / (w - 8), 0, 1) * (hi - lo); if (nv != v) { v = nv; ch = true; } }
    if (hov && activeId == 0 && in.wheel != 0) { snapSoft(); v = clampf(v + in.wheel * (hi - lo) * 0.04f, lo, hi); ch = true; }
    float k = clampf((v - lo) / (hi - lo), 0, 1), tx = floorf(x + k * (w - 8));
    g.text(x, y, 1, label, BLK); g.text(x + w, y, 1, val, BLK, 2); g.rect(x, y + 16, w, 1, GRY); g.rect(x, y + 17, w, 2, BLK); g.rect(x, y + 19, w, 1, WHT); g.up(tx, y + 11, 8, 13); return ch;
}

// ------------------------------------------------------------------ what's in your hand
enum { T_SELECT, T_PICK, T_ERASER, T_FILL, T_HAND, T_PENCIL, T_BRUSH, T_SPRAY, T_LINE, T_STAMP, T_SPOOK, T_TREE, T_BALL, T_BOMB, T_DRAIN, T_COUNT };
static const char* TOOLTIP[T_COUNT] = {
    "Select: drag a box, then drag it to move those notes (Ctrl copies, Del wipes)", "Pick: click some paint to use its color and shader", "Eraser: rub notes out", "Fill: pour paint into an area - with a pattern on, it pours a rhythm",
    "Hand: slide the whole page around, it wraps", "Pencil: one note at a time. A long line is a long note", "Brush: fat strokes are fat chords", "Spray: notes everywhere, held down", "Line: drag from one note to another",
    "Stamp: a beat, a bass line, chords, a tune... a new one every time", "Possessed marker: hold it down and something else writes the tune", "Tree: click and a melody grows branches", "Bouncy ball: drops where you click and bounces off to the right",
    "Bomb: light it, stand back", "Drain: hold it over notes and they drip down the scale" };
enum { ID_CANVAS = 1, ID_RULER, ID_TOOL = 100, ID_OPT = 130, ID_MENU = 160, ID_COL = 200, ID_PAT = 230, ID_FX = 260, ID_LAYER = 300, ID_VOL = 330, ID_TONE = 350, ID_PAGE = 400, ID_SET = 420, ID_PATH = 440, ID_KEY = 460, ID_MISC = 500 };
static int g_tool = T_PENCIL, g_lastTool = T_PENCIL, g_size = 3, g_stamp, g_colr[2] = { I_KEYS, -1 }, g_pat, g_fx;
static Dots g_stampDots;
static u8 curV(int btn) { return g_colr[btn] < 0 ? 0 : mkCell(g_colr[btn], g_fx); }

// ------------------------------------------------------------------ the canvas picture (also hangs in the show)
static void drawPicture(float x0, float y0, int cs, int m, float col) {
    float w = (float)(COLS * cs), h = (float)(ROWS * cs), e = (float)cs;
    for (int o = 1; o < 6; o += 2) g.rect(x0, y0 + h - (o + 1) * 5 * e, w, 5 * e, C(0.965f, 0.965f, 0.98f));
    for (int c = 4; c < COLS; c += 4) g.rect(x0 + c * e, y0, 1, h, c % 16 ? C(0.89f, 0.89f, 0.92f) : C(0.62f, 0.62f, 0.72f));
    if (col >= 0) g.rect(x0 + floorf(col) * e, y0, e, h, C(1, 0.95f, 0.6f, 0.75f));
    struct Pop { float x, y, k; Col c; int fx; }; static std::vector<Pop> pops; pops.clear();
    for (int c = 0; c < COLS; c++) for (int r = 0; r < ROWS; r++) {
        u8 v = S.cell[m][c][r]; if (!v) continue; int inst = cellInst(v), fx = cellFx(v); bool mu = S.mute[inst] != 0, on = onset(S, m, c, r); Col k = ICOL[inst]; float x = x0 + c * e, y = y0 + (ROWS - 1 - r) * e;
        if (mu) { k = mixc(k, WHT, 0.72f); fx = 0; }
        g.paint(x, y, e, e, k, fx); if (cs >= 12) { g.rect(x, y + e - 1, e, 1, C(0, 0, 0, 0.28f)); if (on) g.rect(x, y, 2, e, C(1, 1, 1, 0.55f)); }
        if (on && !mu && col >= c && col < c + 4) { Pop q = { x + e / 2, y + e / 2, expf(-(col - c) * 1.3f), k, fx }; pops.push_back(q); }
    }
    for (const Pop& q : pops) { float s = floorf(e * (1 + 0.9f * q.k) / 2) * 2, x = floorf(q.x - s / 2), y = floorf(q.y - s / 2 - q.k * e * 0.35f); g.rect(x - 1, y - 1, s + 2, s + 2, BLK); g.paint(x, y, s, s, q.c, q.fx); g.rect(x + 2, y + 2, s / 4, s / 4, WHT); }
    if (col >= 0) g.rect(x0 + floorf(col * e), y0, 2, h, C(0.9f, 0, 0));
}

#include "show.h"

// ------------------------------------------------------------------ painting
struct Grow { std::vector<Dot> d; std::vector<float> at; float t; size_t i; int kind, m, ball; std::vector<float> by; };
static std::vector<Grow> grows;
static struct Stroke { bool on; int btn, m, c0, r0, lc, lr; Song base; float acc; } K;
static struct Sel { bool on; int x0, y0, x1, y1; Dots lift; } Z;
static struct Spook { float x, y, a, look; } P;
static double lastNote;

static void sound(u8 v, int r) {
    if (!v || g_time - lastNote < 0.045) return; lastNote = g_time; int i = cellInst(v);
    A.preview(i, r, cellFx(v), 0.9f); jamAt[i] = g_time; jamVal[i] = r; jamFx[i] = cellFx(v);
}
static void dab(int c, int r, u8 v, bool pat = true) {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS || (pat && v && !patOn(g_pat, c, r))) return;
    u8& q = S.cell[S.moment][c][r]; if (q == v) return; q = v; sound(v, r);
}
static void blob(int c, int r, u8 v, int size) { float R2 = size * size * 0.25f; int h = size / 2; for (int y = -h; y <= h; y++) for (int x = -h; x <= h; x++) if (x * x + y * y <= R2 + 0.3f) dab(c + x, r + y, v); }
template<class F> static void along(int c0, int r0, int c1, int r1, F f) { int n = tmax(abs(c1 - c0), abs(r1 - r0)); for (int k = 0; k <= n; k++) f(n ? c0 + (int)floorf((c1 - c0) * k / (float)n + 0.5f) : c0, n ? r0 + (int)floorf((r1 - r0) * k / (float)n + 0.5f) : r0); }

static void newStamp() {
    g_stampDots.clear(); u8 v = curV(0); if (!v) v = mkCell(I_KEYS, g_fx); Dots& d = g_stampDots;
    switch (g_stamp) { case 0: beatDots(d); break; case 1: bassDots(d, v, 0); break; case 2: chordDots(d, v, 0); break; case 3: arpDots(d, v, 0); break; case 4: tuneDots(d, v, 0); break; default: picDots(d, v, g_stamp - 5); }
    if (g_stamp == 0 && g_fx) for (Dot& q : d) q.v = mkCell(cellInst(q.v), g_fx);
}
static void stampPos(int c, int r, int& c0, int& r0) { if (g_stamp >= 5) { c0 = c - 4; r0 = r - 4; } else { c0 = c / 16 * 16; r0 = g_stamp == 0 ? 0 : r; } }

static void growTree(Grow& G, float x, float y, float ang, float len, float t, int depth, u8 v) {
    for (float s = 0; s < len; s += 0.7f) { Dot q = { (int)floorf(x + 0.5f), (int)floorf(y + 0.5f), v }; G.d.push_back(q); G.at.push_back(t); x += cosf(ang) * 0.7f; y += sinf(ang) * 0.7f; t += 0.055f; }
    if (depth == 0) { u8 leaf = mkCell(cellInst(v) == I_BELL ? I_PLUCK : I_BELL, cellFx(v)); for (int k = 0; k < 4; k++) { Dot q = { (int)floorf(x + 0.5f) + (k == 1) - (k == 2), (int)floorf(y + 0.5f) + (k == 3), leaf }; G.d.push_back(q); G.at.push_back(t + k * 0.06f); } return; }
    growTree(G, x, y, ang - 0.35f - rf() * 0.4f, len * (0.6f + rf() * 0.25f), t, depth - 1, v); growTree(G, x, y, ang + 0.35f + rf() * 0.4f, len * (0.6f + rf() * 0.25f), t, depth - 1, v);
}
static void sortGrow(Grow& G) { for (size_t a = 1; a < G.d.size(); a++) for (size_t b = a; b > 0 && G.at[b] < G.at[b - 1]; b--) { std::swap(G.at[b], G.at[b - 1]); std::swap(G.d[b], G.d[b - 1]); } }

static void floodFill(int c, int r, u8 v) {
    const int m = S.moment; u8 from = S.cell[m][c][r]; if (from == v) return; std::vector<int> st(1, c * ROWS + r); static bool seen[COLS * ROWS]; memset(seen, 0, sizeof seen);
    while (!st.empty()) {
        int q = st.back(); st.pop_back(); int x = q / ROWS, y = q % ROWS; if (seen[q] || S.cell[m][x][y] != from) continue; seen[q] = true;
        if (x > 0) st.push_back(q - ROWS); if (x < COLS - 1) st.push_back(q + ROWS); if (y > 0) st.push_back(q - 1); if (y < ROWS - 1) st.push_back(q + 1);
    }
    for (int q = 0; q < COLS * ROWS; q++) if (seen[q]) dab(q / ROWS, q % ROWS, v);
}
static void selRect(int& x0, int& y0, int& x1, int& y1) { if (Z.on) { x0 = tmin(Z.x0, Z.x1); x1 = tmax(Z.x0, Z.x1); y0 = tmin(Z.y0, Z.y1); y1 = tmax(Z.y0, Z.y1); } else { x0 = y0 = 0; x1 = COLS - 1; y1 = ROWS - 1; } }
static void flip(bool h) {
    snap(); int x0, y0, x1, y1; selRect(x0, y0, x1, y1); u8 (*p)[ROWS] = S.cell[S.moment];
    if (h) { for (int a = x0, b = x1; a < b; a++, b--) for (int r = y0; r <= y1; r++) std::swap(p[a][r], p[b][r]); } else for (int a = y0, b = y1; a < b; a++, b--) for (int c = x0; c <= x1; c++) std::swap(p[c][a], p[c][b]);
    say(h ? "Flipped: it plays backwards now" : "Flipped: highs are lows now");
}

static void canvas(float dt) {
    int hc = (int)floorf((MX - CVX) / CELL), hr = ROWS - 1 - (int)floorf((MY - CVY) / CELL); bool on = hc >= 0 && hc < COLS && hr >= 0 && hr < ROWS;
    const int M = S.moment; bool ctrl = keyDown(VK_CONTROL); if (K.on && K.m != M) K.on = false;
    if (on && free_(ID_CANVAS)) {
        hint = TOOLTIP[g_tool];
        if (in.wheel != 0 && activeId == 0) g_size = (int)clampf((float)(g_size + (in.wheel > 0 ? 1 : -1)), 1, 9);
        if ((in.lp || in.rp) && activeId == 0) {
            activeId = ID_CANVAS; int b = in.lp ? 0 : 1; u8 v = curV(b);
            if (g_tool == T_PICK) { u8 q = S.cell[M][hc][hr]; if (q) { g_colr[b] = cellInst(q); g_fx = cellFx(q); if (!b) g_tool = g_lastTool; } else g_colr[1] = -1; newStamp(); }
            else if (g_tool == T_BOMB) { Bomb q = { cellX(hc), cellY(hr), 0, 2.5f + g_size, M }; bombs.push_back(q); A.preview(I_HAT, 28, FX_FIRE, 0.5f); }
            else {
                snap(); K.on = true; K.btn = b; K.m = M; K.c0 = K.lc = hc; K.r0 = K.lr = hr; K.base = S; K.acc = 0;
                if (g_tool == T_FILL) { floodFill(hc, hr, v); K.on = false; }
                else if (g_tool == T_STAMP) { int c0, r0; stampPos(hc, hr, c0, r0); lay(M, g_stampDots, c0, r0); if (!g_stampDots.empty()) sound(g_stampDots[0].v, tmin(ROWS - 1, tmax(0, g_stampDots[0].r + r0))); newStamp(); K.on = false; }
                else if (g_tool == T_TREE) { Grow G; G.t = 0; G.i = 0; G.kind = 0; G.m = M; G.ball = 0; growTree(G, (float)hc, (float)hr, PI / 2, 4 + g_size * 0.8f, 0, 3, v ? v : mkCell(I_PLUCK, g_fx)); sortGrow(G); grows.push_back(G); K.on = false; }
                else if (g_tool == T_BALL) {
                    Grow G; G.t = 0; G.i = 0; G.kind = 1; G.m = M; G.ball = v ? cellInst(v) : I_KEYS; if (!v) v = mkCell(I_KEYS, g_fx);
                    float floor_ = (float)tmax(0, hr - 6 - g_size * 2), hgt = hr - floor_, per = 14, ph = 0.5f;
                    for (int c = hc; c < COLS; c++) { float y = floor_ + hgt * 4 * ph * (1 - ph); Dot q = { c, (int)floorf(y + 0.5f), v }; G.d.push_back(q); G.at.push_back((c - hc) * 0.045f); G.by.push_back(y); ph += 1 / per; if (ph >= 1) { ph -= 1; hgt = tmax(2.0f, hgt * 0.8f); per = tmax(5.0f, per * 0.86f); } }
                    grows.push_back(G); K.on = false; }
                else if (g_tool == T_SPOOK) { P.x = (float)hc; P.y = (float)hr; P.a = rf() * 6.28f; }
                else if (g_tool == T_SELECT) {
                    int x0, y0, x1, y1; selRect(x0, y0, x1, y1); Z.lift.clear();
                    if (Z.on && hc >= x0 && hc <= x1 && hr >= y0 && hr <= y1) { for (int c = x0; c <= x1; c++) for (int r = y0; r <= y1; r++) { Dot q = { c, r, S.cell[M][c][r] }; if (q.v) Z.lift.push_back(q); if (!ctrl) K.base.cell[M][c][r] = 0; } K.acc = 1; }
                    else { Z.on = false; Z.x0 = Z.x1 = hc; Z.y0 = Z.y1 = hr; undoS.pop_back(); }
                }
            }
        }
    }
    bool held = K.on && (K.btn ? in.rdown : in.ldown);
    if (held) {
        int c = (int)clampf((float)hc, -20, COLS + 20), r = (int)clampf((float)hr, -20, ROWS + 20); u8 v = curV(K.btn);
        switch (g_tool) {
        case T_PENCIL: along(K.lc, K.lr, c, r, [&](int x, int y) { dab(x, y, v); }); break;
        case T_BRUSH: along(K.lc, K.lr, c, r, [&](int x, int y) { blob(x, y, v, g_size); }); break;
        case T_ERASER: along(K.lc, K.lr, c, r, [&](int x, int y) { blob(x, y, 0, g_size); }); break;
        case T_SPRAY: K.acc += dt * (10 + g_size * 5); while (K.acc > 1) { K.acc -= 1; float a = rf() * 2 * PI, d = sqrtf(rf()) * (g_size + 1.5f); dab(c + (int)floorf(cosf(a) * d + 0.5f), r + (int)floorf(sinf(a) * d + 0.5f), v); } break;
        case T_LINE: memcpy(S.cell[M], K.base.cell[M], sizeof S.cell[M]); along(K.c0, K.r0, c, r, [&](int x, int y) { if (x >= 0 && x < COLS && y >= 0 && y < ROWS && (!v || patOn(g_pat, x, y))) S.cell[M][x][y] = v; }); if (r != K.lr) sound(v, tmin(ROWS - 1, tmax(0, r))); break;
        case T_HAND: for (int x = 0; x < COLS; x++) for (int y = 0; y < ROWS; y++) S.cell[M][((x + c - K.c0) % COLS + COLS) % COLS][((y + r - K.r0) % ROWS + ROWS) % ROWS] = K.base.cell[M][x][y]; break;
        case T_DRAIN: K.acc += dt; while (K.acc > 0.05f) {
            K.acc -= 0.05f; for (int x = c - g_size; x <= c + g_size; x++) { if (x < 0 || x >= COLS || rf() > 0.35f) continue; for (int y = tmax(0, r - 9); y < tmin(ROWS - 1, r + g_size); y++) { u8* q = S.cell[M][x]; if (!q[y] && q[y + 1]) { q[y] = q[y + 1]; q[y + 1] = 0; sound(q[y], y); } } } } break;
        case T_SPOOK: K.acc += dt; while (K.acc > 0.045f) {
            K.acc -= 0.045f; float dx = c - P.x, dy = r - P.y, d = sqrtf(dx * dx + dy * dy), leash = 2.0f + g_size; P.a += (rf() - 0.5f) * 2.2f; if (rf() < 0.06f) P.a += PI * 0.7f;
            if (d > leash) P.a = atan2f(dy, dx) + (rf() - 0.5f); P.x += cosf(P.a) * (d > leash ? 1.6f : 1); P.y += sinf(P.a) * (d > leash ? 1.6f : 1) * 0.8f; dab((int)floorf(P.x + 0.5f), (int)floorf(P.y + 0.5f), v); } break;
        case T_SELECT:
            if (K.acc > 0) { memcpy(S.cell[M], K.base.cell[M], sizeof S.cell[M]); lay(M, Z.lift, c - K.c0, r - K.r0); }
            else { Z.x1 = (int)clampf((float)c, 0, COLS - 1); Z.y1 = (int)clampf((float)r, 0, ROWS - 1); if (Z.x1 != Z.x0 || Z.y1 != Z.y0) Z.on = true; }
            break;
        }
        K.lc = c; K.lr = r;
    } else if (K.on) {
        if (g_tool == T_SELECT && K.acc > 0) { int dx = K.lc - K.c0, dy = K.lr - K.r0; Z.x0 += dx; Z.x1 += dx; Z.y0 += dy; Z.y1 += dy; if (tmax(Z.x0, Z.x1) < 0 || tmin(Z.x0, Z.x1) >= COLS || tmax(Z.y0, Z.y1) < 0 || tmin(Z.y0, Z.y1) >= ROWS) Z.on = false; else { Z.x0 = (int)clampf((float)Z.x0, 0, COLS - 1); Z.x1 = (int)clampf((float)Z.x1, 0, COLS - 1); Z.y0 = (int)clampf((float)Z.y0, 0, ROWS - 1); Z.y1 = (int)clampf((float)Z.y1, 0, ROWS - 1); } }
        K.on = false;
    }
    // trees and balls carry on by themselves, until an undo takes them back
    if (stopGrowing) { grows.clear(); K.on = false; stopGrowing = false; }
    for (size_t i = 0; i < grows.size();) {
        Grow& G = grows[i]; G.t += dt;
        while (G.i < G.d.size() && G.at[G.i] <= G.t) { Dot q = G.d[G.i++]; if (q.c >= 0 && q.c < COLS && q.r >= 0 && q.r < ROWS && patOn(g_pat, q.c, q.r)) { S.cell[G.m][q.c][q.r] = q.v; if (G.m == M) sound(q.v, q.r); } }
        if (G.i >= G.d.size()) { grows.erase(grows.begin() + i); continue; }
        i++;
    }

    // ---- drawing
    float cw = (float)(COLS * CELL), ch = (float)(ROWS * CELL), e = (float)CELL;
    g.rect(CVX - 2, CVY - 2, cw + 4, ch + 4, BLK); g.rect(CVX, CVY, cw, ch, WHT);
    drawPicture(CVX, CVY, CELL, M, g_vis && g_pm == M ? g_col : -1);
    if (Z.on || (K.on && g_tool == T_SELECT)) {
        int x0 = tmin(Z.x0, Z.x1), x1 = tmax(Z.x0, Z.x1), y0 = tmin(Z.y0, Z.y1), y1 = tmax(Z.y0, Z.y1); if (K.on && K.acc > 0) { x0 += K.lc - K.c0; x1 += K.lc - K.c0; y0 += K.lr - K.r0; y1 += K.lr - K.r0; }
        float X0 = CVX + x0 * e, X1 = CVX + (x1 + 1) * e, Y0 = CVY + (ROWS - 1 - y1) * e, Y1 = CVY + (ROWS - y0) * e; int ph = (int)(g_time * 12) & 7;
        X0 = tmax(X0, CVX); X1 = tmin(X1, CVX + cw); Y0 = tmax(Y0, CVY); Y1 = tmin(Y1, CVY + ch);
        for (float x = X0; x < X1; x += 4) { Col c = ((int)(x - X0) / 4 + ph / 4) & 1 ? BLK : WHT; g.rect(x, Y0, 4, 1, c); g.rect(x, Y1 - 1, 4, 1, c); }
        for (float y = Y0; y < Y1; y += 4) { Col c = ((int)(y - Y0) / 4 + ph / 4) & 1 ? BLK : WHT; g.rect(X0, y, 1, 4, c); g.rect(X1 - 1, y, 1, 4, c); }
    }
    for (const Grow& G : grows) if (G.kind == 1 && G.m == M && G.i < G.by.size()) {
        float y = G.by[G.i], prev = G.i ? G.by[G.i - 1] : y, next = G.i + 1 < G.by.size() ? G.by[G.i + 1] : y, sq = prev > y && next > y ? 0.4f : -clampf(fabsf(next - prev) * 0.08f, 0, 0.25f);
        g.ellipse(CVX + (G.d[G.i].c + 0.5f) * e, CVY + (ROWS - 0.5f - y) * e, 16 * (1 + sq), 16 * (1 - sq), 0, ICOL[G.ball], 0, WHT, cellFx(G.d[0].v));
        g.eye(CVX + (G.d[G.i].c + 0.2f) * e, CVY + (ROWS - 0.7f - y) * e, 5, 1, 0, 0); g.eye(CVX + (G.d[G.i].c + 0.9f) * e, CVY + (ROWS - 0.7f - y) * e, 5, 1, 0, 0);
    }
    for (const Bomb& b : bombs) if (b.m == M) drawBomb(b.x, b.y, b.t, 1.4f);
    // the tool's outline or ghost
    if (held && g_tool == T_SPOOK) {
        float x = CVX + (P.x + 0.5f) * e, y = CVY + (ROWS - 0.5f - P.y) * e, j = sinf((float)g_time * 47); g.icon(floorf(x - 16 + j), floorf(y - 32), IC_SPOOK, 2);
        g.glow(x - 5, y - 24, 9, C(1, 0, 0)); g.glow(x + 5, y - 24, 9, C(1, 0, 0)); g.orb(x - 5, y - 24, 2.5f, C(1, 0.1f, 0.1f), 1, C(1, 0.2f, 0.1f)); g.orb(x + 5, y - 24, 2.5f, C(1, 0.1f, 0.1f), 1, C(1, 0.2f, 0.1f));
    } else if (on && activeId != ID_RULER) {
        if (g_tool == T_STAMP) { int c0, r0; stampPos(hc, hr, c0, r0); for (const Dot& q : g_stampDots) { int c = q.c + c0, r = q.r + r0; if (c >= 0 && c < COLS && r >= 0 && r < ROWS) { Col k = ICOL[cellInst(q.v)]; k.a = 0.5f; g.rect(CVX + c * e, CVY + (ROWS - 1 - r) * e, e, e, k); } } }
        int z = g_tool == T_BRUSH || g_tool == T_ERASER ? g_size / 2 : g_tool == T_SPRAY || g_tool == T_DRAIN ? g_size + 1 : g_tool == T_BOMB ? g_size + 2 : 0;
        float x0 = tmax(CVX, CVX + (hc - z) * e), y0 = tmax(CVY, CVY + (ROWS - 1 - hr - z) * e), x1 = tmin(CVX + cw, CVX + (hc + z + 1) * e), y1 = tmin(CVY + ch, CVY + (ROWS - hr + z) * e);
        g.frame(x0, y0, x1 - x0, y1 - y0, BLK); g.frame(x0 + 1, y0 + 1, x1 - x0 - 2, y1 - y0 - 2, WHT);
    }
}

// ------------------------------------------------------------------ the window around it
static void toggleFull() {
    static WINDOWPLACEMENT wp = { sizeof wp };
    DWORD st = GetWindowLongA(g_hwnd, GWL_STYLE);
    if (st & WS_OVERLAPPEDWINDOW) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(g_hwnd, &wp) && GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLongA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &wp);
        SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}
static void play(bool p, int col = 0) { g_playing = p; g_pin = false; if (p) A.setMoment(S.moment); A.setPlay(p, col); }
static void copyCode() { say(toClipboard(songCode(S)) ? "Song code copied. Paste it to a friend: they copy it and press Paste code" : "Could not reach the clipboard"); }
static void pasteCode() {
    Song t; std::string c = fromClipboard();
    if (!parseCode(c.c_str(), t)) { say(c.find(CODEHEAD) == std::string::npos ? "No song code on the clipboard: copy one first" : "That song code is broken. Was all of it copied?"); return; }
    snap(); stopGrowing = true; Z.on = false; memcpy(&S, &t, sizeof S); syncMoment(); say("Song code loaded. Ctrl+Z goes back.");
}
static void openShow() { g_show = true; g_showAuto = false; if (!g_playing) play(true); }
static void doDream() { snap(); dream(S.moment); say("Dreamed up a new page. Ctrl+Z to go back."); }
static void doBounce() {
    if (g_bouncing) return; char p[MAX_PATH], name[64];
    for (int n = 1; n < 1000; n++) { snprintf(name, sizeof name, "ggmusic_bounce_%d.wav", n); savePath(p, name); if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES) break; }
    snprintf(g_bounceName, sizeof g_bounceName, "%s", name); startBounce(&g_job, S, p); g_bouncing = true; g_showAuto = !g_show; g_show = true; g_showExitAt = -1; saveSong();
}

static const float LEFTW = 130, RIGHTW = 112, MENUH = 20, PALH = 98, STATH = 20;
static void menuBar() {
    g.rect(0, 0, LW, MENUH, FACE); g.rect(0, MENUH - 1, LW, 1, GRY); float x = 4; int i = ID_MENU;
    if (menuItem(i++, x, "New", "New: a blank page (this page only)")) { snap(); memset(S.cell[S.moment], 0, sizeof S.cell[0]); say("Blank page. Ctrl+Z brings the old one back."); }
    if (menuItem(i++, x, "Save WAV..", "Save WAV: record the song next to the exe, and a MIDI file, with a show while it presses")) doBounce();
    if (menuItem(i++, x, "Copy code", "Copy code: the whole song as a line of text to paste to a friend (Ctrl+C)")) copyCode();
    if (menuItem(i++, x, "Paste code", "Paste code: load a song code from the clipboard (Ctrl+V)")) pasteCode();
    g.rect(x + 3, 4, 1, 12, GRY); x += 8;
    if (menuItem(i++, x, "Undo", "Undo (Ctrl+Z)", !undoS.empty())) doUndo();
    if (menuItem(i++, x, "Redo", "Redo (Ctrl+Y)", !redoS.empty())) doRedo();
    if (menuItem(i++, x, "Flip H", "Flip H: play it backwards (just the selection, if there is one)")) flip(true);
    if (menuItem(i++, x, "Flip V", "Flip V: turn the tune upside down (just the selection, if there is one)")) flip(false);
    if (menuItem(i++, x, "Repeat bar 1", "Repeat bar 1: copy the first bar over the other three")) { snap(); for (int c = 16; c < COLS; c++) memcpy(S.cell[S.moment][c], S.cell[S.moment][c % 16], ROWS); say("Bar 1 copied across the page"); }
    g.rect(x + 3, 4, 1, 12, GRY); x += 8;
    if (menuItem(i++, x, "Dream", "Dream: let ggmusic paint a whole new page")) doDream();
    if (menuItem(i++, x, "Show", "Show: the band takes over the window (Tab)")) openShow();
    if (menuItem(i++, x, "Full screen", "Full screen (F11)")) toggleFull();
}

static void leftPanel() {
    g.rect(0, MENUH, LEFTW, LH - MENUH, FACE); g.rect(LEFTW - 2, MENUH, 1, LH - MENUH - PALH - STATH, GRY); g.rect(LEFTW - 1, MENUH, 1, LH - MENUH - PALH - STATH, BLK);
    for (int t = 0; t < T_COUNT; t++) if (button(ID_TOOL + t, 2.0f + t % 5 * 25, MENUH + 4 + t / 5 * 25, 25, 25, 0, g_tool == t, TOOLTIP[t], t)) { if (t == T_PICK && g_tool != T_PICK) g_lastTool = g_tool; g_tool = t; if (t == T_STAMP) newStamp(); if (t != T_SELECT) Z.on = false; }
    // options for the tool
    float y = MENUH + 86; g.down(3, y, 122, 72);
    if (g_tool == T_STAMP) {
        static const char* STIP[8] = { "A drum beat", "A bass line in your color", "Three long notes: a chord", "Up and down the chord", "A little tune", "A heart. What does it sound like?", "A smiley", "A star" };
        for (int k = 0; k < 8; k++) if (button(ID_OPT + k, 5.0f + k % 4 * 29.5f, y + 5 + k / 4 * 31, 29, 30, 0, g_stamp == k, STIP[k], IC_BEAT + k)) { g_stamp = k; newStamp(); }
    } else {
        bool sz = g_tool == T_ERASER || g_tool == T_BRUSH || g_tool >= T_SPOOK || g_tool == T_SPRAY;
        if (sz) {
            if (button(ID_OPT, 6, y + 50, 20, 18, "-", false, "Smaller ( [ or the wheel )")) g_size = tmax(1, g_size - 1);
            if (button(ID_OPT + 1, 102, y + 50, 20, 18, "+", false, "Bigger ( ] or the wheel )")) g_size = tmin(9, g_size + 1);
            char b[16]; snprintf(b, sizeof b, "Size %d", g_size); g.text(64, y + 56, 1, b, BLK, 1);
            for (int a = -4; a <= 4; a++) for (int c = -4; c <= 4; c++) if (a * a + c * c <= g_size * g_size * 0.25f + 0.3f) g.rect(62.0f + c * 5, y + 22 + a * 5, 5, 5, g_tool == T_ERASER || g_colr[0] < 0 ? WHT : ICOL[g_colr[0]]);
        } else g.icon(48, y + 20, g_tool, 2);
    }
    y += 80;
    if (button(ID_MISC, 3, y, 76, 34, g_playing ? "Stop" : "Play", g_playing, "Play / stop (Space). Click the chord bar to start from there", g_playing ? IC_STOP : IC_PLAY)) play(!g_playing);
    if (button(ID_MISC + 1, 81, y, 44, 34, 0, g_rec, "Record: while it plays, what you jam on A to ; gets painted in", IC_REC)) g_rec = !g_rec;
    if (g_rec && g_vis && fmodf(g_head, 4) < 1) g.frame(83, y + 2, 40, 30, C(0.9f, 0, 0));
    y += 44; g.text(4, y, 1, "Mood", BLK); y += 11;
    static const char* PN[6] = { "Dawn", "Drift", "Dusk", "Night", "Bloom", "Haze" };
    static const char* PT[6] = { "Dawn: bright and hopeful", "Drift: warm sevenths", "Dusk: minor, wistful", "Night: deep minor sevenths", "Bloom: floating, dreamy", "Haze: smoky, two chords" };
    for (int k = 0; k < 6; k++) if (button(ID_PATH + k, 3.0f + k % 2 * 62, y + k / 2 * 21, 60, 20, PN[k], S.path == k, PT[k]) && S.path != k) { snap(); S.path = k; }
    if (button(ID_PATH + 6, 3, y + 63, 60, 20, "Mine", S.path == 6, "Mine: your own chords. Right-click the chord bar over the page to change them") && S.path != 6) { snap(); S.path = 6; }
    {   // the scale of your own chords, and sevenths on or off
        static char tip[128]; snprintf(tip, sizeof tip, "Mine uses the %s scale, sevenths %s. Click: next scale. Right-click: sevenths", SCALENAME[S.mineScale & 3], S.mineSev ? "on" : "off");
        if (S.path != 6) g.text(95, y + 70, 1, "Your own", GRY, 1);
        else {
            if (over(65, y + 63, 60, 20) && free_(ID_PATH + 7) && in.rp) { snap(); S.mineSev ^= 1; say(S.mineSev ? "Sevenths on" : "Sevenths off"); }
            if (button(ID_PATH + 7, 65, y + 63, 60, 20, SCALENAME[S.mineScale & 3], S.mineSev != 0, tip)) { snap(); S.mineScale = (S.mineScale + 1) & 3; }
        }
    }
    y += 91; char kb[24]; snprintf(kb, sizeof kb, "Key: %s", NOTENAME[S.key]); g.text(4, y, 1, kb, BLK); y += 11;
    static const int WK[7] = { 0, 2, 4, 5, 7, 9, 11 }, BKK[5] = { 1, 3, 6, 8, 10 }; static const float BX[5] = { 12, 29, 63, 80, 97 };
    int hk = -1; g.rect(3, y, 121, 44, BLK);
    if (over(3, y, 121, 44) && free_(ID_KEY)) { hk = WK[(int)clampf((MX - 4) / 17, 0, 6)]; if (MY < y + 26) for (int k = 0; k < 5; k++) if (MX >= 4 + BX[k] && MX < 4 + BX[k] + 10) hk = BKK[k]; hint = "Key: every note moves with it"; if (in.lp) { activeId = ID_KEY; snap(); S.key = hk; A.preview(I_BELL, 15, 0, 0.8f); } }
    for (int k = 0; k < 7; k++) { g.rect(4.0f + k * 17, y + 1, 16, 42, S.key == WK[k] ? C(1, 0.85f, 0.2f) : hk == WK[k] ? C(0.85f, 0.9f, 1) : WHT); }
    for (int k = 0; k < 5; k++) { g.rect(4 + BX[k], y + 1, 10, 25, BLK); if (S.key == BKK[k] || hk == BKK[k]) g.rect(5 + BX[k], y + 1, 8, 24, S.key == BKK[k] ? C(1, 0.7f, 0) : C(0.3f, 0.35f, 0.6f)); }
    y += 54;
    if (button(ID_MISC + 2, 3, y, 122, 26, "Dream a page", false, "Dream: let ggmusic paint a whole new page", IC_DREAM)) doDream();
    if (button(ID_MISC + 3, 3, y + 28, 122, 26, "The show", false, "Watch the band play your picture (Tab)", IC_SHOW)) openShow();
    if (button(ID_MISC + 4, 3, y + 56, 122, 26, "Save WAV", false, "Record it to a WAV and a MIDI file next to the exe. With Chain on, every page in turn", IC_SAVE)) doBounce();
}

static void meter(int id, float x, float y, float w, float& v, Col c, const char* tip) {
    bool hov = over(x, y - 1, w, 8) && free_(id); if (hov) { hint = tip; if (in.lp) { activeId = id; snap(); } if (activeId == 0 && in.wheel != 0) { snapSoft(); v = clampf(v + in.wheel * 0.05f, 0, 1); } }
    if (activeId == id && in.ldown) v = clampf((MX - x) / w, 0, 1);
    g.rect(x, y, w, 7, BLK); g.rect(x + 1, y + 1, w - 2, 5, WHT); g.rect(x + 1, y + 1, floorf((w - 2) * v + 0.5f), 5, c);
}
static void rightPanel() {
    float x = LW - RIGHTW, y = MENUH + 4; g.rect(x, MENUH, RIGHTW, LH - MENUH, FACE); g.rect(x, MENUH, 1, LH - MENUH - PALH - STATH, WHT);
    g.text(x + 6, y, 1, "Colors", BLK); g.text(x + 106, y, 1, "loud / bright", GRY, 2); y += 11; g.down(x + 5, y, 102, 211);
    for (int i = 0; i < I_COUNT; i++) {
        float ry = y + 1 + i * 21; static char t1[I_COUNT][48], t2[I_COUNT][48], t3[I_COUNT][48]; Hit h = hitOf(i, g_col, g_pm, g_vis, 0.1f);
        snprintf(t1[i], 48, "%s: click the eye to hush or wake it", NAMES[i]); snprintf(t2[i], 48, "%s: how loud", NAMES[i]); snprintf(t3[i], 48, "%s: dark to bright", NAMES[i]);
        if (g_colr[0] == i) g.rect(x + 5, ry - 1, 102, 21, NAVY);
        if (button(ID_LAYER + i, x + 6, ry, 22, 19, 0, false, t1[i], S.mute[i] ? IC_SHUT : IC_EYE)) { snap(); S.mute[i] ^= 1; }
        float hop = h.age < 0.4f ? floorf((0.4f - h.age) * 10) : 0; g.rect(x + 30, ry + 3 - hop, 14, 14, BLK); g.paint(x + 31, ry + 4 - hop, 12, 12, S.mute[i] ? GRY : ICOL[i], 0);
        if (over(x + 30, ry, 16, 19) && free_(ID_COL + i)) { hint = NAMES[i]; if (in.lp) { activeId = ID_COL + i; g_colr[0] = i; newStamp(); } }
        meter(ID_VOL + i, x + 48, ry + 2, 56, S.vol[i], ICOL[i], t2[i]); meter(ID_TONE + i, x + 48, ry + 11, 56, S.tone[i], mixc(ICOL[i], WHT, 0.5f), t3[i]);
    }
    y += 220; g.text(x + 6, y, 1, "Pages", BLK); y += 11;
    for (int m = 0; m < MOMENTS; m++) {
        char b[4] = { (char)('1' + m), 0 }; bool used = momentUsed(S, m); float bx = x + 5 + m * 26;
        if (over(bx, y, 24, 24) && in.rp && activeId == 0 && m != S.moment) { snap(); memset(S.cell[m], 0, sizeof S.cell[m]); say("Page emptied. Ctrl+Z puts it back."); }
        if (button(ID_PAGE + m, bx, y, 24, 24, b, S.moment == m, used ? "Turn to this page. Right-click empties it" : "An empty page: click to start it as a copy of this one") && m != S.moment) {
            snap(); if (!used) { memcpy(S.cell[m], S.cell[S.moment], sizeof S.cell[m]); say("This page starts as a copy. Now change it up."); } S.moment = m; Z.on = false; syncMoment();
            if (S.chain && g_vis && (used || !g_pin)) say(g_pin ? "Paint here while the chain plays on. Click the framed page to follow it again" : "Following the chain again");
        }
        if (S.chain && g_vis && m == g_pm) g.frame(bx + 1, y + 1, 22, 22, NAVY); // the one the chain is playing
        if (used) g.rect(bx + 17, y + 4, 3, 3, C(0.9f, 0, 0));
    }
    y += 26; if (button(ID_PAGE + 8, x + 5, y, 102, 20, S.chain ? "Chain: on" : "Chain: off", S.chain != 0, "Chain: play every page that has paint on it, one after the other")) { snap(); S.chain ^= 1; g_pin = false; A.setMoment(S.moment); }
    y += 30; char v[16]; float bpm = (float)S.bpm;
    snprintf(v, sizeof v, "%d", S.bpm); if (slider(ID_SET, x + 6, y, 100, bpm, 60, 180, "Speed", v, "How fast it plays, in beats per minute")) S.bpm = (int)(bpm + 0.5f);
    struct { float* p; const char* n; const char* t; } Q[6] = { { &S.swing, "Swing", "Off-beats lean back" }, { &S.loose, "Loose", "Played by a person: late, soft, sometimes forgotten" }, { &S.warm, "Bright", "The whole mix, muffled to clear" }, { &S.space, "Echo", "In your ear to down a well" }, { &S.dust, "Dust", "Old tape: wobble, crackle, hiss" }, { &S.master, "Volume", "Everything, louder or softer" } };
    for (int k = 0; k < 6; k++) { y += 27; snprintf(v, sizeof v, "%d", (int)(*Q[k].p * 100 + 0.5f)); slider(ID_SET + 1 + k, x + 6, y, 100, *Q[k].p, 0, 1, Q[k].n, v, Q[k].t); }
}

static void well(float x, float y, float w, float h, bool sel) { if (sel) { g.rect(x - 2, y - 2, w + 4, h + 4, BLK); g.rect(x - 1, y - 1, w + 2, h + 2, C(1, 0.85f, 0)); } else g.down(x, y, w, h); g.rect(x, y, w, h, BLK); }
static void none(float x, float y, float w, float h, bool checker) {
    g.rect(x + 1, y + 1, w - 2, h - 2, WHT); if (checker) for (int a = 0; a < (int)w / 4 - 1; a++) for (int b = 0; b < (int)h / 4; b++) if ((a + b) & 1) g.rect(x + 1 + a * 4, y + 1 + b * 4, 4, tmin(4.0f, h - 2 - b * 4), C(0.8f, 0.8f, 0.8f));
    for (int k = 0; k < (int)h - 4; k++) g.rect(x + 2 + k * (w - 6) / (h - 4), y + h - 3 - k, 3, 1, C(0.9f, 0, 0));
}
static void paletteBar() {
    float y0 = LH - PALH - STATH; g.rect(0, y0, LW, PALH, FACE); g.rect(0, y0, LW, 1, GRY); g.rect(0, y0 + 1, LW, 1, WHT);
    // the preview: what your next stroke looks like, and the pair of colours
    float x = 6, y = y0 + 7; g.down(x, y, 84, 84); g.rect(x, y, 84, 84, WHT); Col fg = g_colr[0] < 0 ? WHT : ICOL[g_colr[0]], bg = g_colr[1] < 0 ? WHT : ICOL[g_colr[1]];
    for (int c = 0; c < 12; c++) for (int r = 0; r < 12; r++) if (g_colr[0] >= 0 && patOn(g_pat, c, r)) g.paint(x + c * 7, y + 77 - r * 7, 7, 7, fg, g_fx);
    g.down(x + 90, y, 32, 84); g.rect(x + 102, y + 24, 18, 18, BLK); if (g_colr[1] < 0) none(x + 102, y + 24, 18, 18, true); else g.paint(x + 103, y + 25, 16, 16, bg, g_fx);
    g.rect(x + 93, y + 14, 18, 18, BLK); if (g_colr[0] < 0) none(x + 93, y + 14, 18, 18, true); else g.paint(x + 94, y + 15, 16, 16, fg, g_fx);
    if (over(x + 90, y, 32, 84) && free_(ID_MISC + 9)) { hint = "Left button paints the front color, right button the back one. Click to swap (X)"; if (in.lp) { activeId = ID_MISC + 9; std::swap(g_colr[0], g_colr[1]); newStamp(); } }
    x = 134; float w = floorf((LW - x - 8 - 32) / I_COUNT); w = tmin(w, 118.0f);
    // colours: instruments
    if (over(x, y, 26, 24) && free_(ID_COL + 20)) { hint = "Nothing: paint with silence"; if (in.lp || in.rp) { activeId = ID_COL + 20; g_colr[in.rp ? 1 : 0] = -1; newStamp(); } }
    well(x, y, 26, 24, g_colr[0] < 0); none(x, y, 26, 24, true);
    for (int i = 0; i < I_COUNT; i++) {
        float wx = x + 32 + i * w; bool hov = over(wx, y, w - 4, 24) && free_(ID_COL + i); static char tip[I_COUNT][80]; snprintf(tip[i], 80, "%s (key %d). Right-click to put it on the right button", NAMES[i], (i + 1) % 10);
        if (hov) { hint = tip[i]; if (in.lp || in.rp) { activeId = ID_COL + i; g_colr[in.rp ? 1 : 0] = i; if (in.lp) { A.preview(i, HOMEROW[i], g_fx, 0.9f); newStamp(); } } }
        well(wx, y, w - 6, 24, g_colr[0] == i); g.rect(wx + 1, y + 1, w - 8, 22, ICOL[i]); g.text(floorf(wx + (w - 6) / 2), y + 8, 1, NAMES[i], i == I_HAT || i == I_BELL || i == I_CLAP || i == I_PLUCK ? BLK : WHT, 1);
    }
    // patterns: rhythms
    y += 30;
    for (int p = 0; p < NPAT; p++) {
        float wx = x + (p ? 32 + (p - 1) * 32 : 0), ww = 26; if (over(wx, y, ww, 24) && free_(ID_PAT + p)) { hint = PATTIP[p]; if (in.lp) { activeId = ID_PAT + p; g_pat = p; } }
        well(wx, y, ww, 24, g_pat == p); if (!p) { none(wx, y, ww, 24, false); continue; }
        g.rect(wx + 1, y + 1, 24, 22, WHT); for (int c = 0; c < 12; c++) for (int r = 0; r < 11; r++) if (patOn(p, c, r)) g.rect(wx + 1 + c * 2, y + 21 - r * 2, 2, 2, BLK);
    }
    g.text(x + 32 + (NPAT - 1) * 32 + 6, y + 8, 1, g_pat ? PATTIP[g_pat] : "Patterns are rhythms: pick one, then paint", C(0.25f, 0.25f, 0.25f));
    // shader paints: effects
    y += 30;
    for (int f = 0; f < FX_COUNT; f++) {
        float wx = x + (f ? 32 + (f - 1) * 62 : 0), ww = f ? 56.0f : 26.0f; if (over(wx, y, ww, 24) && free_(ID_FX + f)) { hint = FXTIP[f]; if (in.lp) { activeId = ID_FX + f; g_fx = f; newStamp(); if (g_colr[0] >= 0) A.preview(g_colr[0], HOMEROW[g_colr[0]], f, 0.9f); } }
        well(wx, y, ww, 24, g_fx == f); if (!f) { none(wx, y, ww, 24, false); continue; } g.paint(wx + 1, y + 1, ww - 2, 22, g_colr[0] < 0 ? ICOL[I_KEYS] : fg, f);
    }
    g.text(x + 32 + (FX_COUNT - 1) * 62 + 6, y + 8, 1, g_fx ? FXTIP[g_fx] : "Shader paints move, and you can hear them", C(0.25f, 0.25f, 0.25f));
}

static void statusBar() {
    float y = LH - STATH; g.rect(0, y, LW, STATH, FACE); g.rect(0, y, LW, 1, WHT); g.down(4, y + 4, 640, 13); g.down(650, y + 4, 150, 13); g.down(806, y + 4, LW - 812, 13);
    bool m = msgUntil > g_time; g.text(8, y + 6, 1, m ? msg : hint ? hint : "Paint something, then press Space. For ideas: Dream, or the Stamp.", m ? C(0.75f, 0, 0) : BLK);
    int hc = (int)floorf((MX - CVX) / CELL), hr = ROWS - 1 - (int)floorf((MY - CVY) / CELL); char b[64];
    if (hc >= 0 && hc < COLS && hr >= 0 && hr < ROWS) {
        int inst = g_colr[0] < 0 ? I_KEYS : g_colr[0], n = noteFor(S, inst, hc / 16, hr); if (isDrum(inst)) snprintf(b, sizeof b, "Bar %d step %d", hc / 16 + 1, hc % 16 + 1); else snprintf(b, sizeof b, "Bar %d step %d: %s%d", hc / 16 + 1, hc % 16 + 1, NOTENAME[n % 12], n / 12 - 1); g.text(654, y + 6, 1, b, BLK);
    }
    float sc[128], lv; A.readScope(sc, 128, lv); float ww = LW - 814, px = ww / 128; Col gr = C(0, 1, 0.2f); g.rect(807, y + 4, LW - 814, 13, BLK);
    for (int k = 0; k < 128; k++) g.rect(807 + floorf(k * px), y + 10 - floorf(clampf(sc[k] * 9, -5, 5) + 0.5f), ceilf(px), 1, gr);
}

static void ruler() {
    float y = CVY - 18, e = (float)CELL; bool hov = over(CVX, y, COLS * e, 15) && free_(ID_RULER);
    if (hov) { 
        int b = (int)clampf((MX - CVX) / (16 * e), 0, 3), d = in.rp ? 1 : in.wheel > 0 ? 1 : in.wheel < 0 ? -1 : 0;
        hint = S.path == 6 ? "The chords. Click to play from here. Right-click or scroll changes a chord" : "The chords. Click to play from here. Right-click or scroll changes a chord, and the mood becomes your own (Mine)";
        if (d && activeId == 0) {
            if (in.rp) snap(); else snapSoft();
            if (S.path != 6) { const PathDef P = pathOf(S); for (int k = 0; k < 4; k++) S.mine[k] = P.roots[k]; S.mineScale = P.scale; S.mineSev = P.sev; S.path = 6; say("These chords are your own now: Mine"); }
            S.mine[b] = (S.mine[b] + d + 7) % 7; for (int k = 0; k < 3; k++) A.preview(I_KEYS, 15 + k * 2, 0, 0.6f);
        }
        if (in.lp) { activeId = ID_RULER; play(true, (int)clampf((MX - CVX) / e, 0, COLS - 1)); } }
    for (int b = 0; b < 4; b++) {
        bool on = g_vis && g_pm == S.moment && (g_bar & 3) == b; float x = CVX + b * 16 * e; g.up(x, y, 16 * e, 15); if (on) g.rect(x + 1, y + 1, 16 * e - 3, 12, NAVY);
        g.text(floorf(x + 8 * e), y + 4, 1, chordName(S, b).c_str(), on ? WHT : BLK, 1); for (int k = 1; k < 4; k++) g.rect(x + k * 4 * e, y + 10, 1, 4, on ? WHT : GRY);
    }
    // a smiley walks along the top as the playhead, hopping on every beat
    if (g_vis && g_pm == S.moment) { float hop = fabsf(sinf(fmodf(g_head, 4) / 4 * PI)) * 7; g.icon(floorf(CVX + g_col * e - 7), floorf(y - 1 - hop), IC_SMILEY); }
}

static void jam(int idx) {
    int inst = g_colr[0] < 0 ? I_KEYS : g_colr[0], r = tmin(ROWS - 1, HOMEROW[inst] + (isDrum(inst) ? idx - 4 : idx)); r = tmax(0, r);
    A.preview(inst, r, g_fx, 0.9f); jamAt[inst] = g_time; jamVal[inst] = r; jamFx[inst] = g_fx;
    if (g_rec && g_vis) { snapSoft(); S.cell[S.moment][(int)floorf(g_col + 0.5f) % COLS][r] = mkCell(inst, g_fx); }
}

// ------------------------------------------------------------------ frame
static Push g_push;
static void frame(float dt, float W, float H) {
    float ui = tmax(1.0f, floorf(tmin(W / 1200.0f, H / 680.0f)));
    g.v.clear(); g.s = ui; g.ox = g.oy = 0; LW = floorf(W / ui); LH = floorf(H / ui); MX = in.px / ui; MY = in.py / ui; hint = 0;
    float availW = LW - LEFTW - RIGHTW - 4, availH = LH - MENUH - PALH - STATH - 20 - 72; CELL = (int)clampf(tmin(floorf(availW / COLS), floorf(availH / ROWS)), 6, 64);
    CVX = floorf(LEFTW + (LW - LEFTW - RIGHTW - COLS * CELL) / 2); CVY = MENUH + 22;

    bool ctrl = keyDown(VK_CONTROL), shift = keyDown(VK_SHIFT);
    for (int kk : in.keys) {
        // jamming goes by where the key sits (its scan code), so the home row works the same on any keyboard layout
        int k = kk & 0xFFFF, sc = kk >> 16 & 0x1FF;
        if (k == VK_SPACE) play(!g_playing);
        if (ctrl && k == 'Z') { if (shift) doRedo(); else doUndo(); }
        if (ctrl && k == 'Y') doRedo();
        if (ctrl && k == 'C') copyCode();
        if (ctrl && k == 'V') pasteCode();
        if (ctrl && k == 'A') { g_tool = T_SELECT; Z.on = true; Z.x0 = Z.y0 = 0; Z.x1 = COLS - 1; Z.y1 = ROWS - 1; }
        if (!ctrl && k >= '0' && k <= '9') { g_colr[0] = (k - '0' + 9) % 10; newStamp(); }
        if (!ctrl && k == 'X') { std::swap(g_colr[0], g_colr[1]); newStamp(); }
        if (k == VK_OEM_4) g_size = tmax(1, g_size - 1); if (k == VK_OEM_6) g_size = tmin(9, g_size + 1);
        if (k == VK_DELETE && Z.on) { snap(); int x0, y0, x1, y1; selRect(x0, y0, x1, y1); for (int c = x0; c <= x1; c++) for (int r = y0; r <= y1; r++) S.cell[S.moment][c][r] = 0; }
        if (k == VK_F11) toggleFull();
        if (k == VK_TAB) { if (g_show) { g_show = false; g_showAuto = false; } else openShow(); }
        if (k == VK_ESCAPE) { if (g_show) { g_show = false; g_showAuto = false; } else Z.on = false; }
        if (!ctrl && sc >= 0x1E && sc <= 0x27) jam(sc - 0x1E); // A to ; on a US keyboard
    }
    in.keys.clear();
    if (!g_test) {
        int pm; bool ap; A.where(g_head, g_bar, ap, pm); g_vis = A.ok && ap && g_playing;
        g_pm = g_vis && pm >= 0 && pm < MOMENTS ? pm : S.moment;
        if (!g_vis || !S.chain) g_pin = false;
        if (g_vis && S.chain && !g_pin) S.moment = g_pm; // follow the chain, unless you've turned to a page to paint on it
    } else if (!g_pin) g_pm = S.moment;
    g_col = (g_bar & 3) * STEPS + g_head;

    // a WAV finishing: ding, confetti, and (if the show opened for it) back to the canvas a little later
    if (g_bouncing && g_job.done) {
        WaitForSingleObject(g_job.th, 2000); CloseHandle(g_job.th); g_bouncing = false; g_pressedAt = g_time;
        char m[160]; snprintf(m, sizeof m, g_job.ok ? "Saved %s (and a .mid)" : "Could not write %s", g_bounceName); say(m); confetti(640, 200, 120, 300);
        for (int k = 0; k < 3; k++) A.preview(I_BELL, 20 + k * 2, 0, 0.7f);
        if (g_showAuto) g_showExitAt = g_time + 3.2;
    }
    if (g_showExitAt > 0 && g_time > g_showExitAt) { g_showExitAt = -1; if (g_showAuto) { g_show = false; g_showAuto = false; } }

    updateParts(dt); updateBombs(dt);
    { float sc[8], lv; A.readScope(sc, 8, lv); g_level = damp(g_level, lv, 10, dt); }
    float beat = g_vis ? fmodf(g_head, 4.0f) / 4.0f : fmodf((float)g_time * 0.4f, 1.0f), block = 2 * ui;
    static bool wasShow; if (wasShow != g_show) { parts.clear(); wasShow = g_show; }

    if (g_show) {
        // the show is laid out on 1280 x 720 and scaled to fit
        g.s = tmin(W / 1280, H / 720); g.ox = floorf((W - 1280 * g.s) / 2); g.oy = floorf((H - 720 * g.s) / 2); MX = (in.px - g.ox) / g.s; MY = (in.py - g.oy) / g.s; block = tmax(2.0f, floorf(3 * g.s + 0.5f));
        drawShow(W, H);
        if (button(ID_MISC + 30, 1150, 16, 60, 24, "Back", false, 0)) { g_show = false; g_showAuto = false; }
        drawParts();
    } else {
        g.rect(LEFTW, MENUH, LW - LEFTW - RIGHTW, LH - MENUH - PALH - STATH, GRY);
        // the strip under the canvas: a little stage for the band
        float sy = CVY + ROWS * CELL + 4, sb = LH - PALH - STATH, sh = sb - sy, fy = sb - 9;
        g.rect(LEFTW, sy, LW - LEFTW - RIGHTW, sh, C(0.22f, 0.1f, 0.3f)); for (float x = LEFTW; x < LW - RIGHTW; x += 24) g.rect(x, sy, 12, sh, C(0.27f, 0.12f, 0.36f));
        g.rect(LEFTW, sb - 14, LW - LEFTW - RIGHTW, 14, C(0.72f, 0.45f, 0.2f)); g.rect(LEFTW, sb - 14, LW - LEFTW - RIGHTW, 1, C(0.95f, 0.7f, 0.4f)); for (float x = LEFTW + 40; x < LW - RIGHTW; x += 64) g.rect(x, sb - 13, 1, 13, C(0.45f, 0.26f, 0.1f));
        miniBand(LEFTW + 20, LW - RIGHTW - 20, fy, clampf((sh - 12) / 112, 0.5f, 1.3f), beat);
        g.rect(LEFTW, MENUH, LW - LEFTW - RIGHTW, sy - MENUH, GRY);
        float qx = g.ox, qy = g.oy; g.ox += floorf(sinf((float)g_time * 83) * g_shake * 5) * ui; g.oy += floorf(cosf((float)g_time * 71) * g_shake * 4) * ui;
        canvas(dt); g.ox = qx; g.oy = qy;
        leftPanel(); rightPanel(); paletteBar(); menuBar(); ruler();
        drawParts(); statusBar();
    }

    if (!in.ldown && !in.rdown) activeId = 0;
    in.lp = in.lr = in.rp = in.rr = false; in.wheel = 0;

    A.setSong(S); autosave();
    static const Col BACK[NPATH][2] = { { C(1, 0.75f, 0.35f), C(1, 0.55f, 0.55f) }, { C(0.3f, 0.75f, 0.75f), C(0.15f, 0.45f, 0.7f) }, { C(0.6f, 0.25f, 0.6f), C(0.3f, 0.12f, 0.45f) }, { C(0.1f, 0.15f, 0.5f), C(0.03f, 0.03f, 0.2f) }, { C(1, 0.6f, 0.85f), C(0.65f, 0.55f, 1) }, { C(0.35f, 0.5f, 0.3f), C(0.18f, 0.3f, 0.25f) }, { C(1, 0.9f, 0.5f), C(0.2f, 0.6f, 0.55f) } };
    Push& pc = g_push; memset(&pc, 0, sizeof pc); pc.res[0] = W; pc.res[1] = H; pc.res[2] = (float)fmod(g_time, 3600.0); pc.res[3] = g.s; Col a = BACK[S.path][0], b = BACK[S.path][1];
    pc.skyTop[0] = a.r; pc.skyTop[1] = a.g; pc.skyTop[2] = a.b; pc.skyBot[0] = b.r; pc.skyBot[1] = b.g; pc.skyBot[2] = b.b; pc.sun[0] = block; pc.sun[1] = clampf(g_level * 3, 0, 1) - 0.3f;
    if (!g_test) R.frame(g.v, pc);
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_QUERYENDSESSION: saveSong(); return TRUE;
    case WM_ENDSESSION: if (w) saveSong(); return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_GETMINMAXINFO: { MINMAXINFO* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = 1100; mm->ptMinTrackSize.y = 720; return 0; }
    case WM_MOUSEMOVE: in.px = (float)GET_X_LPARAM(l); in.py = (float)GET_Y_LPARAM(l); return 0;
    case WM_LBUTTONDOWN: SetCapture(h); in.ldown = true; in.lp = true; in.px = (float)GET_X_LPARAM(l); in.py = (float)GET_Y_LPARAM(l); return 0;
    case WM_LBUTTONUP: in.ldown = false; in.lr = true; if (!in.rdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: SetCapture(h); in.rdown = true; in.rp = true; return 0;
    case WM_RBUTTONUP: in.rdown = false; in.rr = true; if (!in.ldown) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.0f; return 0;
    case WM_KEYDOWN: if (!(l & (1 << 30)) || w == 'Z' || w == 'Y') in.keys.push_back((int)(w & 0xFFFF) | (int)(l >> 16 & 0x1FF) << 16); return 0;
    case WM_KILLFOCUS: in.ldown = in.rdown = false; in.lr = in.rr = true; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    g_test = strstr(cmd, "--selftest") != 0;
    SetProcessDPIAware();
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) *s = 0; }
    flushDenormals();
    if (g_test || !loadSong()) defaultSong();
    memcpy(&g_saved, &S, sizeof S); g_pm = S.moment; g_songReady = true;
    g_rng = g_test ? 4242 : (u32)GetTickCount() | 1; newStamp();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "ggmusic"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0);
    int k = tmax(1, tmin((int)(wa.right - wa.left) / 1280, (int)(wa.bottom - wa.top - 32) / 720)), cw = 1280 * k, ch = 720 * k;
    RECT r = { 0, 0, cw, ch }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    g_hwnd = CreateWindowA("ggmusic", "untitled - ggmusic", WS_OVERLAPPEDWINDOW, wa.left + tmax(0L, ((wa.right - wa.left) - ww) / 2), wa.top + tmax(0L, ((wa.bottom - wa.top) - wh) / 2), ww, wh, 0, 0, hi, 0);
    R.init(g_hwnd, hi);
    if (g_test) { selftest(); R.shutdown(); return 0; }
    A.start(S); A.setMoment(S.moment);
    if (!A.ok) say("No sound device found. You can paint, but not hear it.");
    ShowWindow(g_hwnd, SW_SHOW);
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg_; while (PeekMessageA(&msg_, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg_); DispatchMessageA(&msg_); }
        if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.1f); g_time += dt;
        if (IsIconic(g_hwnd)) { A.setSong(S); Sleep(16); continue; }
        RECT rc; GetClientRect(g_hwnd, &rc); frame(dt, (float)tmax(1L, rc.right), (float)tmax(1L, rc.bottom));
        if (R.dirty) Sleep(1);
    }
    if (g_bouncing) WaitForSingleObject(g_job.th, 15000);
    saveSong();
    R.shutdown(); A.stop();
    return 0;
}
