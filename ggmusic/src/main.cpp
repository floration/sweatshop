// ggmusic - a music toy shaped like a landscape tool. Plant instrument "seeds" as rings, drop beads on the rings, roll the
// sky ball for the mood, drag the sun for the key, pick a path for the chords. Raw Win32 + Vulkan + waveOut.
#include "base.h"
#include "render.h"
#include "synth.h"
#include "font_tubeway.h"
#include <windowsx.h>

static Renderer R;
static Audio A;
static HWND g_hwnd;
static bool g_quit;
static char g_dir[MAX_PATH];
static double g_time;

void fatal(const char* fmt, ...) {
    char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    MessageBoxA(0, b, "ggmusic", MB_ICONERROR); ExitProcess(1);
}

// ------------------------------------------------------------------ input
static struct Input { float px, py; bool ldown, rdown, lp, lr, rp, rr; float wheel; std::vector<int> keys; } in;

// ------------------------------------------------------------------ drawing (logical 1280x720 canvas, scaled to fit)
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
    void flat(float x, float y, float w, float h, Col top, Col bot) { raw(X(x + w / 2), Y(y + h / 2), 1, 0, w * s / 2, h * s / 2, 0, top, bot, C(0, 0, 0, 0), 0, 0, 0, 0); }
    void panel(float x, float y, float w, float h, float r, Col top, Col bot, Col rim, bool raised) {
        float hx = w * s / 2, hy = h * s / 2; Col c2 = rim; c2.a = raised ? 1.0f : 0.0f;
        raw(X(x + w / 2), Y(y + h / 2), 1, 0, hx, hy, 1.5f, top, bot, c2, 1, r * s, hx, hy);
    }
    void shadow(float x, float y, float w, float h, float r, float blur, float a) {
        float hx = w * s / 2, hy = h * s / 2, b = blur * s;
        raw(X(x + w / 2), Y(y + h / 2), 1, 0, hx, hy, b + 1, C(0, 0, 0, a), C(0, 0, 0, a), C(b, 0, 0, 0), 10, r * s, hx, hy);
    }
    void orb(float cx, float cy, float r, Col c, float emis = 0, Col g = C(0, 0, 0, 0), int paint = 0) { raw(X(cx), Y(cy), 1, 0, r * s, r * s, 1.5f, c, c, g, 2, emis, (float)paint, 0); }
    void ellipse(float cx, float cy, float rx, float ry, float rot, Col c, float emis = 0, Col g = C(0, 0, 0, 0), int paint = 0) {
        raw(X(cx), Y(cy), cosf(rot), sinf(rot), rx * s, ry * s, 1.5f, c, c, g, 2, emis, (float)paint, 0);
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { tube(x0, y0, x1, y1, w, c, 0.4f); }
    void arc(float cx, float cy, float r, float a0, float a1, float w, Col c) {
        int n = 8; float px = cx + cosf(a0) * r, py = cy + sinf(a0) * r;
        for (int i = 1; i <= n; i++) { float a = a0 + (a1 - a0) * i / n, x = cx + cosf(a) * r, y = cy + sinf(a) * r; line(px, py, x, y, w, c); px = x; py = y; }
    }
    // a googly eye: the pupil looks toward (lx, ly) in -1..1 and wobbles; blink squashes it shut
    void eye(float cx, float cy, float r, float lx, float ly, float blink) {
        if (blink > 0.5f) { line(cx - r * 0.8f, cy, cx + r * 0.8f, cy, r * 0.18f, C(0.08f, 0.06f, 0.1f)); return; }
        orb(cx, cy, r, C(0.97f, 0.97f, 0.95f));
        orb(cx + clampf(lx, -1, 1) * r * 0.42f, cy + clampf(ly, -1, 1) * r * 0.42f, r * 0.5f, C(0.05f, 0.04f, 0.08f));
    }
    void glow(float cx, float cy, float r, Col c) { raw(X(cx), Y(cy), 1, 0, r * s, r * s, 0, c, c, C(0, 0, 0, 0), 4, 0, 0, 0); }
    void groove(float cx, float cy, float ro, float ri, Col c, Col c2) { raw(X(cx), Y(cy), 1, 0, ro * s, ro * s, 1.5f, c, c, c2, 3, ri / ro, 0, 0); }
    void beam(float cx, float cy, float ro, float ri, float ang, Col c) { raw(X(cx), Y(cy), 1, 0, ro * s, ro * s, 0, c, c, C(0, 0, 0, 0), 9, ang, ri / ro, 0); }
    void tri(float cx, float cy, float r, Col c) { raw(X(cx), Y(cy), 1, 0, r * s, r * s, 1.5f, c, c, C(0, 0, 0, 0), 7, 0, 0, 0); }
    void ball(float cx, float cy, float r, Col c, Col grid, float yaw, float pitch) { raw(X(cx), Y(cy), 1, 0, r * s, r * s, 1.5f, c, c, grid, 6, yaw, pitch, 0); }
    void tube(float x0, float y0, float x1, float y1, float r, Col c, float shine) {
        float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy), ux = 1, uy = 0; if (L > 1e-4f) { ux = dx / L; uy = dy / L; }
        float hx = (L / 2 + r) * s, hy = r * s;
        raw(X((x0 + x1) / 2), Y((y0 + y1) / 2), ux, uy, hx, hy, 1.2f, c, c, C(0, 0, 0, shine), 8, r * s, hx, hy);
    }
    static float textW(const char* t, float p) { int n = (int)strlen(t); return n ? (n * 6 - 1) * p : 0; }
    // Tubeway: join the lit cells of each 5x7 glyph with rounded tubes
    void textRun(float x, float y, float p, const char* t, Col top, Col bot, float shine) {
        float r = p * 0.42f;
        for (int ci = 0; t[ci]; ci++, x += 6 * p) {
            const char* const* g = tubeGlyph(t[ci]); if (!g) continue;
            auto on = [&](int gx, int gy) { return gx >= 0 && gx < 5 && gy >= 0 && gy < 7 && g[gy][gx] == '#'; };
            for (int gy = 0; gy < 7; gy++) for (int gx = 0; gx < 5; gx++) {
                if (!on(gx, gy)) continue;
                float cx = x + (gx + 0.5f) * p, cy = y + (gy + 0.5f) * p; Col c = mixc(top, bot, gy / 6.0f); bool any = false;
                if (on(gx + 1, gy)) { tube(cx, cy, cx + p, cy, r, c, shine); any = true; }
                if (on(gx, gy + 1)) { tube(cx, cy, cx, cy + p, r, mixc(top, bot, (gy + 0.5f) / 6.0f), shine); any = true; }
                if (on(gx + 1, gy + 1) && !on(gx + 1, gy) && !on(gx, gy + 1)) { tube(cx, cy, cx + p, cy + p, r, c, shine); any = true; }
                if (on(gx - 1, gy + 1) && !on(gx - 1, gy) && !on(gx, gy + 1)) { tube(cx, cy, cx - p, cy + p, r, c, shine); any = true; }
                if (!any && !on(gx - 1, gy) && !on(gx, gy - 1) && !on(gx - 1, gy - 1) && !on(gx + 1, gy - 1)) tube(cx, cy, cx, cy, r, c, shine);
            }
        }
    }
    void text(float x, float y, float p, const char* t, Col c, int align = 0, bool shadowed = true) {
        float w = textW(t, p); if (align == 1) x -= w / 2; else if (align == 2) x -= w;
        if (shadowed) textRun(x + p * 0.45f, y + p * 0.6f, p, t, C(0, 0, 0, 0.45f * c.a), C(0, 0, 0, 0.45f * c.a), 0);
        Col top = C(tmin(1.0f, c.r * 1.12f + 0.08f), tmin(1.0f, c.g * 1.12f + 0.08f), tmin(1.0f, c.b * 1.12f + 0.08f), c.a);
        textRun(x, y, p, t, top, mul(c, 0.72f), 1);
    }
};
static Gfx g;
static float MX, MY;

// ------------------------------------------------------------------ the song
static Song S;
static std::vector<Song> undoS, redoS;
static double lastWheelSnap;
static void snap() { undoS.push_back(S); if (undoS.size() > 300) undoS.erase(undoS.begin()); redoS.clear(); }
static void snapSoft() { if (g_time - lastWheelSnap > 0.7) snap(); lastWheelSnap = g_time; }
static void doUndo() { if (undoS.empty()) return; redoS.push_back(S); S = undoS.back(); undoS.pop_back(); }
static void doRedo() { if (redoS.empty()) return; undoS.push_back(S); S = redoS.back(); redoS.pop_back(); }

static u32 g_rng = 0x2545F491u;
static float rf() { return rnd01(g_rng); }
static int ri(int n) { return rndi(g_rng, n); }

static void genPattern(Track& T, int m) {
    memset(T.on[m], 0, STEPS); memset(T.val[m], 0, STEPS);
    auto put = [&](int s, int v) { T.on[m][s & 15] = 1; T.val[m][s & 15] = (u8)v; };
    switch (T.inst) {
    case I_KICK: {
        static const int P[5][5] = { { 0, 4, 8, 12, -1 }, { 0, 6, 8, 10, -1 }, { 0, 3, 8, 11, -1 }, { 0, 8, 10, -1, -1 }, { 0, 7, 8, 14, -1 } };
        int k = ri(5); for (int i = 0; i < 5 && P[k][i] >= 0; i++) put(P[k][i], 3);
        if (rf() < 0.5f) { int s = 1 + ri(15); if (!T.on[m][s]) put(s, 1); }
        T.lastVal = 3; } break;
    case I_CLAP: put(4, 3); put(12, 3); if (rf() < 0.4f) put(15, 1); if (rf() < 0.3f) put(7, 1); T.lastVal = 3; break;
    case I_HAT: {
        int st = ri(3);
        for (int s = 0; s < 16; s++) {
            if (st == 0 && s % 4 == 2) put(s, 3);
            if (st == 1 && s % 2 == 0) put(s, s % 4 == 2 ? 3 : 1);
            if (st == 2) { if (s % 4 == 2) put(s, 3); else if (rf() < 0.35f) put(s, 1); }
        }
        T.lastVal = 2; } break;
    case I_BASS:
        for (int s = 0; s < 16; s++) {
            float p = s == 0 ? 1.0f : s % 4 == 0 ? 0.35f : s % 2 == 0 ? 0.28f : 0.16f;
            if (rf() < p) { float r = rf(); put(s, r < 0.55f ? 0 : r < 0.75f ? 4 : r < 0.9f ? 2 : 3); }
        }
        T.lastVal = 0; break;
    case I_KEYS: {
        static const int SP[7] = { 0, 3, 6, 8, 10, 13, 14 };
        int n = 3 + ri(2); for (int i = 0; i < n; i++) put(SP[ri(7)], 1 + ri(3));
        T.lastVal = 2; } break;
    case I_BELL: {
        int n = 4 + ri(3), v = 3 + ri(3);
        for (int i = 0; i < n; i++) { int s = ri(8) * 2 + (rf() < 0.25f ? 1 : 0); v = (int)clampf((float)(v + ri(5) - 2), 2, 7); put(s, v); }
        T.lastVal = 4; } break;
    case I_PAD: put(0, ri(3)); if (rf() < 0.5f) put(8, ri(3) + 1); T.lastVal = 0; break;
    case I_PLUCK: {
        static const int ARP[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
        int off = ri(8), every = rf() < 0.6f ? 2 : 3;
        for (int s = 0, k = 0; s < 16; s += every, k++) if (rf() > 0.15f) put(s, ARP[(k + off) % 8]);
        T.lastVal = 2; } break;
    case I_VOX: put(0, ri(3)); if (rf() < 0.6f) put(8 + (rf() < 0.3f ? 2 : 0), ri(3)); T.lastVal = 1; break;
    case I_SHAKER:
        for (int s = 0; s < 16; s++) { if (s % 2 == 1) put(s, s % 4 == 3 ? 2 : 1); else if (rf() < 0.3f) put(s, 1); }
        T.lastVal = 2; break;
    }
}
static void addTrack(int inst) {
    if (S.ntr >= MAXTR) return;
    Track& T = S.tr[S.ntr++]; memset(&T, 0, sizeof T); T.inst = inst; T.vol = 0.8f; T.tone = 0.5f;
    for (int m = 0; m < MOMENTS; m++) if (m == S.moment || momentUsed(S, m)) genPattern(T, m);
}
static void defaultSong() {
    memset(&S, 0, sizeof S); S.magic = SONG_MAGIC; S.bpm = 88; S.key = 9; S.path = 2; S.swing = 0.2f; S.warm = 0.5f; S.space = 0.55f; S.master = 0.8f; S.dust = 0.15f;
    g_rng = 7777; int ins[6] = { I_KICK, I_CLAP, I_HAT, I_BASS, I_KEYS, I_PAD }; for (int i = 0; i < 6; i++) addTrack(ins[i]);
    g_rng = (u32)GetTickCount() | 1;
}
static void savePath(char* out, const char* name) { snprintf(out, MAX_PATH, "%s\\%s", g_dir, name); }
static void saveSong() { char p[MAX_PATH]; savePath(p, "ggmusic.sav"); FILE* f = fopen(p, "wb"); if (!f) return; fwrite(&S, sizeof S, 1, f); fclose(f); }
// the first version's save had one bead layout per ring and no dust
struct TrackV1 { int inst, muted; float vol, tone; u8 on[STEPS], val[STEPS]; int lastVal; };
struct SongV1 { u32 magic; int ntr; TrackV1 tr[MAXTR]; int bpm, key, path; float swing, warm, space, master; };
// the second added moments, loose and dust, but no paints
struct TrackV2 { int inst, muted; float vol, tone, loose; u8 on[MOMENTS][STEPS], val[MOMENTS][STEPS]; int lastVal; };
struct SongV2 { u32 magic; int ntr; TrackV2 tr[MAXTR]; int bpm, key, path; float swing, warm, space, master, dust; int moment, chain; };
static bool loadSong() {
    char p[MAX_PATH]; savePath(p, "ggmusic.sav"); FILE* f = fopen(p, "rb"); if (!f) return false;
    std::vector<u8> d; u8 b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f);
    Song t; memset(&t, 0, sizeof t);
    if (d.size() == sizeof(Song)) memcpy(&t, d.data(), sizeof t);
    else if (d.size() == sizeof(SongV2)) {
        SongV2 o; memcpy(&o, d.data(), sizeof o); if (o.magic != 0x324D4747u) return false;
        t.magic = SONG_MAGIC; t.ntr = o.ntr; t.bpm = o.bpm; t.key = o.key; t.path = o.path; t.swing = o.swing; t.warm = o.warm; t.space = o.space; t.master = o.master;
        t.dust = o.dust; t.moment = o.moment; t.chain = o.chain;
        for (int i = 0; i < MAXTR; i++) { Track& T = t.tr[i]; const TrackV2& U = o.tr[i]; T.inst = U.inst; T.muted = U.muted; T.vol = U.vol; T.tone = U.tone; T.loose = U.loose; T.lastVal = U.lastVal; memcpy(T.on, U.on, sizeof T.on); memcpy(T.val, U.val, sizeof T.val); }
    }
    else if (d.size() == sizeof(SongV1)) {
        SongV1 o; memcpy(&o, d.data(), sizeof o); if (o.magic != 0x314D4747u) return false;
        t.magic = SONG_MAGIC; t.ntr = o.ntr; t.bpm = o.bpm; t.key = o.key; t.path = o.path; t.swing = o.swing; t.warm = o.warm; t.space = o.space; t.master = o.master;
        for (int i = 0; i < MAXTR; i++) { Track& T = t.tr[i]; const TrackV1& U = o.tr[i]; T.inst = U.inst; T.muted = U.muted; T.vol = U.vol; T.tone = U.tone; T.lastVal = U.lastVal; memcpy(T.on[0], U.on, STEPS); memcpy(T.val[0], U.val, STEPS); }
    } else return false;
    if (t.magic != SONG_MAGIC || t.ntr < 0 || t.ntr > MAXTR || t.path < 0 || t.path > 5 || t.key < 0 || t.key > 11 || t.bpm < 40 || t.bpm > 220 || t.moment < 0 || t.moment >= MOMENTS) return false;
    for (int i = 0; i < t.ntr; i++) if (t.tr[i].inst < 0 || t.tr[i].inst >= I_COUNT) return false;
    for (int i = 0; i < MAXTR; i++) if (t.tr[i].paint < 0 || t.tr[i].paint >= 8) t.tr[i].paint = 0;
    S = t; return true;
}

// ------------------------------------------------------------------ widgets
static int activeId;
static const char* hint;
static char msg[160]; static double msgUntil;
static void say(const char* m) { snprintf(msg, sizeof msg, "%s", m); msgUntil = g_time + 3.5; }

static const Col ICOL[I_COUNT] = { C(1.0f, 0.45f, 0.32f), C(1.0f, 0.52f, 0.78f), C(1.0f, 0.88f, 0.48f), C(0.62f, 0.48f, 1.0f),
                                   C(0.35f, 0.9f, 0.85f), C(0.5f, 0.76f, 1.0f), C(0.6f, 0.95f, 0.58f), C(1.0f, 0.7f, 0.35f),
                                   C(0.95f, 0.62f, 1.0f), C(0.82f, 0.95f, 0.62f) };
static const char* PAINTNAME[8] = { "PLAIN", "RAINBOW", "FIRE", "PLASMA", "SPARKLE", "CHROME", "DISCO", "CANDY" };
static const Col PANEL_T = C(0.17f, 0.18f, 0.23f, 0.78f), PANEL_B = C(0.08f, 0.085f, 0.11f, 0.84f), RIM = C(0.55f, 0.62f, 0.8f);
static const Col TXT = C(0.9f, 0.92f, 0.97f), TXT_DIM = C(0.58f, 0.61f, 0.7f), ACCENT = C(1.0f, 0.78f, 0.42f);

static bool over(float x, float y, float w, float h) { return MX >= x && MX < x + w && MY >= y && MY < y + h; }
static bool overC(float cx, float cy, float r) { float dx = MX - cx, dy = MY - cy; return dx * dx + dy * dy <= r * r; }
static bool free_(int id) { return activeId == 0 || activeId == id; }

static void bigPanel(float x, float y, float w, float h) { g.shadow(x + 3, y + 6, w, h, 18, 12, 0.5f); g.panel(x, y, w, h, 18, PANEL_T, PANEL_B, RIM, true); }

static bool button(int id, float x, float y, float w, float h, const char* label, bool lit, const char* tip, Col litCol = ACCENT) {
    bool hov = over(x, y, w, h) && free_(id);
    if (hov && tip) hint = tip;
    if (hov && in.lp) activeId = id;
    bool held = activeId == id && in.ldown && hov, click = activeId == id && in.lr && hov;
    Col top = lit ? litCol : hov ? C(0.34f, 0.36f, 0.44f) : C(0.25f, 0.26f, 0.32f);
    Col bot = lit ? mul(litCol, 0.55f) : C(0.12f, 0.125f, 0.16f);
    if (held) top = mul(top, 0.85f);
    g.shadow(x + 1, y + 2, w, h, h * 0.5f, 4, 0.35f);
    g.panel(x, y, w, h, h * 0.5f, top, bot, lit ? C(1, 1, 1) : RIM, !held);
    float p = h >= 30 ? 2.3f : 2.0f;
    g.text(x + w / 2, y + h / 2 - 3.5f * p + (held ? 1 : 0), p, label, lit ? C(0.14f, 0.11f, 0.08f) : TXT, 1, !lit);
    return click;
}

static bool slider(int id, float x, float y, float w, float& v, float lo, float hi, const char* label, const char* val, const char* tip, Col kc) {
    bool hov = over(x - 10, y - 12, w + 20, 24) && free_(id), ch = false;
    if (hov && tip) hint = tip;
    if (hov && in.lp) { activeId = id; snap(); }
    if (activeId == id && in.ldown) { float nv = lo + clampf((MX - x) / w, 0, 1) * (hi - lo); if (nv != v) { v = nv; ch = true; } }
    if (hov && activeId == 0 && in.wheel != 0) { snapSoft(); v = clampf(v + in.wheel * (hi - lo) * 0.04f, lo, hi); ch = true; }
    float k = clampf((v - lo) / (hi - lo), 0, 1);
    g.text(x, y - 21, 1.8f, label, TXT_DIM); if (val) g.text(x + w, y - 21, 1.8f, val, TXT, 2);
    g.panel(x - 6, y - 5, w + 12, 10, 5, C(0.05f, 0.055f, 0.07f), C(0.1f, 0.1f, 0.13f), RIM, false);
    if (k > 0.01f) g.panel(x - 4, y - 3, k * w + 8, 6, 3, mul(kc, 0.9f), mul(kc, 0.5f), kc, true);
    bool act = activeId == id;
    if (act || hov) g.glow(x + k * w, y, 22, alpha(kc, 0.35f));
    g.orb(x + k * w, y, act ? 9.5f : 8.5f, C(0.86f, 0.88f, 0.93f), 0.15f, kc);
    return ch;
}

// ------------------------------------------------------------------ the rings
static const float HUBX = 640, HUBY = 384, RIN = 96, ROUT = 294;
static float ringR[MAXTR], ringW[MAXTR], rowFlash[MAXTR];
static void ringTargets(float* r0, float* w) { int n = tmax(S.ntr, 1); float bw = tmin(50.0f, (ROUT - RIN) / n); for (int i = 0; i < MAXTR; i++) { r0[i] = RIN + i * bw; w[i] = i < S.ntr ? bw : 0; } }
static float cellAng(float s) { return -PI / 2 + s * (2 * PI / STEPS); }

enum { GM_NONE, GM_PAINT, GM_BEAD, GM_ADJ, GM_ERASE, GM_ROT };
static struct Gest { int mode, tr, cell, startVal, rotDone; float sy, lastAng, rotAcc; } G;
enum { ID_STAGE = 1, ID_BALL, ID_SUN, ID_PLAY, ID_SEED = 100, ID_ROW = 200, ID_PATH = 400, ID_MISC = 500, ID_MOM = 600 };
static int g_focus;
static void rotateRing(Track& T, int m, int k) {
    u8 on[STEPS], val[STEPS]; memcpy(on, T.on[m], STEPS); memcpy(val, T.val[m], STEPS);
    for (int s = 0; s < STEPS; s++) { int d = ((s + k) % STEPS + STEPS) % STEPS; T.on[m][d] = on[s]; T.val[m][d] = val[s]; }
}

static void mouseRing(int& tr, int& cell) {
    float dx = MX - HUBX, dy = MY - HUBY, d = sqrtf(dx * dx + dy * dy); tr = -1;
    for (int i = 0; i < S.ntr; i++) if (d >= ringR[i] && d < ringR[i] + ringW[i]) tr = i;
    float a = atan2f(dy, dx) + PI / 2; if (a < 0) a += 2 * PI; cell = ((int)floorf(a / (2 * PI / STEPS) + 0.5f)) % STEPS;
}
static int maxVal(int inst) { return isDrum(inst) ? 4 : 7; }
static void preview(const Track& T, int val) { A.preview(T.inst, val, T.vol, T.tone); }

static bool g_playing, g_vis, g_bombArmed; static float g_head, g_level; static int g_bar;

static void beadGeom(int i, int s, int val, float& x, float& y, float& r) {
    const Track& T = S.tr[i]; float r0 = ringR[i], w = ringW[i];
    float rm = r0 + w * 0.5f, arc = rm * (2 * PI / STEPS), br = tmin(w * 0.32f, arc * 0.4f), rp;
    if (isDrum(T.inst)) { rp = rm; r = br * (0.55f + 0.16f * val); } else { rp = r0 + w * (0.24f + 0.52f * val / 7.0f); r = br * 0.8f; }
    float a = cellAng((float)s); x = HUBX + cosf(a) * rp; y = HUBY + sinf(a) * rp;
}
static Col beadCol(int inst, int val) { return isDrum(inst) ? ICOL[inst] : mixc(ICOL[inst], C(1, 1, 1), val / 7.0f * 0.5f); }
static float litOf(int s) { if (!g_vis) return 0; float e = g_head - s; if (e < 0) e += STEPS; return e < 1.6f ? 1 - e / 1.6f : 0; }

static void stage(float dt) {
    float tr0[MAXTR], tw[MAXTR]; ringTargets(tr0, tw);
    for (int i = 0; i < MAXTR; i++) { ringR[i] = damp(ringR[i], tr0[i], 12, dt); ringW[i] = damp(ringW[i], tw[i], 12, dt); }
    int htr, hcell; mouseRing(htr, hcell);
    bool overStage = overC(HUBX, HUBY, ROUT + 4) && !overC(HUBX, HUBY, RIN - 2);

    // ---- interaction
    const int M = S.moment;
    bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    float mang = atan2f(MY - HUBY, MX - HUBX);
    if (activeId == 0 && htr >= 0 && overStage && !g_bombArmed) {
        Track& T = S.tr[htr]; bool drum = isDrum(T.inst);
        hint = shift ? "SHIFT-DRAG ROUND TO SPIN THE WHOLE RING"
             : T.on[M][hcell] ? (drum ? "DRAG A BEAD UP OR DOWN TO HIT HARDER - CLICK IT TO LIFT IT OFF - RIGHT DRAG ERASES"
                                      : "DRAG A BEAD UP OR DOWN (OR SCROLL) TO BEND ITS NOTE - CLICK IT TO LIFT IT OFF")
                              : "CLICK TO DROP A BEAD - SWEEP ROUND TO DROP A TRAIL - SHIFT-DRAG SPINS THE RING";
        if (in.lp) {
            activeId = ID_STAGE; snap(); G.tr = htr; G.cell = hcell; g_focus = htr;
            if (shift) { G.mode = GM_ROT; G.lastAng = mang; G.rotAcc = 0; G.rotDone = 0; }
            else if (!T.on[M][hcell]) { T.on[M][hcell] = 1; T.val[M][hcell] = (u8)T.lastVal; preview(T, T.lastVal); G.mode = GM_PAINT; }
            else { G.mode = GM_BEAD; G.startVal = T.val[M][hcell]; G.sy = MY; }
        } else if (in.rp) { activeId = ID_STAGE; snap(); G.mode = GM_ERASE; T.on[M][hcell] = 0; }
        else if (in.wheel != 0 && T.on[M][hcell]) {
            int nv = (int)clampf((float)(T.val[M][hcell] + (in.wheel > 0 ? 1 : -1)), drum ? 1.0f : 0.0f, (float)maxVal(T.inst));
            if (nv != T.val[M][hcell]) { snapSoft(); T.val[M][hcell] = (u8)nv; T.lastVal = nv; preview(T, nv); }
        }
    }
    if (activeId == ID_STAGE && G.tr < S.ntr) {
        Track& T = S.tr[G.tr]; bool drum = isDrum(T.inst);
        if (G.mode == GM_PAINT && in.ldown) {
            float a = mang + PI / 2; if (a < 0) a += 2 * PI; int c = ((int)floorf(a / (2 * PI / STEPS) + 0.5f)) % STEPS;
            if (c != G.cell) {
                int fwd = (c - G.cell + STEPS) % STEPS, dir = fwd <= STEPS / 2 ? 1 : -1, n = dir > 0 ? fwd : STEPS - fwd; bool added = false;
                for (int k = 1; k <= n; k++) { int s = (G.cell + dir * k + STEPS) % STEPS; if (!T.on[M][s]) { T.on[M][s] = 1; T.val[M][s] = (u8)T.lastVal; added = true; } }
                if (added) preview(T, T.lastVal); G.cell = c;
            }
        }
        if (G.mode == GM_ROT && in.ldown) {
            float d = mang - G.lastAng; if (d > PI) d -= 2 * PI; if (d < -PI) d += 2 * PI; G.lastAng = mang; G.rotAcc += d;
            int want = (int)floorf(G.rotAcc / (2 * PI / STEPS) + 0.5f);
            if (want != G.rotDone) { rotateRing(T, M, want - G.rotDone); G.rotDone = want; A.preview(I_HAT, 1, 0.3f, 0.2f); }
            hint = "SPINNING - LET GO WHEN IT GROOVES";
        }
        if (G.mode == GM_BEAD && in.ldown && fabsf(MY - G.sy) > 4) G.mode = GM_ADJ;
        if (G.mode == GM_ADJ && in.ldown) {
            float per = drum ? 16.0f : 11.0f;
            int nv = (int)clampf(G.startVal + floorf((G.sy - MY) / per + 0.5f), drum ? 1.0f : 0.0f, (float)maxVal(T.inst));
            if (nv != T.val[M][G.cell]) { T.val[M][G.cell] = (u8)nv; T.lastVal = nv; preview(T, nv); }
            hint = drum ? "UP FOR A HARDER HIT" : "UP FOR HIGHER - THE NOTE ALWAYS STAYS IN THE CHORD";
        }
        if (G.mode == GM_ERASE && in.rdown && htr >= 0) S.tr[htr].on[M][hcell] = 0;
        if (in.lr && G.mode == GM_BEAD) T.on[M][G.cell] = 0;
        if ((in.lr && G.mode != GM_ERASE) || (in.rr && G.mode == GM_ERASE)) G.mode = GM_NONE;
    }

    // ---- drawing
    g.shadow(HUBX - ROUT - 6, HUBY - ROUT - 2, (ROUT + 6) * 2, (ROUT + 6) * 2, ROUT + 6, 22, 0.45f);
    g.groove(HUBX, HUBY, ROUT + 10, RIN - 8, C(0.1f, 0.11f, 0.14f, 0.82f), C(0.2f, 0.22f, 0.3f));
    for (int i = 0; i < S.ntr; i++) {
        const Track& T = S.tr[i]; float r0 = ringR[i], w = ringW[i]; if (w < 2) continue;
        Col ic = ICOL[T.inst]; float dim = T.muted ? 0.35f : 1.0f, fk = i == g_focus ? 1.6f : 1.0f;
        g.groove(HUBX, HUBY, r0 + w - 1.5f, r0 + 1.5f, C(ic.r * 0.16f * dim * fk + 0.04f, ic.g * 0.16f * dim * fk + 0.04f, ic.b * 0.16f * dim * fk + 0.05f, 0.95f), mul(ic, 0.6f * dim * fk));
        for (int s = 0; s < STEPS; s++) {
            float a = cellAng((float)s), rm = r0 + w * 0.5f;
            g.orb(HUBX + cosf(a) * rm, HUBY + sinf(a) * rm, s % 4 == 0 ? 2.6f : 1.8f, s % 4 == 0 ? C(0.3f, 0.32f, 0.4f) : C(0.18f, 0.19f, 0.24f));
        }
    }
    if (g_vis) g.beam(HUBX, HUBY, ROUT + 8, RIN - 6, cellAng(g_head), C(1.0f, 0.93f, 0.78f, 0.28f));
    for (int i = 0; i < MAXTR; i++) rowFlash[i] = 0;
    for (int i = 0; i < S.ntr; i++) {
        const Track& T = S.tr[i]; if (ringW[i] < 4) continue;
        for (int s = 0; s < STEPS; s++) {
            if (!T.on[M][s]) continue;
            float x, y, r; beadGeom(i, s, T.val[M][s], x, y, r); Col c = beadCol(T.inst, T.val[M][s]);
            float lit = T.muted ? 0 : litOf(s); rowFlash[i] = tmax(rowFlash[i], lit);
            if (T.muted) c = mixc(c, C(0.3f, 0.3f, 0.35f), 0.7f);
            if (lit > 0) g.glow(x, y, r * 4.5f, alpha(c, 0.9f * lit));
            g.orb(x, y + 1.5f, r, C(0, 0, 0, 0.35f));
            g.orb(x, y, r * (1 + 0.25f * lit), c, 0.55f * lit, mixc(c, C(1, 1, 1), 0.5f), T.muted ? 0 : T.paint);
        }
    }
    // ghost bead under the cursor
    if (activeId == 0 && htr >= 0 && overStage && !shift && !g_bombArmed && !S.tr[htr].on[M][hcell]) {
        const Track& T = S.tr[htr]; float x, y, r; beadGeom(htr, hcell, T.lastVal, x, y, r); g.orb(x, y, r, alpha(beadCol(T.inst, T.lastVal), 0.4f));
    }
    // the hub: current chord
    float pulse = g_vis ?powf(1 - fmodf(g_head, 4.0f) / 4.0f, 3.0f) : 0;
    Col keyc = hsv(S.key / 12.0f + 0.55f, 0.5f, 0.35f);
    g.glow(HUBX, HUBY, RIN * 1.4f, alpha(hsv(S.key / 12.0f + 0.08f, 0.6f, 1.0f), 0.12f + 0.3f * pulse));
    g.orb(HUBX, HUBY, RIN - 16, keyc, 0.25f, mul(keyc, 0.6f));
    // the halo: what's coming out of the speakers, wrapped round the hub
    {
        float sc[128], lv; A.readScope(sc, 128, lv); g_level = damp(g_level, lv, 10, 1 / 60.0f); Col hc = hsv(S.key / 12.0f + 0.08f, 0.45f, 1.0f); hc.a = 0.55f + 0.45f * clampf(lv * 4, 0, 1);
        float px = 0, py = 0, fx = 0, fy = 0;
        for (int k = 0; k <= 128; k++) {
            float a = k / 128.0f * 2 * PI - PI / 2, r = RIN - 9 + clampf(sc[k % 128] * 26, -8, 8);
            float x = HUBX + cosf(a) * r, y = HUBY + sinf(a) * r;
            if (k == 0) { fx = x; fy = y; } else g.tube(px, py, k == 128 ? fx : x, k == 128 ? fy : y, 1.1f, hc, 0.5f);
            px = x; py = y;
        }
    }
    int cb = g_vis ? g_bar & 3 : 0;
    {
        float blink = fmodf((float)g_time * 0.27f, 1.0f) > 0.965f ? 1.0f : 0.0f, ey = HUBY - 48 - pulse * 3;
        float lx = clampf((MX - HUBX) / 220, -1, 1), ly = clampf((MY - ey) / 220, -1, 1);
        g.eye(HUBX - 15, ey, 8, lx, ly, blink); g.eye(HUBX + 15, ey, 8, lx, ly, blink);
    }
    std::string cn = chordName(S, cb);
    g.text(HUBX, HUBY - 22, cn.size() > 4 ? 3.0f : 4.2f, cn.c_str(), C(1, 0.96f, 0.88f), 1);
    for (int k = 0; k < 4; k++) { bool on = k == cb; g.orb(HUBX - 21 + k * 14, HUBY + 26, on ? 4.5f : 3.2f, on ? ACCENT : C(0.3f, 0.32f, 0.4f), on ? 0.5f : 0, ACCENT); }
    g.text(HUBX, HUBY + 40, 1.8f, PATHS[S.path].name, TXT_DIM, 1);
}

#include "show.h"

// ------------------------------------------------------------------ panels
static void topBar() {
    bigPanel(8, 8, 1264, 64);
    g.text(26, 22, 3.4f, "GGMUSIC", ACCENT);
    g.text(27, 51, 1.6f, "GROW A SONG", TXT_DIM);
    g.text(255, 18, 1.6f, "SEEDS", TXT_DIM);
    for (int i = 0; i < I_COUNT; i++) {
        float x = 324 + i * 68, y = 32; bool hov = overC(x, y, 20) && free_(ID_SEED + i);
        static char tip[I_COUNT][64]; snprintf(tip[i], 64, "PLANT A %s RING", INAME[i]);
        if (hov) { hint = S.ntr < MAXTR ? tip[i] : "SIX RINGS AT MOST - LIFT ONE OFF WITH ITS X FIRST"; if (in.lp) activeId = ID_SEED + i; }
        if (hov && in.lr && activeId == ID_SEED + i) {
            if (S.ntr < MAXTR) {
                snap(); addTrack(i); int k = S.ntr - 1; float t0[MAXTR], w0[MAXTR]; ringTargets(t0, w0); ringR[k] = ROUT; ringW[k] = 0;
                const Track& T = S.tr[k]; preview(T, T.lastVal); say(tip[i]); g_focus = k;
            } else say("SIX RINGS AT MOST - LIFT ONE OFF WITH ITS X FIRST");
        }
        float wob = hov ? 1.15f : 1.0f;
        if (hov) g.glow(x, y, 46, alpha(ICOL[i], 0.4f));
        g.orb(x, y + 2, 15 * wob, C(0, 0, 0, 0.35f));
        g.orb(x, y, 15 * wob, ICOL[i], hov ? 0.2f : 0.0f, C(1, 1, 1));
        g.text(x, 52, 1.7f, INAME[i], hov ? TXT : TXT_DIM, 1);
    }
    {
        bool bh = overC(982, 34, 20) && free_(ID_MISC + 40);
        if (bh) { hint = g_bombArmed ? "PUT THE BOMB BACK" : "PICK UP A BOMB, THEN CLICK ON THE RINGS TO DROP IT - IT SCATTERS THE BEADS IT HITS"; if (in.lp) activeId = ID_MISC + 40; }
        if (bh && in.lr && activeId == ID_MISC + 40) g_bombArmed = !g_bombArmed;
        if (bh || g_bombArmed) g.glow(982, 34, 44, C(1, 0.5f, 0.2f, 0.35f));
        if (!g_bombArmed) drawBomb(982, 36, 0.3f, 1.0f); else g.text(982, 30, 1.6f, "...", TXT_DIM, 1);
        g.text(982, 52, 1.7f, "BOMB", bh ? TXT : TXT_DIM, 1);
        if (button(ID_MISC + 41, 1012, 22, 76, 26, "SHOW", g_show, "WATCH THE BAND PLAY YOUR SONG (TAB)")) { g_show = true; g_showAuto = false; if (!g_playing) { g_playing = true; A.setPlay(true); } }
    }
    bool hov = overC(1228, 40, 25) && free_(ID_PLAY);
    if (hov) { hint = g_playing ? "STOP (SPACE)" : "PLAY (SPACE)"; if (in.lp) activeId = ID_PLAY; if (in.lr && activeId == ID_PLAY) { g_playing = !g_playing; A.setPlay(g_playing); } }
    float inv = g_playing ? 0 : 0.5f + 0.5f * sinf((float)g_time * 3);
    g.glow(1228, 40, 60, alpha(ACCENT, 0.15f + 0.25f * inv + (hov ? 0.2f : 0)));
    g.orb(1228, 42, 24, C(0, 0, 0, 0.4f));
    g.orb(1228, 40, 24, g_playing ? C(0.95f, 0.55f, 0.35f) : C(0.95f, 0.75f, 0.4f), 0.1f, C(1, 1, 1));
    if (g_playing) g.panel(1219, 31, 18, 18, 3, C(0.2f, 0.1f, 0.06f), C(0.15f, 0.08f, 0.05f), C(0, 0, 0), false);
    else g.tri(1230, 40, 13, C(0.2f, 0.12f, 0.06f));
    char b[32]; snprintf(b, sizeof b, "%d BPM", S.bpm); g.text(1192, 26, 2.0f, b, TXT, 2);
    snprintf(b, sizeof b, "KEY %s", NOTENAME[S.key]); g.text(1192, 44, 2.0f, b, TXT_DIM, 2);
}

static void leftPanel() {
    bigPanel(8, 80, 292, 610);
    g.text(24, 94, 2.2f, "RINGS", TXT);
    g.text(284, 96, 1.6f, "INSIDE TO OUT", TXT_DIM, 2);
    int removeAt = -1;
    for (int i = 0; i < MAXTR; i++) {
        float y = 118 + i * 94;
        if (i >= S.ntr) {
            g.panel(18, y, 272, 84, 14, C(0.06f, 0.065f, 0.08f, 0.6f), C(0.09f, 0.095f, 0.12f, 0.6f), RIM, false);
            if (i == S.ntr) g.text(154, y + 36, 1.8f, "PLANT A SEED FROM THE TOP", TXT_DIM, 1);
            continue;
        }
        Track& T = S.tr[i]; Col ic = ICOL[T.inst]; int id = ID_ROW + i * 10; bool foc = i == g_focus;
        if (foc) g.glow(154, y + 42, 190, alpha(ic, 0.18f));
        g.panel(18, y, 272, 84, 14, C(0.12f + ic.r * (foc ? 0.16f : 0.08f), 0.12f + ic.g * (foc ? 0.16f : 0.08f), 0.15f + ic.b * (foc ? 0.16f : 0.08f), 0.9f), C(0.07f, 0.075f, 0.1f, 0.9f), foc ? C(1, 1, 1) : ic, true);
        bool hov = overC(46, y + 30, 20) && free_(id);
        if (hov) { hint = T.muted ? "WAKE THIS RING (OR PRESS ITS NUMBER)" : "HUSH THIS RING (OR PRESS ITS NUMBER)"; if (in.lp) activeId = id; if (in.lr && activeId == id) { snap(); T.muted ^= 1; } }
        float fl = rowFlash[i];
        if (fl > 0) g.glow(46, y + 30, 50, alpha(ic, 0.5f * fl));
        g.orb(46, y + 32, 18, C(0, 0, 0, 0.35f));
        g.orb(46, y + 30, 18 * (1 + 0.12f * fl), T.muted ? C(0.25f, 0.26f, 0.3f) : ic, T.muted ? 0 : 0.35f * fl, C(1, 1, 1), T.muted ? 0 : T.paint);
        {
            bool ph = overC(190, y + 23, 12) && free_(id + 7);
            static char ptip[8][96];
            snprintf(ptip[T.paint], 96, "PAINT: %s - CLICK FOR THE NEXT, RIGHT CLICK FOR THE ONE BEFORE", PAINTNAME[T.paint]);
            if (ph) { hint = ptip[T.paint]; if (in.lp) activeId = id + 7; if (in.rp) { snap(); T.paint = (T.paint + 7) % 8; } }
            if (ph && in.lr && activeId == id + 7) { snap(); T.paint = (T.paint + 1) % 8; }
            g.panel(178, y + 11, 24, 24, 12, C(0.05f, 0.05f, 0.07f), C(0.1f, 0.1f, 0.13f), RIM, false);
            if (T.paint) g.orb(190, y + 23, ph ? 10 : 9, ic, 0, C(0, 0, 0, 0), T.paint);
            else { g.orb(190, y + 23, ph ? 10 : 9, C(0.95f, 0.95f, 0.95f)); g.line(184, y + 29, 196, y + 17, 1.3f, C(0.9f, 0.15f, 0.15f)); }
        }
        char nb[8]; snprintf(nb, sizeof nb, "%d", i + 1); g.text(46, y + 54, 1.6f, nb, TXT_DIM, 1);
        g.text(76, y + 14, 2.5f, INAME[T.inst], T.muted ? TXT_DIM : TXT);
        if (foc) g.text(76, y + 33, 1.5f, "ON THE KEYS", ACCENT);
        if (button(id + 1, 214, y + 10, 34, 26, "?", false, "DREAM UP A NEW PATTERN FOR THIS RING")) { snap(); genPattern(T, S.moment); preview(T, T.lastVal); }
        if (button(id + 2, 252, y + 10, 30, 26, "X", false, "LIFT THIS RING OFF")) removeAt = i;
        slider(id + 3, 82, y + 66, 50, T.vol, 0, 1, "LOUD", 0, "HOW LOUD THIS RING IS", ic);
        if (slider(id + 4, 152, y + 66, 50, T.tone, 0, 1, "GLOW", 0, "DARK AND ROUND, OR BRIGHT AND SHARP", ic) && in.lp) preview(T, T.lastVal);
        slider(id + 5, 224, y + 66, 54, T.loose, 0, 1, "LOOSE", 0, "LET THIS RING WANDER - SKIPPED BEADS, SLIPPED NOTES, HUMAN TIMING", ic);
        if (over(18, y, 272, 84) && in.lp && activeId == 0) { activeId = id + 6; g_focus = i; }
        if (over(18, y, 272, 84) && activeId == 0 && !hint) hint = "CLICK A RING'S ROW TO PUT IT ON THE KEYS (A TO ;)";
    }
    if (removeAt >= 0) {
        snap(); for (int k = removeAt; k < S.ntr - 1; k++) { S.tr[k] = S.tr[k + 1]; ringR[k] = ringR[k + 1]; ringW[k] = ringW[k + 1]; } S.ntr--;
        say("RING LIFTED - CTRL+Z PUTS IT BACK");
    }
}

static float ballYaw = 0.6f, ballPitch = -0.4f;
static void rightPanel() {
    bigPanel(980, 80, 292, 610);
    g.text(996, 94, 2.2f, "SKY", TXT);
    // the mood trackball
    float bx = 1074, by = 184, br = 54;
    bool hov = overC(bx, by, br + 4) && free_(ID_BALL);
    if (hov) { hint = "ROLL THE SKY BALL - SIDEWAYS FOR GLOW (DIM TO LIT), UP AND DOWN FOR SPACE (NEAR TO FAR)"; if (in.lp) { activeId = ID_BALL; snap(); } }
    static float lx, ly;
    if (activeId == ID_BALL && in.ldown && !in.lp) {
        float dx = MX - lx, dy = MY - ly;
        S.warm = clampf(S.warm + dx / 240, 0, 1); S.space = clampf(S.space - dy / 240, 0, 1);
        ballYaw += dx * 0.025f; ballPitch += dy * 0.025f;
    }
    lx = MX; ly = MY;
    if (hov && activeId == 0 && in.wheel != 0) { snapSoft(); S.space = clampf(S.space + in.wheel * 0.04f, 0, 1); ballPitch -= in.wheel * 0.2f; }
    g.text(bx, 112, 1.7f, "FAR", TXT_DIM, 1); g.text(bx, 246, 1.7f, "NEAR", TXT_DIM, 1);
    g.text(987, by - 6, 1.7f, "DIM", TXT_DIM); g.text(bx + br + 6, by - 6, 1.7f, "LIT", TXT_DIM);
    g.shadow(bx - br, by - br + 6, br * 2, br * 2, br, 10, 0.5f);
    g.ball(bx, by, br, C(0.38f, 0.42f, 0.52f), C(0.85f, 0.92f, 1.0f), ballYaw, ballPitch);
    float mx = bx + (S.warm * 2 - 1) * br * 0.62f, my = by + (1 - 2 * S.space) * br * 0.62f;
    g.glow(mx, my, 22, alpha(ACCENT, 0.7f)); g.orb(mx, my, 5, ACCENT, 0.6f, C(1, 1, 1));
    // the sun dial (key)
    float sx = 1226, sy = 184, sr = 36;
    g.text(sx, 128, 1.7f, "KEY", TXT_DIM, 1);
    bool sh = overC(sx, sy, sr + 8) && free_(ID_SUN);
    if (sh) { hint = "DRAG THE SUN ROUND TO CHANGE KEY - EVERY RING FOLLOWS"; if (in.lp) { activeId = ID_SUN; snap(); } }
    if (sh && activeId == 0 && in.wheel != 0) { snapSoft(); S.key = (S.key + (in.wheel > 0 ? 1 : 11)) % 12; A.preview(I_BELL, 0, 0.6f, 0.4f); }
    if (activeId == ID_SUN && in.ldown) {
        float a = atan2f(MY - sy, MX - sx) + PI / 2; if (a < 0) a += 2 * PI; int k = ((int)floorf(a / (2 * PI / 12) + 0.5f)) % 12;
        if (k != S.key) { S.key = k; A.preview(I_BELL, 0, 0.6f, 0.4f); }
    }
    g.panel(sx - sr - 6, sy - sr - 6, (sr + 6) * 2, (sr + 6) * 2, sr + 6, C(0.06f, 0.065f, 0.09f), C(0.12f, 0.12f, 0.16f), RIM, false);
    for (int k = 0; k < 12; k++) { float a = -PI / 2 + k * (2 * PI / 12); if (k != S.key) g.orb(sx + cosf(a) * sr, sy + sinf(a) * sr, 1.8f, C(0.4f, 0.42f, 0.5f)); }
    float sa = -PI / 2 + S.key * (2 * PI / 12);
    g.glow(sx + cosf(sa) * sr, sy + sinf(sa) * sr, 30, C(1, 0.8f, 0.4f, 0.8f));
    g.orb(sx + cosf(sa) * sr, sy + sinf(sa) * sr, 7, C(1, 0.85f, 0.45f), 0.7f, C(1, 0.95f, 0.7f));
    g.text(sx, sy - 7, 2.6f, NOTENAME[S.key], TXT, 1);

    // path
    g.text(996, 268, 2.2f, "PATH", TXT);
    g.text(1258, 270, 1.6f, "THE CHORDS", TXT_DIM, 2);
    static const char* PTIP[6] = { "DAWN - BRIGHT AND HOPEFUL", "DRIFT - WARM SEVENTHS", "DUSK - MINOR, WISTFUL", "NIGHT - DEEP MINOR SEVENTHS", "BLOOM - FLOATING, DREAMY", "HAZE - SMOKY, TWO CHORDS" };
    for (int i = 0; i < 6; i++) {
        float x = 994 + (i % 3) * 90, y = 290 + (i / 3) * 34;
        if (button(ID_PATH + i, x, y, 84, 28, PATHS[i].name, S.path == i, PTIP[i])) { if (S.path != i) { snap(); S.path = i; } }
    }
    int cb = g_vis ? g_bar & 3 : -1;
    for (int k = 0; k < 4; k++) {
        float x = 994 + k * 67, y = 364; bool on = k == cb;
        g.panel(x, y, 62, 28, 10, on ? C(0.95f, 0.8f, 0.5f) : C(0.07f, 0.075f, 0.1f), on ? C(0.6f, 0.45f, 0.25f) : C(0.12f, 0.12f, 0.16f), RIM, on);
        std::string n = chordName(S, k); g.text(x + 31, y + 7, n.size() > 4 ? 1.6f : 2.0f, n.c_str(), on ? C(0.15f, 0.1f, 0.05f) : TXT, 1, !on);
    }
    // pace, swing, loudness
    float bpm = (float)S.bpm; char vb[24];
    snprintf(vb, sizeof vb, "%d", S.bpm);
    if (slider(ID_MISC + 1, 1000, 428, 252, bpm, 60, 160, "PACE", vb, "HOW FAST THE RINGS TURN", ACCENT)) S.bpm = (int)(bpm + 0.5f);
    snprintf(vb, sizeof vb, "%d", (int)(S.swing * 100 + 0.5f));
    slider(ID_MISC + 2, 1000, 466, 252, S.swing, 0, 1, "SWING", vb, "LOOSEN THE GROOVE - OFF BEATS LEAN BACK", ACCENT);
    snprintf(vb, sizeof vb, "%d", (int)(S.dust * 100 + 0.5f));
    slider(ID_MISC + 4, 1000, 504, 252, S.dust, 0, 1, "DUST", vb, "OLD TAPE AND VINYL - WOBBLE, CRACKLE, HISS, A WARMER EDGE", C(0.85f, 0.7f, 0.55f));
    snprintf(vb, sizeof vb, "%d", (int)(S.master * 100 + 0.5f));
    slider(ID_MISC + 3, 1000, 542, 252, S.master, 0, 1, "VOLUME", vb, "EVERYTHING, LOUDER OR SOFTER", ACCENT);

    if (button(ID_MISC + 10, 994, 566, 84, 30, "DREAM", false, "DREAM UP NEW PATTERNS FOR EVERY RING IN THIS MOMENT")) { snap(); for (int i = 0; i < S.ntr; i++) genPattern(S.tr[i], S.moment); say("FRESH PATTERNS ON EVERY RING - CTRL+Z TO GO BACK"); }
    if (button(ID_MISC + 11, 1084, 566, 84, 30, "CLEAR", false, "SWEEP EVERY BEAD OFF THIS MOMENT (THE RINGS STAY)")) { snap(); for (int i = 0; i < S.ntr; i++) { memset(S.tr[i].on[S.moment], 0, STEPS); } say("ALL BEADS SWEPT OFF - CTRL+Z TO GO BACK"); }
    if (button(ID_MISC + 12, 1174, 566, 84, 30, "BOUNCE", false, "RECORD TO A WAV NEXT TO THE EXE - WITH CHAIN ON, EVERY MOMENT IN TURN")) {
        char p[MAX_PATH], name[64]; int n = 1;
        for (; n < 1000; n++) { snprintf(name, sizeof name, "ggmusic_bounce_%d.wav", n); savePath(p, name); if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES) break; }
        if (!g_bouncing) {
            snprintf(g_bounceName, sizeof g_bounceName, "%s", name); startBounce(&g_job, S, p); g_bouncing = true;
            g_showAuto = !g_show; g_show = true; g_showExitAt = -1; saveSong(); A.preview(I_SHAKER, 3, 0.7f, 0.8f);
        }
    }
    if (button(ID_MISC + 13, 994, 604, 129, 26, "UNDO", false, "STEP BACK (CTRL+Z)")) { doUndo(); A.setMoment(S.moment); }
    if (button(ID_MISC + 14, 1129, 604, 129, 26, "REDO", false, "STEP FORWARD AGAIN (CTRL+Y)")) { doRedo(); A.setMoment(S.moment); }
    g.text(1126, 640, 1.6f, "SPACE PLAYS  1-6 HUSH", TXT_DIM, 1);
    g.text(1126, 655, 1.6f, "SHIFT-DRAG SPINS A RING", TXT_DIM, 1);
    g.text(1126, 670, 1.6f, "F11 FULL SCREEN", TXT_DIM, 1);
}

// the empty corners round the rings: moments (bottom left) and the jam keys (bottom right)
static bool g_catch; static float jamFlash;
static void corners() {
    g.text(320, 598, 1.8f, "MOMENTS", TXT_DIM);
    static const char* ML[MOMENTS] = { "A", "B", "C", "D" };
    for (int m = 0; m < MOMENTS; m++) {
        float x = 320 + (m % 2) * 46, y = 616 + (m / 2) * 32; bool used = momentUsed(S, m);
        if (over(x, y, 40, 28) && activeId == 0) {
            hint = used ? "SWITCH MOMENT - RIGHT CLICK EMPTIES IT" : "AN EMPTY MOMENT - CLICK TO START IT AS A COPY OF THIS ONE";
            if (in.rp && used && m != S.moment) { snap(); for (int i = 0; i < S.ntr; i++) memset(S.tr[i].on[m], 0, STEPS); say("MOMENT EMPTIED - CTRL+Z PUTS IT BACK"); }
        }
        if (button(ID_MOM + m, x, y, 40, 28, ML[m], S.moment == m, 0, C(0.7f, 0.85f, 1.0f)) && m != S.moment) {
            snap();
            if (!used) {
                for (int i = 0; i < S.ntr; i++) { memcpy(S.tr[i].on[m], S.tr[i].on[S.moment], STEPS); memcpy(S.tr[i].val[m], S.tr[i].val[S.moment], STEPS); }
                char b[96]; snprintf(b, sizeof b, "MOMENT %s STARTS AS A COPY OF %s - NOW CHANGE IT UP", ML[m], ML[S.moment]); say(b);
            }
            S.moment = m; A.setMoment(m);
        }
        if (used) g.orb(x + 34, y + 7, 2.6f, ACCENT, 0.6f, ACCENT);
    }
    if (button(ID_MOM + 10, 414, 648, 60, 28, "CHAIN", S.chain != 0, "CHAIN: PLAY EVERY MOMENT THAT HAS BEADS IN TURN, ONE TRIP ROUND THE PATH EACH", C(0.7f, 0.85f, 1.0f))) { snap(); S.chain ^= 1; }

    if (g_focus >= S.ntr) g_focus = tmax(0, S.ntr - 1);
    g.text(958, 590, 1.8f, "JAM", TXT_DIM, 2);
    if (S.ntr > 0) {
        const Track& T = S.tr[g_focus]; char b[40]; snprintf(b, sizeof b, "ON %s", INAME[T.inst]);
        if (jamFlash > 0) g.glow(920, 612, 70, alpha(ICOL[T.inst], 0.5f * jamFlash));
        g.text(958, 607, 1.9f, b, ICOL[T.inst], 2);
    }
    g.text(958, 628, 1.6f, "KEYS A TO ;", TXT_DIM, 2);
    if (button(ID_MOM + 11, 874, 648, 84, 28, "CATCH", g_catch, "CATCH: WHILE PLAYING, NOTES YOU JAM LAND ON THE RING AS BEADS", C(1.0f, 0.6f, 0.55f))) g_catch = !g_catch;
}

static void jam(int idx) {
    if (S.ntr <= 0) return;
    Track& T = S.tr[g_focus]; int val = isDrum(T.inst) ? 1 + idx * 4 / 10 : idx; if (isDrum(T.inst) && val > 4) val = 4;
    A.preview(T.inst, val, T.vol, T.tone); jamFlash = 1; jamAt[g_focus] = g_time; jamVal[g_focus] = val;
    if (g_catch && g_vis) {
        int s = ((int)floorf(g_head + 0.5f)) % STEPS; snapSoft(); T.on[S.moment][s] = 1; T.val[S.moment][s] = (u8)val; T.lastVal = val;
    }
}

// ------------------------------------------------------------------ frame
static Col skyT = C(0.1f, 0.1f, 0.2f), skyB = C(0.5f, 0.4f, 0.4f);
static float sunY = 0.4f;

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

static void frame(float dt) {
    RECT rc; GetClientRect(g_hwnd, &rc); float W = (float)tmax(1L, rc.right), H = (float)tmax(1L, rc.bottom);
    g.v.clear(); g.s = tmin(W / 1280.0f, H / 720.0f); g.ox = (W - 1280 * g.s) / 2; g.oy = (H - 720 * g.s) / 2;
    MX = (in.px - g.ox) / g.s; MY = (in.py - g.oy) / g.s; hint = 0;

    bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    for (int k : in.keys) {
        if (k == VK_SPACE) { g_playing = !g_playing; A.setPlay(g_playing); }
        if (ctrl && k == 'Z') { if (shift) doRedo(); else doUndo(); A.setMoment(S.moment); }
        if (ctrl && k == 'Y') { doRedo(); A.setMoment(S.moment); }
        if (!ctrl && k >= '1' && k <= '6' && k - '1' < S.ntr) { snap(); S.tr[k - '1'].muted ^= 1; }
        if (k == VK_F11) toggleFull();
        if (k == VK_TAB) { g_show = !g_show; g_showAuto = false; if (g_show && !g_playing) { g_playing = true; A.setPlay(true); } }
        if (k == VK_ESCAPE) { if (g_bombArmed) g_bombArmed = false; else if (g_show) { g_show = false; g_showAuto = false; } }
        static const int JK[10] = { 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', VK_OEM_1 };
        if (!ctrl) for (int j = 0; j < 10; j++) if (k == JK[j]) jam(j);
    }
    in.keys.clear();
    jamFlash = tmax(0.0f, jamFlash - dt * 3);
    int pm; bool ap; A.where(g_head, g_bar, ap, pm); g_vis = A.ok && ap && g_playing;
    if (g_vis && S.chain && pm != S.moment && pm >= 0 && pm < MOMENTS) S.moment = pm;

    // sky
    float hb = S.key / 12.0f;
    Col tT = hsv(hb + 0.62f, 0.62f, 0.08f + 0.24f * S.warm), tB = hsv(hb + 0.03f, 0.5f - 0.15f * S.space, 0.3f + 0.42f * S.warm);
    skyT = mixc(skyT, tT, 1 - expf(-dt * 3)); skyB = mixc(skyB, tB, 1 - expf(-dt * 3)); sunY = damp(sunY, 0.66f - 0.42f * S.warm, 3, dt);
    g.raw(W / 2, H / 2, 1, 0, W / 2, H / 2, 0, C(1, 1, 1), C(1, 1, 1), C(0, 0, 0, 0), 5, 0, 0, 0);

    // a bounce finishing: ding, confetti, and (if the show opened for it) back to the rings a little later
    if (g_bouncing && g_job.done) {
        WaitForSingleObject(g_job.th, 2000); CloseHandle(g_job.th); g_bouncing = false; g_pressedAt = g_time;
        char m[160]; if (g_job.ok) snprintf(m, sizeof m, "SAVED %s", g_bounceName); else snprintf(m, sizeof m, "COULD NOT WRITE %s", g_bounceName);
        for (char* c = m; *c; c++) if (*c == '_') *c = '-';
        say(m); confetti(640, 200, 120, 300);
        A.preview(I_BELL, 0, 0.8f, 0.5f); A.preview(I_BELL, 4, 0.7f, 0.5f); A.preview(I_BELL, 7, 0.6f, 0.5f);
        if (g_showAuto) g_showExitAt = g_time + 3.2;
    }
    if (g_showExitAt > 0 && g_time > g_showExitAt) { g_showExitAt = -1; if (g_showAuto) { g_show = false; g_showAuto = false; } }

    // a little shake after a bomb goes off
    float shx = sinf((float)g_time * 83) * g_shake * 7 * g.s, shy = cosf((float)g_time * 71) * g_shake * 6 * g.s;
    g.ox += shx; g.oy += shy;
    updateParts(dt); updateBombs(dt);
    float beat = g_vis ? fmodf(g_head, 4.0f) / 4.0f : fmodf((float)g_time * 0.4f, 1.0f);

    if (g_show) {
        g_bombArmed = false;
        drawShow(W, H, dt, sunY, g_level);
        { float sc[8], lv; A.readScope(sc, 8, lv); g_level = damp(g_level, lv, 10, dt); }
    } else {
        topBar();
        leftPanel();
        rightPanel();
        corners();
        // dropping a bomb
        if (g_bombArmed) {
            hint = "CLICK ON THE RINGS TO DROP THE BOMB - RIGHT CLICK OR ESC PUTS IT BACK";
            if (activeId == 0 && in.lp && overC(HUBX, HUBY, ROUT + 10)) { Bomb b = { MX, MY, 0 }; bombs.push_back(b); g_bombArmed = false; activeId = ID_MISC + 42; A.preview(I_HAT, 1, 0.5f, 0.1f); }
            else if (in.rp) { g_bombArmed = false; activeId = ID_MISC + 42; }
        }
        stage(dt);
        miniBand(beat);
        for (const Bomb& b : bombs) drawBomb(b.x, b.y, b.t, 1.3f);
        if (g_bombArmed) drawBomb(MX + 6, MY + 6, 0.3f, 1.1f);
    }
    drawParts();

    // status line
    const char* line = msgUntil > g_time ? msg : hint ? hint : "SPACE TO PLAY - CLICK THE RINGS TO DROP BEADS - ROLL THE SKY BALL - TAB FOR THE SHOW";
    g.text(640, 700, 1.8f, line, msgUntil > g_time ? ACCENT : TXT, 1);

    if (!in.ldown && !in.rdown) { activeId = 0; G.mode = GM_NONE; }
    in.lp = in.lr = in.rp = in.rr = false; in.wheel = 0;

    A.setSong(S);
    Push pc; pc.res[0] = W; pc.res[1] = H; pc.res[2] = (float)fmod(g_time, 3600.0); pc.res[3] = g.s;
    pc.skyTop[0] = skyT.r; pc.skyTop[1] = skyT.g; pc.skyTop[2] = skyT.b; pc.skyTop[3] = 1;
    pc.skyBot[0] = skyB.r; pc.skyBot[1] = skyB.g; pc.skyBot[2] = skyB.b; pc.skyBot[3] = 1;
    pc.sun[0] = W * 0.8f; pc.sun[1] = H * sunY; pc.sun[2] = 0.35f + 0.65f * S.warm + clampf(g_level * 1.5f, 0, 0.35f); pc.sun[3] = S.space;
    R.frame(g.v, pc);
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_GETMINMAXINFO: { MINMAXINFO* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = 640; mm->ptMinTrackSize.y = 400; return 0; }
    case WM_MOUSEMOVE: in.px = (float)GET_X_LPARAM(l); in.py = (float)GET_Y_LPARAM(l); return 0;
    case WM_LBUTTONDOWN: SetCapture(h); in.ldown = true; in.lp = true; in.px = (float)GET_X_LPARAM(l); in.py = (float)GET_Y_LPARAM(l); return 0;
    case WM_LBUTTONUP: in.ldown = false; in.lr = true; if (!in.rdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: SetCapture(h); in.rdown = true; in.rp = true; return 0;
    case WM_RBUTTONUP: in.rdown = false; in.rr = true; if (!in.ldown) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.0f; return 0;
    case WM_KEYDOWN: if (!(l & (1 << 30)) || w == 'Z' || w == 'Y') in.keys.push_back((int)w); return 0;
    case WM_KILLFOCUS: in.ldown = in.rdown = false; in.lr = in.rr = true; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    SetProcessDPIAware();
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) *s = 0; }
    if (!loadSong()) defaultSong();
    g_rng = (u32)GetTickCount() | 1;
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "ggmusic"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0);
    int cw = 1440, ch = 810; if (cw > (wa.right - wa.left) - 40) { cw = (wa.right - wa.left) - 40; ch = cw * 9 / 16; }
    RECT r = { 0, 0, cw, ch }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    g_hwnd = CreateWindowA("ggmusic", "ggmusic", WS_OVERLAPPEDWINDOW, wa.left + ((wa.right - wa.left) - ww) / 2, wa.top + tmax(0L, ((wa.bottom - wa.top) - wh) / 2), ww, wh, 0, 0, hi, 0);
    R.init(g_hwnd, hi);
    { float t0[MAXTR], w0[MAXTR]; ringTargets(t0, w0); for (int i = 0; i < MAXTR; i++) { ringR[i] = t0[i]; ringW[i] = w0[i]; } }
    A.start(S); A.setMoment(S.moment);
    if (!A.ok) say("NO SOUND DEVICE FOUND - THE RINGS STILL TURN, SILENTLY");
    ShowWindow(g_hwnd, SW_SHOW);
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg_; while (PeekMessageA(&msg_, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg_); DispatchMessageA(&msg_); }
        if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.1f); g_time += dt;
        if (IsIconic(g_hwnd)) { A.setSong(S); Sleep(16); continue; }
        frame(dt);
        if (R.dirty) Sleep(1);
    }
    if (g_bouncing) WaitForSingleObject(g_job.th, 15000);
    saveSong();
    R.shutdown(); A.stop();
    return 0;
}
