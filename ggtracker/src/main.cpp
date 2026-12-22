// ggtracker - a tracker where every instrument is a clock on a map.
// This file is the interface: the map in the middle, instruments on the left, settings on the right, the song below.
#include "ui.h"
#include "roll.h"
#include <windowsx.h>
#include <commdlg.h>

void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_test) { FILE* f = fopen("test_results\\fatal.log", "wb"); if (f) { fputs(b, f); fclose(f); } } else MessageBoxA(0, b, "ggtracker", MB_ICONERROR); ExitProcess(1); }

static Renderer R;
static Audio A;
static Project P;
static std::vector<Project> undoL, redoL;
static HWND g_hwnd;
static char g_dir[MAX_PATH], g_file[MAX_PATH];
static bool g_quit, g_dirty, g_unsaved, g_song, g_want, g_seen;       // g_song: play the track instead of looping one sequence
static int cur, selC = -1, selS = -1, selK, selB, tab = 2, genre = G_TRAP, openCat = CAT_808;     // the sequence on show, the selected circle, node, note and block
static float camX, camY, zoom = 1; static bool g_refit = true;
static i8 lastPat[MAXC];                                             // the pattern a switched-off circle shows
static Pos pos; static float lev[MAXC + 1];
static Pattern clip; static bool clipOn;
static Bounce* job; static HANDLE jobTh;
static std::string g_msg; static double g_msgAt = -99;
static Push g_push;

static const float TOP = 34, LEFTW = 172, RIGHTW = 240, BOT = 112;
static const float KNOBH = 17;
enum { D_NONE, D_PAN, D_MOVE, D_SIZE, D_NODE, D_LEN, D_VEL, D_PAINT, D_ERASE, D_INST, D_BLOCK };
static int drag, dC, dStep, dInst; static float dX, dY, dOX, dOY; static bool dMoved;
enum { ID_MAP = 1, ID_TOP = 100, ID_LIST = 200, ID_INSP = 400, ID_FX = 500, ID_SEQ = 600, ID_PAT = 700, ID_TRACK = 800, ID_DRAWER = 1000, ID_SOUND = 1100 };

static void say(const std::string& s) { g_msg = s; g_msgAt = g_time; }
static void mark() { g_dirty = g_unsaved = true; }
static void snap() { undoL.push_back(P); if (undoL.size() > 100) undoL.erase(undoL.begin()); redoL.clear(); }
static void fixSel() {
    cur = clampi(cur, 0, (int)P.seq.size() - 1); selB = clampi(selB, 0, tmax(0, (int)P.track.size() - 1)); if (selC >= (int)P.c.size() || (selC >= 0 && !P.c[selC].used)) selC = -1; if (selC < 0) { selS = -1; if (tab != 2) tab = 2; }
}
static void undo() { if (undoL.empty()) return; redoL.push_back(P); P = undoL.back(); undoL.pop_back(); fixSel(); mark(); }
static void redo() { if (redoL.empty()) return; undoL.push_back(P); P = redoL.back(); redoL.pop_back(); fixSel(); mark(); }

static int patOf(int c) { int p = P.seq[cur].pat[c]; if (p >= 0) lastPat[c] = (i8)p; return clampi(lastPat[c], 0, PATS - 1); }
static Pattern& pattern(int c) { return P.c[c].p[patOf(c)]; }
static Node* selNode() { if (selC < 0 || selS < 0) return 0; Pattern& p = pattern(selC); if (selS >= p.div || !p.s[selS].on) return 0; return &p.s[selS]; }
static Col colOf(int inst) { return hexc(CATCOL[PRE[inst].cat]); }
static bool typed(const Circle& c) { return strcmp(c.name, PRE[c.inst].name) != 0; }
static bool typed(const Seq& s) { if (!strncmp(s.name, "SEQ ", 4)) return false; for (const char* m : MOODNAME) if (!strncmp(s.name, m, strlen(m))) return false; return true; }

static void play(bool on) {
    g_want = on; g_seen = false; if (g_dirty) { A.setProject(P); g_dirty = false; } Cmd c = {}; c.type = on ? CMD_PLAY : CMD_STOP; c.a = g_song; c.b = cur; c.c = selB; A.send(c);
}
static void hear(int c, int step, int note = -1) { Cmd m = {}; m.type = CMD_PREVIEW; m.a = c; m.b = patOf(c) << 8 | step; m.c = -1; m.nd = pattern(c).s[step]; if (note >= 0) { m.nd.n = 1; m.nd.note[0] = (u8)note; } m.nd.len = tmin(m.nd.len, P.c[c].inst < NPRE && PRE[P.c[c].inst].cat > CAT_BELL ? 8.0f : 2.0f); A.send(m); }
static void hearInst(int i) { Cmd m = {}; m.type = CMD_PREVIEW; m.a = -1; m.b = -1; m.c = i; m.nd = emptyNode(); A.send(m); }

// ------------------------------------------------------------------ circles
static Rc mapRc() { Rc r = { LEFTW, TOP, LW - LEFTW - RIGHTW, LH - TOP - BOT }; return r; }
static float scrX(float x) { Rc m = mapRc(); return m.x + m.w / 2 + (x - camX) * zoom; }
static float scrY(float y) { Rc m = mapRc(); return m.y + m.h / 2 + (y - camY) * zoom; }
static float wldX(float x) { Rc m = mapRc(); return (x - m.x - m.w / 2) / zoom + camX; }
static float wldY(float y) { Rc m = mapRc(); return (y - m.y - m.h / 2) / zoom + camY; }
static void fitView() {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (const Circle& c : P.c) if (c.used) { x0 = tmin(x0, c.x - c.r); y0 = tmin(y0, c.y - c.r); x1 = tmax(x1, c.x + c.r); y1 = tmax(y1, c.y + c.r); }
    if (x1 < x0) { camX = camY = 0; zoom = 1; return; } Rc m = mapRc(); zoom = clampf(tmin((m.w - 40) / (x1 - x0), (m.h - 60) / (y1 - y0)), 0.2f, 1.6f); camX = (x0 + x1) / 2; camY = (y0 + y1) / 2 + 8 / zoom;
}
static void freeSpot(float r, float& x, float& y) {
    for (float d = 0; d < 6000; d += 45) for (int k = 0; k < (d > 0 ? 16 : 1); k++) { float px = camX + sinf(k * TAU / 16) * d, py = camY + cosf(k * TAU / 16) * d; bool ok = true; for (const Circle& c : P.c) if (c.used) ok &= hypotf(c.x - px, c.y - py) > c.r + r + 14; if (ok) { x = px; y = py; return; } }
    x = camX; y = camY;
}
static int slotFor() { for (int i = 0; i < (int)P.c.size(); i++) if (!P.c[i].used) return i; if ((int)P.c.size() >= MAXC) return -1; P.c.push_back(newCircle(P, 0, 0, 0)); P.c.back().used = 0; return (int)P.c.size() - 1; }
static int addCircle(int inst, float x, float y) {
    snap(); int i = slotFor(); if (i < 0) { undoL.pop_back(); say(F("%d circles is the limit", MAXC)); return -1; } P.c[i] = newCircle(P, inst, x, y); for (Seq& s : P.seq) s.pat[i] = -1; P.seq[cur].pat[i] = 0; lastPat[i] = 0; selC = i; selS = -1; tab = 1; mark(); return i;
}
static void dupCircle() {
    if (selC < 0) return; snap(); int i = slotFor(); if (i < 0) { undoL.pop_back(); say(F("%d circles is the limit", MAXC)); return; }
    float x, y; freeSpot(P.c[selC].r, x, y); P.c[i] = P.c[selC]; P.c[i].x = x; P.c[i].y = y; for (Seq& s : P.seq) s.pat[i] = s.pat[selC]; lastPat[i] = lastPat[selC]; selC = i; selS = -1; tab = 1; mark();
}
static void delCircle() { if (selC < 0) return; snap(); P.c[selC].used = 0; for (Seq& s : P.seq) s.pat[selC] = -1; selC = selS = -1; tab = 2; mark(); }
static void delSel() { if (Node* n = selNode()) { snap(); *n = emptyNode(); selS = -1; tab = 1; mark(); } else delCircle(); }

static float hubR(const Circle& c) { return c.r * (c.poly ? 0.31f : 0.50f); }
// the pitches a circle's rings stand for, low in the middle, high at the rim
static int lanes(const Circle& c, u8* out) { int n = 0; for (int k = 0; k <= c.range; k++) { int t = c.lo + k; if (t <= 120 && (!P.snap || inScale(P, t))) out[n++] = (u8)t; } if (!n) out[n++] = c.lo; return n; }
static float laneR(const Circle& c, const u8* L, int n, int note) {
    if (!c.poly) return c.r * 0.76f; int i = 0; while (i < n && L[i] < note) i++; float f = i < n && L[i] == note ? (float)i : i - 0.5f; float a = c.r * 0.37f, b = c.r * 0.97f; return a + (clampf(f, -0.3f, n - 0.7f) + 0.5f) / n * (b - a);
}
struct Hit { int c, zone, step, note, k; float ang; };              // zone: 0 middle, 1 the clock, 2 the rim
static Hit probeC(int i, float mx, float my) {
    Hit h = { i, -1, 0, 60, -1, 0 }; const Circle& c = P.c[i]; float dx = mx - scrX(c.x), dy = my - scrY(c.y), r = hypotf(dx, dy) / zoom, e = 6 / zoom; if (r > c.r + e) return h;
    Pattern& p = pattern(i); h.ang = atan2f(dx, -dy); if (h.ang < 0) h.ang += TAU; h.step = (int)floorf(h.ang / TAU * p.div + 0.5f) % p.div; h.zone = r < hubR(c) ? 0 : r > c.r - e * 0.5f ? 2 : 1;
    const Node& nd = p.s[h.step]; if (!c.poly) { h.k = nd.on ? 0 : -1; return h; }
    u8 L[32]; int n = lanes(c, L); float t = (r / c.r - 0.37f) / 0.60f * n; h.note = L[clampi((int)floorf(t), 0, n - 1)]; float best = tmax(0.32f * c.r / n, 4 / zoom); if (nd.on) for (int k = 0; k < nd.n; k++) { float d = fabsf(laneR(c, L, n, nd.note[k]) - r); if (d < best) { best = d; h.k = k; } } return h;
}
static Hit probe(float mx, float my) { for (int i = (int)P.c.size() - 1; i >= 0; i--) if (P.c[i].used) { Hit h = probeC(i, mx, my); if (h.zone >= 0) return h; } Hit n = { -1, -1, 0, 60, -1, 0 }; return n; }

// how long one trip round takes, in words
static const char* tripText(const Pattern& p) { float b = turnLen(p) / (float)PPB; return F("%d steps, once round takes %.3g beat%s (%.2f s)", p.div, b, b == 1 ? "" : "s", b * 60 / P.bpm); }
static void setSteps(int ci, int pi, int b) {
    Pattern& p = P.c[ci].p[pi]; b = clampi(b, 1, STEPS); if (b == p.div) return; int a = p.div; p.div = (u8)b;
    // steps with a length of their own stay where they are in time, and the loop just gets longer or shorter. Squeezed into a fixed
    // time, every node goes to the spoke nearest to where it was on the clock
    if (p.turn < FITS) { Pattern o = p; for (Node& n : p.s) n = emptyNode(); for (int i = 0; i < a; i++) if (o.s[i].on) { int t = (i * b + a / 2) / a % b; if (!p.s[t].on) { p.s[t] = o.s[i]; p.s[t].len = clampf(o.s[i].len * b / a, 0.25f, 32); } } }
    if (selC == ci) selS = -1; mark();
}
static int nextSteps(const Circle& c, int v, int dir) { if (c.unlocked) return clampi(v + dir, 1, STEPS); int t = 2; if (dir > 0) { while (t <= v && t < STEPS) t *= 2; } else { while (t * 2 < v) t *= 2; } return t; }
static void toggleLock(int ci) { snap(); Circle& c = P.c[ci]; c.unlocked ^= 1; if (!c.unlocked) for (int i = 0; i < PATS; i++) if (!pow2(c.p[i].div)) { int d = c.p[i].div, t = 2; while (t * 2 <= d) t *= 2; if (d - t >= t * 2 - d && t < STEPS) t *= 2; setSteps(ci, i, t); } mark(); }
// the - and + in the middle of a circle
static int hubBtn(int ci, float mx, float my) { const Circle& c = P.c[ci]; if (hubR(c) * zoom < 32) return 0; float dx = mx - scrX(c.x), dy = my - scrY(c.y); return dy < 7 || dy > 23 ? 0 : dx > -26 && dx < -9 ? -1 : dx > 9 && dx < 26 ? 1 : 0; }

static void wake(int c) { if (P.seq[cur].pat[c] < 0) P.seq[cur].pat[c] = (i8)patOf(c); }
static void pickNode(int c, int s, int k) { selC = c; selS = s; selK = k; tab = 0; }
static void addNote(const Hit& h) {
    wake(h.c); Node& n = pattern(h.c).s[h.step]; const Circle& c = P.c[h.c]; if (!n.on) { n = emptyNode(); n.on = 1; n.n = 1; n.note[0] = (u8)(c.poly ? h.note : 60); }
    else if (c.poly) { if (n.n >= NOTES) { say(F("%d notes at once is the most", NOTES)); return; } n.note[n.n++] = (u8)h.note; } pickNode(h.c, h.step, n.n - 1); hear(h.c, h.step, c.poly ? h.note : -1); mark();
}
static void eraseAt(const Hit& h) {
    if (h.k < 0) return; if (!dMoved) { snap(); dMoved = true; } Node& n = pattern(h.c).s[h.step]; if (P.c[h.c].poly && n.n > 1) { for (int k = h.k; k + 1 < n.n; k++) n.note[k] = n.note[k + 1]; n.n--; selK = 0; } else { n = emptyNode(); if (selC == h.c && selS == h.step) selS = -1; } mark();
}

static void mapInput() {
    Rc m = mapRc(); bool over = hot(m, ID_MAP); Hit h = over ? probe(MX, MY) : Hit{ -1, -1, 0, 60, -1, 0 }; bool shift = !g_test && (GetKeyState(VK_SHIFT) & 0x8000);
    if (over && in.wheel != 0) { float wx = wldX(MX), wy = wldY(MY); zoom = clampf(zoom * exp2f(in.wheel * 0.22f), 0.15f, 5); camX += wx - wldX(MX); camY += wy - wldY(MY); in.wheel = 0; }
    if (over && !drag && (in.lp || in.rp || in.mp)) {
        g_active = ID_MAP; dX = MX; dY = MY; dMoved = false; dC = h.c; dStep = h.step;
        if (in.mp || h.c < 0) { drag = D_PAN; dOX = camX; dOY = camY; if (in.lp) { selC = selS = -1; tab = 2; } }
        else if (in.rp) { if (h.zone == 1) { drag = D_ERASE; eraseAt(h); } else if (h.zone == 0) { snap(); P.c[h.c].mute ^= 1; mark(); } }
        else if (h.zone == 0 && hubBtn(h.c, MX, MY)) { int v = pattern(h.c).div, t = nextSteps(P.c[h.c], v, hubBtn(h.c, MX, MY)); selC = h.c; selS = -1; tab = 1; if (t != v) { snap(); setSteps(h.c, patOf(h.c), t); } }
        else if (h.zone == 0) { drag = D_MOVE; selC = h.c; selS = -1; tab = 1; dOX = P.c[h.c].x; dOY = P.c[h.c].y; }
        else if (h.zone == 2) { drag = D_SIZE; selC = h.c; selS = -1; tab = 1; }
        else if (h.k >= 0) { pickNode(h.c, h.step, h.k); hear(h.c, h.step, P.c[h.c].poly ? pattern(h.c).s[h.step].note[h.k] : -1); drag = shift ? D_VEL : D_NODE; dOX = pattern(h.c).s[h.step].vel; }
        else { snap(); addNote(h); drag = P.c[h.c].poly ? D_LEN : D_PAINT; }
    }
    if (drag >= D_PAN && drag <= D_ERASE) {
        bool far_ = hypotf(MX - dX, MY - dY) > 3;
        if (drag == D_PAN) { camX = dOX - (MX - dX) / zoom; camY = dOY - (MY - dY) / zoom; }
        else {
            Circle& c = P.c[dC]; Hit t = probeC(dC, MX, MY); Pattern& p = pattern(dC);
            if (drag == D_MOVE && (dMoved || far_)) { if (!dMoved) { snap(); dMoved = true; } c.x = dOX + (MX - dX) / zoom; c.y = dOY + (MY - dY) / zoom; mark(); }
            if (drag == D_SIZE && (dMoved || far_)) { if (!dMoved) { snap(); dMoved = true; } c.r = clampf(hypotf(MX - scrX(c.x), MY - scrY(c.y)) / zoom, 70, 400); mark(); }
            if (drag == D_VEL && (dMoved || far_)) { if (!dMoved) { snap(); dMoved = true; } p.s[dStep].vel = (u8)clampi((int)(dOX + (dY - MY) * 0.7f), 1, 100); mark(); }
            if (drag == D_LEN && dStep < p.div) { float a = t.zone < 0 ? atan2f(MX - scrX(c.x), scrY(c.y) - MY) : t.ang, d = a / TAU * p.div - dStep; d -= floorf(d / p.div) * p.div; if (d > p.div - 0.75f) d = 0; float L = clampf(floorf(d + 0.5f), 1, p.div); if (far_ && p.s[dStep].on && p.s[dStep].len != L) { p.s[dStep].len = L; mark(); } }
            if (drag == D_PAINT && t.zone >= 1 && t.k < 0) addNote(t);
            if (drag == D_ERASE && t.zone >= 1 && t.k >= 0) eraseAt(t);
            if (drag == D_NODE && far_ && t.zone >= 1 && dStep < p.div && p.s[dStep].on) {
                Node& n = p.s[dStep]; int k = clampi(selK, 0, n.n - 1); bool dup = false; for (int j = 0; j < n.n; j++) dup |= n.note[j] == t.note; bool nn = c.poly && !dup, ns = t.step != dStep && !p.s[t.step].on;
                if (nn || ns) { if (!dMoved) { snap(); dMoved = true; } if (nn) n.note[k] = (u8)t.note; if (ns) { p.s[t.step] = n; n = emptyNode(); dStep = selS = t.step; } if (nn) hear(dC, dStep, t.note); mark(); }
            }
        }
        if (!in.ld && !in.rd && !in.md) drag = D_NONE;
    }
    if (over && !drag) {
        if (h.c < 0) g_hint = "Drag to look around, wheel to zoom. Drag instruments in from the left";
        else if (h.zone == 0 && hubBtn(h.c, MX, MY)) g_hint = tripText(pattern(h.c));
        else if (h.zone == 0) g_hint = "Drag to move this circle, right-click to mute it";
        else if (h.zone == 2) g_hint = "Drag the rim to resize";
        else if (h.k >= 0) g_hint = "Drag to move, Shift-drag for loudness, right-click to erase";
        else g_hint = P.c[h.c].poly ? "Click to add a note, keep dragging round to make it longer. Same spoke again: a chord" : "Click or drag round to add hits";
    }
}

static void drawCircle(int ci, bool anySolo, const Hit& hv) {
    Circle& c = P.c[ci]; Rc m = mapRc(); float x = scrX(c.x), y = scrY(c.y), Rr = c.r * zoom; if (x + Rr < m.x || x - Rr > m.x + m.w || y + Rr < m.y || y - Rr > m.y + m.h) return;
    Pattern& p = pattern(ci); bool on = P.seq[cur].pat[ci] >= 0, loud = on && !c.mute && (!anySolo || c.solo), run = pos.playing && on; float k = loud ? 1.0f : 0.38f, hub = hubR(c) * zoom; Col col = colOf(c.inst); int len = turnLen(p); float tick = (float)fmod(pos.run, len), head = tick / len * TAU;
    // a porcelain plate with a soft shadow, and a thin halo that swells with the sound
    g.discShadow(x, y + 4, Rr, 11, C(0.23f, 0.19f, 0.12f, loud ? 0.24f : 0.11f)); if (loud && lev[ci] > 0.01f) { const float w = clampf(lev[ci], 0, 1) * 9; g.arc(x, y, Rr, Rr + w, 0, TAU, alpha(col, 0.28f)); }
    g.disc(x, y, Rr, loud ? wash(col, 0.045f) : PANEL); g.ring(x, y, Rr, selC == ci ? 2.0f : 1.2f, selC == ci ? INK : alpha(col, 0.85f * k));
    u8 L[32]; int nl = lanes(c, L); float gap = c.r * 0.6f * zoom / nl;
    if (c.poly) { if (gap > 2.5f) for (int i = 0; i < nl; i++) { bool ton = (L[i] - P.key + 120) % 12 == 0; g.ring(x, y, laneR(c, L, nl, L[i]) * zoom, 1, alpha(ton ? col : INK, (ton ? 0.45f : 0.07f) * k)); } }
    else g.ring(x, y, c.r * 0.76f * zoom, 1, alpha(INK, 0.16f * k));
    for (int i = 0; i < p.div; i++) { bool beat = i * len % (p.div * PPB) == 0; if (!beat && Rr * TAU / p.div < 7) continue; float a = i * TAU / p.div, sx = sinf(a), sy = -cosf(a); g.line(x + sx * (hub + 3), y + sy * (hub + 3), x + sx * (Rr - 3), y + sy * (Rr - 3), 1, alpha(INK, (i == 0 ? 0.45f : beat ? 0.22f : 0.08f) * k)); }
    if (run) g.arc(x, y, hub, Rr - 2, head - 0.9f, 0.9f, alpha(col, 0.30f * k), true);

    float stepA = TAU / p.div;
    for (int i = 0; i < p.div; i++) {
        const Node& n = p.s[i]; if (!n.on) continue; float a = i * stepA, vel = n.vel / 100.0f, since = tick - (float)i * len / p.div; if (since < 0) since += len; float fl = run && loud ? clampf(1 - since / 16, 0, 1) : 0; bool sel = selC == ci && selS == i;
        Col nc = mixc(col, INK, fl * 0.45f); nc.a = (0.45f + 0.55f * n.chance / 100.0f) * tmax(k, 0.5f);
        for (int q = 0; q < (c.poly ? n.n : 1); q++) {
            float rr = laneR(c, L, nl, n.note[q]) * zoom, nr = c.poly ? clampf(gap * 0.52f, 2, 9 * zoom) * (0.6f + 0.5f * vel) : clampf(c.r * zoom * 0.11f, 2.5f, TAU * rr / p.div * 0.48f) * (0.45f + 0.6f * vel), nx = x + sinf(a) * rr, ny = y - cosf(a) * rr; nr = tmax(nr, 1.8f);
            if (c.poly) { float sw = tmin(n.len * stepA * 0.94f, TAU); g.arc(x, y, rr - nr * 0.55f, rr + nr * 0.55f, a, sw, alpha(nc, nc.a * 0.45f)); }
            if (fl > 0) g.glow(nx, ny, nr * 3.2f, alpha(col, fl * 0.7f)); if (sel) g.disc(nx, ny, nr + 2.5f, (!c.poly || q == clampi(selK, 0, n.n - 1)) ? INK : alpha(INK, 0.45f)); g.disc(nx, ny, nr, sel ? C(nc.r, nc.g, nc.b, 1) : nc);
            if ((fxAny(n.fx) || filtOn(n.flt)) && nr > 3) g.disc(nx, ny, nr * 0.4f, BG); if (n.rep > 1 && nr > 3) for (int j = 1; j < n.rep; j++) { float ra = a + stepA * j / n.rep; g.disc(x + sinf(ra) * rr, y - cosf(ra) * rr, nr * 0.35f, nc); }
        }
    }
    if (hv.c == ci && hv.zone == 1 && hv.k < 0 && !drag) { float a = hv.step * stepA, rr = laneR(c, L, nl, hv.note) * zoom; g.ring(x + sinf(a) * rr, y - cosf(a) * rr, clampf(gap * 0.5f, 3, 8), 1.5f, INK); }
    if (run) { float sx = sinf(head), sy = -cosf(head); g.line(x + sx * hub, y + sy * hub, x + sx * (Rr - 1), y + sy * (Rr - 1), 1.5f, alpha(INK, 0.9f * k)); }
    g.disc(x, y, hub, wash(col, loud ? 0.13f + clampf(lev[ci], 0, 1) * 0.3f : 0.03f)); g.ring(x, y, hub, 1, alpha(col, 0.6f * k));
    bool ctl = hub >= 32; float ty = ctl ? y - 18 : y - 10;
    if (ctl) { int hb = hv.c == ci && hv.zone == 0 ? hubBtn(ci, MX, MY) : 0; bool lit = selC == ci || (hv.c == ci && hv.zone == 0); g.text(x, y + 10, F("%d", p.div), loud ? INK : DIM, 1); for (int d = -1; d <= 1; d += 2) { Col k = hb == d ? col : lit ? INK : FAINT; g.rect(floorf(x) + d * 17 - 3, floorf(y) + 14, 7, 1, k); if (d > 0) g.rect(floorf(x) + 17, floorf(y) + 11, 1, 7, k); } }
    // a name that's too wide goes on two lines, broken at a space
    if (hub > 17) {
        const float room = hub * 1.88f; std::string t = shown(c.name, typed(c)), two; if (g.textW(t.c_str()) > room) { size_t cut = std::string::npos; for (size_t i = 1; i < t.size(); i++) if (t[i] == ' ' && (cut == std::string::npos || g.textW(t.substr(0, i).c_str()) <= room)) cut = i; if (cut != std::string::npos) { two = (typed(c) ? "\1" : "") + t.substr(cut + 1); t.resize(cut); } }
        if (!two.empty()) { ty -= ctl ? 8 : 6; g.text(x, ty, g.fit(t.c_str(), room).c_str(), loud ? INK : DIM, 1); ty += 12; t = two; } g.text(x, ty, g.fit(t.c_str(), room).c_str(), loud ? INK : DIM, 1); g.text(x, ty + (two.empty() ? 14 : ctl ? 11 : 13), c.mute ? "MUTED" : !on ? "OFF" : F("%d", patOf(ci) + 1), DIM, 1); }
}

static void map() {
    Rc m = mapRc(); float st = 40 * zoom; while (st < 18) st *= 2; while (st > 60) st *= 0.5f; g.dots(m.x, m.y, m.w, m.h, st, scrX(0), scrY(0), hexc(0xD3CCBD), BG);
    mapInput(); Hit hv = hot(m, ID_MAP) ? probe(MX, MY) : Hit{ -1, -1, 0, 60, -1, 0 }; bool solo = false; int n = 0; for (const Circle& c : P.c) if (c.used) { solo |= c.solo != 0; n++; }
    for (int i = 0; i < (int)P.c.size(); i++) if (P.c[i].used && i != dC) drawCircle(i, solo, hv); if (dC >= 0 && dC < (int)P.c.size() && P.c[dC].used) drawCircle(dC, solo, hv);
    if (!n) { g.text(m.x + m.w / 2, m.y + m.h / 2 - 28, "Nothing here yet", INK, 1, 1); g.text(m.x + m.w / 2, m.y + m.h / 2 + 2, "Drag an instrument in from the left", DIM, 1); }
    if (hv.c >= 0 && hv.zone == 1 && P.c[hv.c].poly && (!drag || drag == D_NODE)) { std::string t = noteName(hv.k >= 0 ? pattern(hv.c).s[hv.step].note[hv.k] : hv.note); float w = g.textW(t.c_str()) + 10.0f; g.panel(MX + 14, MY - 18, w, 16, 3, RAISE, EDGE); g.text(MX + 19, MY - 14, t.c_str(), INK); }
}

// ------------------------------------------------------------------ left: the instruments
static void pickSeq(int i);
static int mood = -1; static float g_listY, g_listTall; static int g_bring = -1;       // the mood picked in the trap tab, how far the list is scrolled, the drawer to bring into view
static const float MOODH = 63;                                                       // the room the moods take under the tabs
static bool fits(int i) { return genre != G_TRAP || mood < 0 || (LOOK.mood[i] >> mood & 1); }
static float listTop() { return TOP + 45 + (genre == G_TRAP ? MOODH : 0); }
// a new sequence with new circles, to the right of what's there. On a blank map it also sets a speed that suits the mood
static void roll() {
    const int m = mood >= 0 ? mood : rnd(M_COUNT); snap(); bool blank = true, used = false; for (const Circle& c : P.c) blank &= !c.used; for (i8 p : P.seq[cur].pat) used |= p >= 0; if (used && P.seq.size() >= 64) { undoL.pop_back(); say("64 sequences is the limit"); return; }
    int s = cur; if (used) { s = (int)P.seq.size(); P.seq.push_back(newSeq("", 4)); } int made[8]; if (!rollBeat(P, m, s, made)) { P = undoL.back(); undoL.pop_back(); say(F("No room for 8 more circles, %d is the limit", MAXC)); return; }
    static int nth[M_COUNT]; snprintf(P.seq[s].name, sizeof P.seq[s].name, "%s %d", MOODNAME[m], ++nth[m]); P.seq[s].bars = 4; if (blank) P.bpm = MOODS[m].bpm; for (int k : made) if (k >= 0) lastPat[k] = 0; selC = selS = -1; tab = 2; mark(); pickSeq(s);
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (int k : made) if (k >= 0) { const Circle& c = P.c[k]; x0 = tmin(x0, c.x - c.r); x1 = tmax(x1, c.x + c.r); y0 = tmin(y0, c.y - c.r); y1 = tmax(y1, c.y + c.r); } Rc v = mapRc(); zoom = clampf(tmin((v.w - 30) / (x1 - x0), (v.h - 50) / (y1 - y0)), 0.15f, 1.6f); camX = (x0 + x1) / 2; camY = (y0 + y1) / 2 + 8 / zoom;
    say(F("A %s beat with sounds you haven't been dealt yet. Undo takes it back", MOODNAME[m]));
}
static void instruments() {
    g.rect(0, TOP, LEFTW, LH - TOP, PANEL); const float y0 = listTop(), room = LH - BOT - y0 - 2, most = tmax(0.0f, g_listTall - room); Rc view = { 0, y0, LEFTW - 1, room }; int count[CAT_COUNT] = {}; for (int i = 0; i < NPRE; i++) count[PRE[i].cat] += fits(i);
    if (most > 0) {
        Rc bar = { LEFTW - 5, y0, 4, room }; const int id = ID_LIST + 20; const float th = tmax(24.0f, room * room / g_listTall), ty = y0 + g_listY / most * (room - th); static float grab; const bool h = hot(bar, id); if (h && in.lp) { g_active = id; grab = MY >= ty && MY < ty + th ? MY - ty : th / 2; } if (g_active == id) g_listY = (MY - grab - y0) / (room - th) * most;
        g.rect(LEFTW - 4, y0 + clampf(g_listY / most, 0, 1) * (room - th), 2, th, h || g_active == id ? DIM : FAINT); if (hot(view) && in.wheel != 0) { g_listY -= in.wheel * 48; in.wheel = 0; }
    }
    if (g_bring >= 0) { float at = 0; for (int k = 0; k < g_bring; k++) if (catGenre(k) == genre && count[k]) at += 19; const float end = at + 22 + 16 * count[g_bring]; if (end > g_listY + room) g_listY = tmin(at, end - room); if (at < g_listY) g_listY = at; g_bring = -1; }
    else g_listY = clampf(g_listY, 0, most); g_listY = tmax(0.0f, floorf(g_listY)); float y = y0 - g_listY; g_clip = view; auto seen = [&](float h) { return y + h > y0 && y < y0 + room; };
    for (int k = 0; k < CAT_COUNT; k++) {
        if (catGenre(k) != genre || !count[k]) continue; const bool op = openCat == k; Col c = hexc(CATCOL[k]);
        if (seen(17)) {
            Rc r = { 4, y, LEFTW - 10, 17 }; bool h = hot(r, ID_DRAWER + k); if (h && in.lp) { openCat = op ? -1 : k; g_bring = openCat; g_active = ID_DRAWER + k; } if (h) g_hint = F("%d sounds. Click to open or close this drawer", count[k]);
            if (op || h) g.panel(r.x, r.y, r.w, r.h, 4, wash(c, op ? 0.22f : 0.10f), alpha(c, 0)); else g.rect(r.x + 14, r.y + 17.5f, r.w - 18, 1, alpha(EDGE, 0.7f)); g.disc(r.x + 6.5f, r.y + 8.5f, 2.5f, c); g.text(r.x + 14, r.y + 4, CATNAME[k], INK);
        } y += 19; if (!op) continue;
        for (int i = 0; i < NPRE; i++) {
            if (PRE[i].cat != k || !fits(i)) continue; if (!seen(16)) { y += 16; continue; } int id = ID_SOUND + i; Rc q = { 12, y, LEFTW - 18, 16 }, pl = { q.x + q.w - 20, y, 20, 16 }; bool hv = hot(q, id), hp = hv && inside(pl);
            if (hv) { g.panel(q.x, q.y, q.w, q.h, 3, wash(c, hp ? 0.24f : 0.14f), alpha(c, 0)); g_hint = hp ? "Put it on the map" : "Click to hear it, drag it onto the map to use it"; g.text(pl.x + 10, y + 3, "+", INK, 1); } g.text(q.x + 6, y + 4, PRE[i].name, hv ? INK : DIM);
            if (hv && in.lp) { g_active = id; hearInst(i); if (hp) { float r0 = PRE[i].poly ? 170.0f : 105.0f, x, yy; freeSpot(r0, x, yy); if (addCircle(i, x, yy) >= 0) fitView(); } else { drag = D_INST; dInst = i; dX = MX; dY = MY; } }
            y += 16;
        } y += 3;
    }
    g_listTall = y - (y0 - g_listY); g_clip = Rc{ -1e6f, -1e6f, 2e6f, 2e6f };
    // the tabs and moods sit on top of the scrolled list
    g.rect(0, TOP, LEFTW, y0 - TOP - 1, PANEL); g.rect(LEFTW - 1, TOP, 1, LH - TOP - BOT, EDGE); g.text(8, TOP + 7, "INSTRUMENTS", DIM); y = TOP + 22;
    for (int i = 0; i < G_COUNT; i++) { float gw = (LEFTW - 6) / G_COUNT; Rc r = { 4 + i * gw, y, gw - 3, 18 }; if (button(ID_LIST + i, r, GENRE[i], genre == i, i == G_TRAP ? "Sounds for trap" : "A bit of everything: drums, keys, synths, noises") && genre != i) { genre = i; openCat = 0; g_listY = 0; while (catGenre(openCat) != i) openCat++; } } y += 23;
    if (genre != G_TRAP) return;
    static const char* MH[M_COUNT] = { "Dark and aggressive. Click again for everything", "Dreamy and emotional. Click again for everything", "Warm keys and smooth analog. Click again for everything", "Funky and rhythmic. Click again for everything", "Spacious and slow. Click again for everything", "Playful and rubbery. Click again for everything" };
    for (int i = 0; i < M_COUNT; i++) { const float gw = (LEFTW - 6) / 3; Rc r = { 4 + i % 3 * gw, y + i / 3 * 20, gw - 3, 18 }; if (button(ID_LIST + 4 + i, r, MOODNAME[i], mood == i, MH[i], PLAYC)) { mood = mood == i ? -1 : i; g_listY = 0; bool ok = false; for (int j = 0; j < NPRE; j++) ok |= PRE[j].cat == openCat && fits(j); if (!ok) openCat = -1; g_bring = openCat; } }
    Rc r = { 4, y + 40, LEFTW - 9, 18 }; if (button(ID_LIST + 12, r, "Roll a beat", false, mood < 0 ? "Eight sounds that go together and a four bar start, in any mood" : "Eight sounds of this mood and a four bar start. It deals sounds you haven't had first")) roll();
}

// ------------------------------------------------------------------ right: settings
static std::string rel(float k) { int v = (int)lroundf((k - 0.5f) * 200); return v ? F("%+d", v) : "-"; }
static std::string panText(float p) { int v = (int)lroundf(p * 100); return !v ? "MID" : F("%s%d", v < 0 ? "L" : "R", abs(v)); }
static bool byteSlider(int id, Rc r, const char* l, const char* v, u8& b, u8 def, Col c) { float t = b / 255.0f; if (!slider(id, r, l, v, t, def / 255.0f, c)) return false; b = (u8)lroundf(t * 255); return true; }
static bool intSlider(int id, Rc r, const char* l, const char* v, int& b, int lo, int hi, int def, Col c, const char* hint = 0) { float t = (b - lo) / (float)(hi - lo); if (!slider(id, r, l, v, t, (def - lo) / (float)(hi - lo), c, 1.0f / (hi - lo), hint)) return false; b = lo + (int)lroundf(t * (hi - lo)); return true; }
// one row each for LP and HP: how far, how much resonance, and which curve
static void filtRows(int id, float x, float& y, float w, Filt& f, Col c, const char* what) {
    for (int k = 0; k < 2; k++) {
        const float def = k ? 0.0f : 1.0f; float t = k ? f.cut[k] / 255.0f : 1 - f.cut[k] / 255.0f, hz = filtHz(k, f.cut[k]); Rc r = { x, y, w - 124, 16 };
        if (slider(id, r, k ? "HP" : "LP", !f.cut[k] ? "OFF" : hz < 1000 ? F("%.0f Hz", hz) : F("%.1f k", hz / 1000), t, def, c, 0.02f, F(k ? "HP: takes the lows out of %s. All the way left is off" : "LP: takes the highs out of %s. All the way right is off", what))) f.cut[k] = (u8)lroundf((k ? t : 1 - t) * 255);
        r.x += r.w + 2; r.w = 50; t = f.res[k] / 255.0f; if (slider(id + 1, r, "RES", F("%d", (int)lroundf(t * 100)), t, 0, c, 0.02f, "Resonance: how much the curve sings, bites or rings at the cutoff")) f.res[k] = (u8)lroundf(t * 255);
        r.x += 52; r.w = 70; if (drop(id + 2, r, "", CURVE[f.type[k]].name, "The filter's curve, from plain slopes to combs and vowels")) { std::vector<std::string> l; for (const CurveDef& d : CURVE) l.push_back(d.full); Filt* q = &f; popup(r.x - 130, r.y + 17, l, f.type[k], [q, k](int v) { snap(); q->type[k] = (u8)v; if (!q->cut[k]) q->cut[k] = k ? 90 : 110; mark(); }); }
        id += 3; y += 18;
    }
}
// what the two of them do together, 20 Hz to 20 kHz. The line across is "unchanged"
static void filtGraph(float x, float& y, float w, const Filt& f, Col c) {
    static const int N = 106; static float db[N]; static Filt was; static bool any; if (!filtOn(f)) return; if (!any || memcmp(&was, &f, sizeof f)) { filtCurve(f, db, N); was = f; any = true; }
    const float h = 46, top = 15, span = 57; g.panel(x, y, w, h, 2, WELL, EDGE); for (float hz : { 100.0f, 1000.0f, 10000.0f }) g.rect(x + 2 + log10f(hz / 20) / 3 * (w - 4), y + 1, 1, h - 2, EDGE); g.rect(x + 1, y + 2 + top / span * (h - 4), w - 2, 1, EDGE);
    float bw = (w - 6) / N; for (int i = 0; i < N; i++) { float a = clampf((top - db[i]) / span, 0, 1) * (h - 5); g.rect(x + 3 + i * bw, y + 2 + a, bw, h - 4 - a, alpha(c, 0.30f)); if (a < h - 6) g.rect(x + 3 + i * bw, y + 2 + a, bw, 1.5f, c); } y += h + 4;
}
static void fxList(float x, float& y, float w, Fx* f, Col c) {
    for (int i = 0; i < NFX; i++) {
        int id = ID_FX + i * 16; Rc r = { x, y, w, 17 }; if (drop(id, r, F("FX %d", i + 1), FXD[f[i].type].name, "Pick an effect. Right-click takes it off")) { std::vector<std::string> l; for (const FxDef& d : FXD) l.push_back(d.name); Fx* t = &f[i]; popup(r.x, r.y + 18, l, t->type, [t](int k) { snap(); t->type = (u8)k; for (int q = 0; q < 3; q++) t->p[q] = FXD[k].def[q]; mark(); }); }
        if (hot(r, id) && in.rp && f[i].type) { snap(); f[i].type = 0; mark(); } y += 19;
        if (f[i].type) { for (int q = 0; q < 3; q++) if (*FXD[f[i].type].p[q]) { Rc s = { x + 8, y, w - 8, 15 }; byteSlider(id + 1 + q, s, FXD[f[i].type].p[q], fxText(f[i].type, q, f[i].p[q]).c_str(), f[i].p[q], FXD[f[i].type].def[q], c); y += 16; } y += 1; filtRows(id + 4, x + 8, y, w - 8, f[i].flt, c, fxAdds(f[i].type) ? "what this effect adds" : "this effect"); y += 3; }
    }
}
// chromatic: every node carries its own notes. One-shot: every node is a hit, tuned up or down from the circle's own pitch.
// Any instrument can be either; switching keeps the tune (a chord keeps only its first note)
static void setMode(Circle& c, bool chromatic) {
    snap(); bool pitched = PRE[c.inst].poly != 0; if (chromatic) { c.lo = (u8)tonicNear(P, pitched ? PRE[c.inst].lo : 54); c.range = 24; c.r = tmax(c.r, 150.0f); } int base = pitched ? c.lo : 60;
    for (Pattern& p : c.p) for (Node& n : p.s) if (n.on) { if (chromatic) { n.n = 1; n.note[0] = (u8)clampi(snapNote(P, base + n.tune), 12, 120); n.tune = 0; } else n.tune = (i8)clampi(n.note[0] - base, -24, 24); } c.poly = chromatic; selK = 0; mark();
}
static void settings(const float x, float& y, const float w);
static float g_scroll[3], g_tall[3];
static void inspector() {
    float x = LW - RIGHTW, w = RIGHTW - 16, y = TOP + 32; g.rect(x, TOP, RIGHTW, LH - TOP, PANEL); x += 8;
    static const char* TN[3] = { "NODE", "CIRCLE", "MASTER" }; if (tab == 0 && !selNode()) tab = selC >= 0 ? 1 : 2; if (tab == 1 && selC < 0) tab = 2;
    // the settings scroll behind the tabs when they don't fit. The bars above and below are drawn later and cover what sticks out
    const int tb = tab; Rc view = { x - 8, y - 4, RIGHTW, LH - BOT - y + 4 }; const float room = view.h - 6, most = tmax(0.0f, g_tall[tb] - room); float& sc = g_scroll[tb];
    if (most > 0) {
        Rc bar = { LW - 8, view.y, 8, view.h }; int id = ID_INSP + 5; float th = tmax(24.0f, view.h * room / g_tall[tb]); static float grab; bool h = hot(bar, id); if (h) g_hint = "Drag to scroll. The wheel works too, between the sliders";
        float ty = bar.y + sc / most * (view.h - th); if (h && in.lp) { g_active = id; grab = MY >= ty && MY < ty + th ? MY - ty : th / 2; } if (g_active == id) sc = (MY - grab - bar.y) / (view.h - th) * most; g.rect(LW - 5, bar.y + clampf(sc / most, 0, 1) * (view.h - th), 2, th, h || g_active == id ? DIM : FAINT);
    }
    sc = clampf(sc, 0, most); y -= floorf(sc); float y0 = y; g_clip = view; settings(x, y, w); g_tall[tb] = y - y0; if (most > 0 && hot(view) && in.wheel != 0) { sc = clampf(sc - in.wheel * 48, 0, most); in.wheel = 0; } g_clip = Rc{ -1e6f, -1e6f, 2e6f, 2e6f };
    g.rect(x - 8, TOP, RIGHTW, 28, PANEL); g.rect(x - 8, TOP, 1, LH - TOP - BOT, EDGE); y = TOP + 6;
    for (int i = 0; i < 3; i++) { Rc r = { x + i * (w + 4) / 3, y, (w + 4) / 3 - 4, 18 }; bool en = i == 2 || (i == 1 ? selC >= 0 : selNode() != 0); if (button(ID_INSP + i, r, TN[i], tab == i, i == 2 ? "Filters and effects on the whole song" : i ? "The selected circle" : "The selected node", ACC, en)) tab = i; }
}
static void settings(const float x, float& y, const float w) {
    int id = ID_INSP + 10; const int fid = ID_FX + 70; auto row = [&](float h = KNOBH) { Rc r = { x, y, w, h }; y += h + 2; return r; };
    if (tab == 2) { g.text(x, y, "Filters on everything", DIM); y += 14; filtRows(fid, x, y, w, P.mflt, ACC, "the whole song"); filtGraph(x, y, w, P.mflt, ACC); y += 6; g.text(x, y, "Effects on everything", DIM); y += 14; fxList(x, y, w, P.mfx, ACC); return; }
    Circle& c = P.c[selC]; Col col = colOf(c.inst);
    if (tab == 1) {
        nameField(id, row(), c.name, sizeof c.name, "Click to rename. Enter when done", typed(c)); Rc r = row();
        if (drop(id + 1, r, "SOUND", PRE[c.inst].name, genre == G_TRAP ? "Swap the instrument, keep the patterns. Lists the open drawer on the left, or this sound's own" : "Swap the instrument, keep the patterns. Lists the genre picked on the left")) { const int from = openCat >= 0 && catGenre(openCat) == genre ? openCat : PRE[c.inst].cat; std::vector<std::string> l; std::vector<Col> t; std::vector<int> pick; int now = -1; for (int i = 0; i < NPRE; i++) if (genre == G_TRAP ? PRE[i].cat == from : catGenre(PRE[i].cat) == genre) { if (i == c.inst) now = (int)pick.size(); pick.push_back(i); l.push_back(PRE[i].name); t.push_back(hexc(CATCOL[PRE[i].cat])); } int ci = selC; popup(r.x - (genre == G_TRAP ? 130 : 260), r.y, l, now, [ci, pick](int row) { const int k = pick[row]; snap(); Circle& z = P.c[ci]; const int was = z.inst; bool same = !strcmp(z.name, PRE[z.inst].name), kin = PRE[z.inst].poly == PRE[k].poly; if (!kin || (PRE[k].poly && abs((int)z.lo - (int)PRE[k].lo) > 11)) { int old = z.lo; u8 md = z.poly; setInst(P, z, k); if (kin) z.poly = md; int sh = z.lo - old; if (z.poly) for (Pattern& p : z.p) for (Node& n : p.s) for (u8& q : n.note) q = (u8)snapNote(P, clampi(q + sh / 12 * 12, z.lo, z.lo + z.range)); } else z.inst = (u16)k; if (same) snprintf(z.name, sizeof z.name, "%s", PRE[k].name); for (float& q : z.k) q = 0.5f; applyKit(z, was); hearInst(k); mark(); }, t); }
        { Rc q = { x, y, (w - 3) / 2, 18 }; if (button(id + 42, q, "CHROMATIC", c.poly != 0, "Rings are pitches: notes, chords and note lengths", col) && !c.poly) setMode(c, true); q.x += q.w + 3; if (button(id + 43, q, "ONE-SHOT", !c.poly, "One ring of plain hits, like a drum. Each node can still be tuned", col) && c.poly) setMode(c, false); y += 21; }
        slider(id + 2, row(), "LEVEL", F("%d%%", (int)lroundf(c.vol * 100)), c.vol, 0.75f, col); float t = c.pan * 0.5f + 0.5f; if (slider(id + 3, row(), "PAN", panText(c.pan).c_str(), t, 0.5f, col)) c.pan = t * 2 - 1;
        if (c.poly) slider(id + 4, row(), "GLIDE", c.glide > 0.01f ? F("%d%%", (int)lroundf(c.glide * 100)) : "OFF", c.glide, 0, col);
        float bw = (w - 9) / 4; Rc b = { x, y, bw, 18 }; auto tog = [&](int n, const char* l, u8& v, const char* h, Col k) { b.x = x + n * (bw + 3); if (button(id + 5 + n, b, l, v != 0, h, k)) { snap(); v ^= 1; mark(); } }; tog(0, "MUTE", c.mute, "Silence this circle", RED); tog(1, "SOLO", c.solo, "Hear only the soloed circles", ACC); tog(2, "MONO", c.mono, "A new note cuts off the last one", col);
        b.x = x + 3 * (bw + 3); if (button(id + 8, b, c.range > 12 ? "2 OCT" : "1 OCT", false, "How many octaves the rings cover", ACC, c.poly != 0)) { snap(); c.range = c.range > 12 ? 12 : 24; mark(); } y += 22;
        if (c.poly) { Rc o = { x, y, (w - 3) / 2, 17 }; if (button(id + 9, o, "OCTAVE -", false, "Everything in this circle an octave down", ACC, c.lo >= 24)) { snap(); c.lo -= 12; for (Pattern& p : c.p) for (Node& n : p.s) for (u8& q : n.note) q = (u8)clampi(q - 12, 12, 120); mark(); } o.x += o.w + 3; if (button(id + 10, o, "OCTAVE +", false, "Everything in this circle an octave up", ACC, c.lo <= 88)) { snap(); c.lo += 12; for (Pattern& p : c.p) for (Node& n : p.s) for (u8& q : n.note) q = (u8)clampi(q + 12, 12, 120); mark(); } y += 21; }
        if (const Fig* fg = LOOK.fig[c.inst]) { static const char* FH[4] = { "", "One note plays a whole chord out of the song's scale. Draw a chord yourself and it plays yours", "A note is arpeggiated for as long as it lasts. Draw a chord and it runs through that", "A quiet answer follows every note" }; u8 on = !c.plain; Rc q = { x, y, w, 17 }; if (button(id + 45, q, F("%s: %s", FIGNAME[fg->kind], on ? "ON" : "OFF"), on != 0, FH[fg->kind], col)) { snap(); c.plain ^= 1; mark(); } y += 21; }
        const char* const* KN = KNOBNAME[PRE[c.inst].kind]; for (int i = 0; i < KNOBS && KN[i]; i++) { Rc q = { x + (i & 1) * (w / 2 + 1), y, w / 2 - 1, 16 }; slider(id + 20 + i, q, KN[i], rel(c.k[i]).c_str(), c.k[i], 0.5f, col); if (i & 1) y += 18; } y += 3;
        { g.text(x, y + 4, "FILTERS", DIM); Rc q = { x + w - 90, y, 90, 17 }; if (button(id + 44, q, "LOWS MONO", c.lowmono != 0, "Keeps everything under 500 Hz in the middle, whatever the effects and the pan do. Above that stays wide", col)) { snap(); c.lowmono ^= 1; mark(); } y += 20; filtRows(fid, x, y, w, c.flt, col, "this circle"); filtGraph(x, y, w, c.flt, col); y += 3; }
        fxList(x, y, w, c.fx, col); Rc d = { x, y + 2, (w - 3) / 2, 18 }; y += 24; if (button(id + 40, d, "DUPLICATE", false, "A copy of this circle with all its patterns")) { dupCircle(); return; } d.x += d.w + 3; if (button(id + 41, d, "DELETE", false, "Take this circle off the map")) delCircle(); return;
    }
    Node& n = *selNode(); int pi = patOf(selC); g.text(x, y, F("%s   %d.%d", shown(c.name, typed(c)), pi + 1, selS + 1), INK); y += 14; int v = n.vel;
    if (intSlider(id + 50, row(), "LOUDNESS", F("%d", v), v, 1, 100, 80, col)) n.vel = (u8)v; v = n.chance; if (intSlider(id + 51, row(), "CHANCE", F("%d%%", v), v, 1, 100, 100, col, "How often it plays when the hand comes round")) n.chance = (u8)v;
    v = n.rep; if (intSlider(id + 52, row(), "REPEAT", F("x%d", v), v, 1, 8, 1, col, "Stutters: several quick hits in one step")) n.rep = (u8)v; v = n.pan; if (intSlider(id + 53, row(), "PAN", panText(v / 100.0f).c_str(), v, -100, 100, 0, col)) n.pan = (i8)v;
    v = (int)lroundf(n.len * 4); if (intSlider(id + 54, row(), "LENGTH", F("%.2f", n.len), v, 1, tmax(4, pattern(selC).div * 4), 4, col, "In steps")) n.len = v / 4.0f;
    if (!c.poly) { v = n.tune; if (intSlider(id + 55, row(), "TUNE", F("%+d", v), v, -24, 24, 0, col, "In semitones")) n.tune = (i8)v; }
    else {
        g.text(x, y + 4, "NOTES", DIM); float cx = x + 44; int kill = -1; for (int i = 0; i < n.n; i++) { Rc r = { cx, y, 27, 17 }; if (button(id + 60 + i, r, noteName(n.note[i]).c_str(), i == clampi(selK, 0, n.n - 1), "Click to pick, right-click to take it out", col)) { selK = i; hear(selC, selS, n.note[i]); } if (hot(r, id + 60 + i) && in.rp && n.n > 1) kill = i; cx += 30; }
        if (kill >= 0) { snap(); for (int k = kill; k + 1 < n.n; k++) n.note[k] = n.note[k + 1]; n.n--; mark(); } y += 21; static const char* CH[4] = { "TRIAD", "7TH", "SUS", "OCTAVE" }; static const int DG[4][3] = { { 2, 4, 0 }, { 2, 4, 6 }, { 3, 4, 0 }, { 0, 0, 0 } };
        for (int i = 0; i < 4; i++) {
            Rc r = { x + i * (w + 3) / 4, y, (w + 3) / 4 - 3, 17 }; if (!button(id + 70 + i, r, CH[i], false, "Build a chord on the picked note")) continue; snap(); int root = n.note[clampi(selK, 0, n.n - 1)]; n.n = 1; n.note[0] = (u8)root; selK = 0; bool all = P.scale == 8; static const int CR[3][3] = { { 4, 7, 0 }, { 4, 7, 11 }, { 5, 7, 0 } };
            if (i == 3) { if (root + 12 <= 120) n.note[n.n++] = (u8)(root + 12); } else for (int q = 0; q < 3 && DG[i][q]; q++) { int t = root; if (all) t = root + CR[i][q]; else for (int s = 0; s < DG[i][q]; s++) do t++; while (!inScale(P, t)); if (t <= 120) n.note[n.n++] = (u8)t; } hear(selC, selS); mark();
        } y += 22;
    }
    y += 2; g.text(x, y, "Filters on this node only", DIM); y += 14; filtRows(fid, x, y, w, n.flt, col, "this node"); filtGraph(x, y, w, n.flt, col); y += 4; g.text(x, y, "Effects on this node only", DIM); y += 14; fxList(x, y, w, n.fx, col);
}

// ------------------------------------------------------------------ files
static std::string g_auto() { return std::string(g_dir) + "\\autosave.ggt"; }
static void title() { static std::string last; const char* b = strrchr(g_file, '\\'); std::string t = std::string(*g_file ? (b ? b + 1 : g_file) : "untitled") + (g_unsaved ? " *" : "") + " - ggtracker"; if (t != last && g_hwnd) { SetWindowTextA(g_hwnd, t.c_str()); last = t; } }
static bool ask(bool save, const char* filter, const char* ext, char* path) { OPENFILENAMEA o = {}; o.lStructSize = sizeof o; o.hwndOwner = g_hwnd; o.lpstrFilter = filter; o.lpstrFile = path; o.nMaxFile = MAX_PATH; o.lpstrDefExt = ext; o.Flags = OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST); bool ok = (save ? GetSaveFileNameA(&o) : GetOpenFileNameA(&o)) != 0; in.ld = in.rd = in.md = false; return ok; }
static const char* GGT = "ggtracker song\0*.ggt\0All files\0*.*\0";
static void fresh() { if (g_want) play(false); cur = selB = 0; selC = selS = -1; tab = 2; memset(lastPat, 0, sizeof lastPat); g_refit = true; mark(); }
static void newSong() { snap(); blankProject(P); *g_file = 0; fresh(); say("A blank map. Undo brings the old song back"); }
static void openSong() { char p[MAX_PATH] = ""; if (!ask(false, GGT, "ggt", p)) return; Project q; if (!loadProject(q, p)) { say("That isn't a ggtracker song"); return; } snap(); P = q; strcpy(g_file, p); fresh(); g_unsaved = false; }
static void saveSong(bool as) { if (as || !*g_file) { char p[MAX_PATH]; strcpy(p, *g_file ? g_file : "song.ggt"); if (!ask(true, GGT, "ggt", p)) return; strcpy(g_file, p); } if (saveProject(P, g_file)) { g_unsaved = false; say("Saved"); } else say("Could not write that file"); }
static void wavOut() {
    if (job) return; char p[MAX_PATH] = "song.wav"; if (!ask(true, "WAV\0*.wav\0", "wav", p)) return; job = new Bounce(); job->P = P; if (!g_song) job->P.track.clear(); job->seq = cur; strcpy(job->path, p); job->done = job->ok = 0; job->prog = 0; jobTh = CreateThread(0, 0, bounceThread, job, 0, 0); if (!jobTh) { delete job; job = 0; say("Could not start the export"); }
}

// ------------------------------------------------------------------ top: transport and song settings
static void topBar() {
    g.rect(0, 0, LW, TOP, PANEL); g.rect(0, TOP - 1, LW, 1, EDGE); float x = 6; int id = ID_TOP; auto r = [&](float w) { Rc q = { x, 7, w, 20 }; x += w + 4; return q; };
    if (button(id, r(58), g_want ? "STOP" : "PLAY", g_want, "Start or stop (Space)", PLAYC)) play(!g_want);
    bool was = g_song; if (button(id + 1, r(40), "LOOP", !g_song, "Go round and round one sequence")) g_song = false; if (button(id + 2, r(44), "SONG", g_song, "Play the track below from the selected block", ACC, !P.track.empty() || g_song)) g_song = true; if (was != g_song && g_want) play(true); x += 4;
    int v = (int)lroundf(P.bpm); if (intSlider(id + 3, r(108), "BPM", F("%d", v), v, 40, 240, 120, ACC)) P.bpm = (float)v; slider(id + 4, r(108), "SWING", F("%d%%", (int)lroundf(P.swing * 100)), P.swing, 0, ACC);
    Rc q = r(56); if (drop(id + 5, q, "KEY", NOTENAME[P.key], "The home note")) popup(q.x, q.y + 21, std::vector<std::string>(NOTENAME, NOTENAME + 12), P.key, [](int k) { snap(); P.key = k; mark(); });
    q = r(86); if (drop(id + 6, q, "", SCALES[P.scale].name, "Which notes belong")) { std::vector<std::string> l; for (const ScaleDef& s : SCALES) l.push_back(s.name); popup(q.x, q.y + 21, l, P.scale, [](int k) { snap(); P.scale = k; mark(); }); }
    if (button(id + 7, r(44), "SNAP", P.snap != 0, "Only show rings that are in the scale")) { snap(); P.snap ^= 1; mark(); } slider(id + 8, r(104), "VOLUME", F("%d", (int)lroundf(P.master * 100)), P.master, 0.8f, ACC);
    float ex = LW - 6; auto rr = [&](float w) { ex -= w; Rc z = { ex, 7, w, 20 }; ex -= 4; return z; };
    if (button(id + 14, rr(40), job ? F("%d%%", (int)(job->prog * 100)) : "WAV", job != 0, g_song ? "Export the whole track as a WAV" : "Export this sequence as a WAV")) wavOut(); if (button(id + 13, rr(42), "SAVE", false, "Save the song (Ctrl+S)")) saveSong(false); if (button(id + 12, rr(42), "OPEN", false, "Open a song (Ctrl+O)")) openSong(); if (button(id + 11, rr(38), "NEW", false, "Start with an empty map")) newSong();
    if (button(id + 10, rr(42), "REDO", false, "Ctrl+Y", ACC, !redoL.empty())) redo(); if (button(id + 9, rr(42), "UNDO", false, "Ctrl+Z", ACC, !undoL.empty())) undo();
    float sw = ex - x - 4; if (sw > 30) { Rc s = { x + 2, 7, tmin(sw, 220.0f), 20 }; g.rect(s.x + 2, s.y + 10, s.w - 4, 1, EDGE); if (A.ok) { float sc[Audio::FR], pk; EnterCriticalSection(&A.cs); memcpy(sc, A.scope, sizeof sc); pk = A.peak; LeaveCriticalSection(&A.cs); int n = (int)s.w - 4; Col c = pk > 0.97f ? RED : PLAYC; for (int i = 0; i < n; i++) { float a = clampf(sc[i * Audio::FR / n], -1, 1) * 8; g.rect(s.x + 2 + i, s.y + 10 + tmin(a, 0.0f) - 0.5f, 1, fabsf(a) + 1, c); } } }
}

// ------------------------------------------------------------------ bottom: sequences, patterns, the track
static float g_trackX; static int blockW(const Block& b) { return tmax(64, P.seq[b.seq].bars * b.rep * 9); }
static void pickSeq(int i) { if (i < 0 || i >= (int)P.seq.size()) return; if (g_want && !g_song) { Cmd c = {}; c.type = CMD_QUEUE; c.a = i; A.send(c); if (!A.ok) cur = i; } else { cur = i; if (g_song) { g_song = false; if (g_want) play(true); } } selS = -1; }
static void bottom() {
    float y0 = LH - BOT, y = y0 + 6; g.rect(0, y0, LW, BOT, PANEL); g.rect(0, y0, LW, 1, EDGE); float x = 8, right = LW - 6; int id = ID_SEQ; g.text(x, y + 5, "SEQUENCES", DIM); x = 82;
    int ns = (int)P.seq.size(); float tail = 352, cw = clampf((right - tail - x) / ns, 26, 88);
    for (int i = 0; i < ns; i++) { Rc r = { x, y, cw - 3, 18 }; bool q = pos.queued == i && pos.block < 0 && g_want; if (button(id + 10 + i, r, g.fit(shown(P.seq[i].name, typed(P.seq[i])), cw - 8).c_str(), i == cur, "Look at this sequence. While playing it takes over at the next bar", q && fmod(g_time, 0.4) < 0.2 ? PLAYC : ACC)) pickSeq(i); if (q) g.rect(r.x, r.y + 19, r.w, 2, PLAYC); x += cw; }
    x = right - tail + 6; { Rc r = { x, y, 96, 18 }; nameField(id, r, P.seq[cur].name, sizeof P.seq[cur].name, "Click to rename the sequence", typed(P.seq[cur])); x += 99; }
    { Rc r = { x, y, 82, 18 }; int b = P.seq[cur].bars; if (intSlider(id + 1, r, "BARS", F("%d", b), b, 1, 32, 4, ACC, "How long the sequence is")) P.seq[cur].bars = (u8)b; x += 85; }
    { Rc r = { x, y, 38, 18 }; bool room = ns < 64; if (button(id + 2, r, "NEW", false, "An empty sequence", ACC, room)) { snap(); P.seq.push_back(newSeq(F("SEQ %d", ns + 1), 4)); mark(); pickSeq(ns); } r.x += 41; r.w = 44; if (button(id + 3, r, "COPY", false, "A copy to change. Both use the same patterns", ACC, room)) { snap(); Seq s = P.seq[cur]; snprintf(s.name, sizeof s.name, "%s", F("SEQ %d", ns + 1)); P.seq.push_back(s); mark(); pickSeq(ns); }
      r.x += 47; r.w = 52; if (button(id + 4, r, "DELETE", false, "Throw this sequence away", ACC, ns > 1)) { snap(); int k = cur; P.seq.erase(P.seq.begin() + k); for (size_t i = 0; i < P.track.size();) { if (P.track[i].seq == k) P.track.erase(P.track.begin() + i); else { if (P.track[i].seq > k) P.track[i].seq--; i++; } } if (P.track.empty()) g_song = false; fixSel(); mark(); } }

    y += 26; id = ID_PAT;
    if (selC < 0) g.text(8, y + 5, "PATTERNS   click the middle of a circle to choose what it plays in this sequence", DIM);
    else {
        Circle& c = P.c[selC]; Col col = colOf(c.inst); g.text(8, y + 5, g.fit(shown(c.name, typed(c)), 70).c_str(), INK); x = 82; int on = P.seq[cur].pat[selC]; { Rc r = { x, y, 34, 18 }; if (button(id, r, "OFF", on < 0, "This circle sits this sequence out", DIM) && on >= 0) { snap(); patOf(selC); P.seq[cur].pat[selC] = -1; mark(); } x += 37; }
        for (int i = 0; i < PATS; i++) { Rc r = { x, y, 24, 18 }; if (button(id + 1 + i, r, F("%d", i + 1), on == i, "The pattern this circle plays in this sequence. A bar underneath means it has something in it", col)) { snap(); P.seq[cur].pat[selC] = (i8)i; selS = -1; mark(); } if (patUsed(c.p[i])) g.rect(x + 4, y + 19, 16, 2, col); x += 26; } x += 6;
        Pattern& p = pattern(selC); Rc r = { x, y, 82, 18 };
        if (drop(id + 20, r, "STEPS", F("%d", p.div), tripText(p))) { std::vector<std::string> l; std::vector<int> v; int k = -1; for (int i = 1; i <= STEPS; i++) if (c.unlocked || pow2(i)) { if (i == p.div) k = (int)v.size(); v.push_back(i); l.push_back(F("%d", i)); } int ci = selC, pi = patOf(selC); popup(r.x, r.y, l, k, [ci, pi, v](int q) { snap(); setSteps(ci, pi, v[q]); }); } x += 85;
        r.x = x; r.w = 66; if (button(id + 40, r, c.unlocked ? "UNLOCKED" : "4/4 LOCK", !c.unlocked, c.unlocked ? "Any number of steps from 1 to 32. Click to lock this circle to 2 4 8 16 32" : "Steps are 2 4 8 16 or 32. Click to unlock this circle and use any number, like 6", col)) toggleLock(selC); x += 69;
        r.x = x; r.w = 126; if (drop(id + 21, r, "SPIN", SPINNAME[p.turn], "1/16 steps: more steps make a longer, slower trip. Fit 1 bar: always one bar, however many steps")) { std::vector<std::string> l(SPINNAME, SPINNAME + SPINS); int ci = selC, pi = patOf(selC); popup(r.x, r.y, l, p.turn, [ci, pi](int q) { snap(); P.c[ci].p[pi].turn = (u8)q; mark(); }); } x += 129;
        auto bt = [&](int n, const char* t, float w, const char* h, bool en = true) { Rc q = { x, y, w, 18 }; x += w + 3; return x < right + 4 && button(id + 22 + n, q, t, false, h, ACC, en); };
        for (int dir = 0; dir < 2; dir++) if (bt(dir, dir ? ">" : "<", 20, "Turn the whole pattern one step")) { snap(); Pattern o = p; for (int i = 0; i < p.div; i++) p.s[(i + (dir ? 1 : p.div - 1)) % p.div] = o.s[i]; selS = -1; mark(); }
        if (bt(2, "SPREAD", 56, "Space a number of hits as evenly as they'll go")) { std::vector<std::string> l; for (int i = 1; i <= p.div; i++) l.push_back(F("%d hits", i)); int ci = selC, pi = patOf(selC); popup(x - 59, y, l, -1, [ci, pi](int q) { snap(); wake(ci); Circle& c = P.c[ci]; Pattern& p = c.p[pi]; int k = q + 1; Node src = emptyNode(); src.note[0] = c.poly ? c.lo : 60; for (int i = p.div - 1; i >= 0; i--) if (p.s[i].on) src = p.s[i]; src.on = 1; for (int i = 0; i < p.div; i++) p.s[i] = i * k % p.div < k ? src : emptyNode(); selS = -1; mark(); }); }
        if (bt(3, "COPY", 44, "Copy this pattern (Ctrl+C)")) { clip = p; clipOn = true; say("Pattern copied"); } if (bt(4, "PASTE", 46, "Paste over this pattern (Ctrl+V)", clipOn)) { snap(); p = clip; if (!pow2(p.div)) c.unlocked = 1; selS = -1; mark(); } if (bt(5, "CLEAR", 46, "Empty this pattern")) { snap(); for (Node& n : p.s) n = emptyNode(); selS = -1; mark(); }
    }

    y += 26; id = ID_TRACK; g.text(8, y + 12, "TRACK", DIM); float tx = 82, tw = right - tx, total = 90; Rc well = { tx, y, tw, 34 }; g.panel(well.x, well.y, well.w, well.h, 3, WELL, EDGE); for (const Block& b : P.track) total += blockW(b) + 3;
    if (hot(well, ID_TRACK) && in.wheel != 0 && total > tw && !(GetKeyState(VK_SHIFT) & 0x8000 && !g_test)) { bool overB = false; float bx = tx + 4 - g_trackX; for (const Block& b : P.track) { Rc r = { bx, y + 3, (float)blockW(b), 28 }; overB |= inside(r); bx += r.w + 3; } if (!overB) { g_trackX -= in.wheel * 60; in.wheel = 0; } }
    if (pos.playing && pos.block >= 0 && drag != D_BLOCK) { float bx = 0; for (int i = 0; i < pos.block && i < (int)P.track.size(); i++) bx += blockW(P.track[i]) + 3; if (bx < g_trackX || bx + 80 > g_trackX + tw) g_trackX = bx; } g_trackX = clampf(g_trackX, 0, tmax(0.0f, total - tw + 8));
    float bx = tx + 4 - g_trackX; int kill = -1, want = -1;
    for (int i = 0; i < (int)P.track.size(); i++) {
        Block& b = P.track[i]; float w = (float)blockW(b); Rc r = { bx, y + 3, w, 28 }; bx += w + 3; if (r.x + 20 < tx || r.x + r.w > tx + tw - 2) { if (r.x + r.w < tx + 4 || r.x > tx + tw - 30) continue; float a = tmax(r.x, tx + 3), z = tmin(r.x + r.w, tx + tw - 3); r.x = a; r.w = z - a; }
        bool h = hot(r, ID_TRACK), now = pos.playing && pos.block == i, sel = i == selB; Col c = hexc(CATCOL[b.seq % CAT_COUNT]); if (h && drag == D_BLOCK && i != dC) want = i;
        if (h) { g_hint = "Click to start here, drag to move it, wheel for repeats, right-click to remove"; if (in.lp) { drag = D_BLOCK; g_active = ID_TRACK; dC = i; dMoved = false; selB = i; } if (in.rp) kill = i; if (in.wheel != 0) { wheelSnap(ID_TRACK + 1); b.rep = (u8)clampi(b.rep + (in.wheel > 0 ? 1 : -1), 1, 32); in.wheel = 0; mark(); } }
        g.panel(r.x, r.y, r.w, r.h, 4, wash(c, now ? 0.46f : h ? 0.32f : 0.20f), sel ? INK : wash(c, 0.7f)); g.text(r.x + 6, r.y + 4, g.fit(shown(P.seq[b.seq].name, typed(P.seq[b.seq])), r.w - 10).c_str(), INK); g.text(r.x + 6, r.y + 16, g.fit(F("x%d", b.rep), r.w - 10).c_str(), DIM);
        if (now) { float f = (float)((pos.rep + pos.tick / (P.seq[b.seq].bars * BAR)) / b.rep); g.rect(r.x + clampf(f, 0, 1) * (r.w - 2), r.y, 2, r.h, INK); }
    }
    if (drag == D_BLOCK) { if (want >= 0 && dC < (int)P.track.size()) { bool right_ = want > dC; float wx = tx + 4 - g_trackX; for (int i = 0; i < want; i++) wx += blockW(P.track[i]) + 3; float mid = wx + blockW(P.track[want]) * 0.5f; if (right_ ? MX > mid : MX < mid) { if (!dMoved) { snap(); dMoved = true; } Block b = P.track[dC]; P.track.erase(P.track.begin() + dC); P.track.insert(P.track.begin() + want, b); dC = selB = want; mark(); } }
        if (!in.ld) { drag = D_NONE; if (!dMoved && dC < (int)P.track.size()) { if (g_want && g_song) { Cmd c = {}; c.type = CMD_QUEUE; c.a = dC; A.send(c); } else { g_song = true; cur = P.track[dC].seq; selS = -1; if (g_want) play(true); } } dC = -1; } }
    if (kill >= 0) { snap(); P.track.erase(P.track.begin() + kill); if (P.track.empty()) { g_song = false; if (g_want) play(true); } fixSel(); mark(); }
    if (bx < tx + tw - 84) { Rc r = { bx, y + 3, 80, 28 }; if (button(ID_TRACK + 2, r, P.track.empty() ? "+ START" : "+ ADD", false, "Put the sequence you're looking at on the end of the track", ACC, P.track.size() < 512)) { snap(); Block b = { (u8)cur, 1 }; P.track.push_back(b); selB = (int)P.track.size() - 1; mark(); } }
}

static void toggleFull() { static WINDOWPLACEMENT wp = { sizeof wp }; DWORD st = GetWindowLongA(g_hwnd, GWL_STYLE); if (st & WS_OVERLAPPEDWINDOW) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_hwnd, &wp); GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); } else { SetWindowLongA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &wp); SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); } }

static void keys() {
    if (g_edit.id || g_active || drag) return; bool ctrl = !g_test && (GetKeyState(VK_CONTROL) & 0x8000), shift = !g_test && (GetKeyState(VK_SHIFT) & 0x8000); std::vector<int> l = in.keys;
    if (g_pop.open) return;
    for (int k : l) {
        if (ctrl) { if (k == 'Z') { if (shift) redo(); else undo(); } if (k == 'Y') redo(); if (k == 'S') saveSong(shift); if (k == 'O') openSong(); if (k == 'N') newSong(); if (k == 'D') dupCircle(); if (k == 'C' && selC >= 0) { clip = pattern(selC); clipOn = true; say("Pattern copied"); } if (k == 'V' && selC >= 0 && clipOn) { snap(); wake(selC); pattern(selC) = clip; if (!pow2(clip.div)) P.c[selC].unlocked = 1; selS = -1; mark(); } continue; }
        if (k == VK_SPACE) play(!g_want); if (k == VK_RETURN) { if (g_song || !P.track.empty()) { g_song = !g_song; if (g_want) play(true); } } if (k == VK_DELETE || k == VK_BACK) delSel(); if (k == VK_HOME) fitView(); if (k == VK_F11 && !g_test) toggleFull(); if (k == VK_ESCAPE) { selC = selS = -1; tab = 2; }
        if (k >= '1' && k <= '9') pickSeq(k - '1'); if (selC >= 0 && (k == 'M' || k == 'S')) { snap(); u8& v = k == 'M' ? P.c[selC].mute : P.c[selC].solo; v ^= 1; mark(); }
        if (Node* n = selNode()) { int d = k == VK_UP ? 1 : k == VK_DOWN ? -1 : 0; if (d) { snap(); if (P.c[selC].poly) { u8& q = n->note[clampi(selK, 0, n->n - 1)]; int t = q + d; while (P.snap && t > 12 && t < 120 && !inScale(P, t)) t += d; q = (u8)clampi(t, 12, 120); } else n->tune = (i8)clampi(n->tune + d, -24, 24); hear(selC, selS); mark(); } }
    }
}

static void frame(float dt, float W, float H) {
    (void)dt; float ui = tmax(1.0f, floorf(tmin(W / 1200.0f, H / 680.0f))); g.v.clear(); g.s = ui; LW = floorf(W / ui); LH = floorf(H / ui); MX = in.px / ui; MY = in.py / ui; g_hint.clear(); g_modal = g_pop.open;
    if (!g_test) { memset(lev, 0, sizeof lev); pos = A.where(P.bpm, lev); }
    if (pos.playing) g_seen = true; else if (g_want && g_seen && A.ok) g_want = false;
    if (pos.playing && g_want && pos.seq >= 0 && pos.seq < (int)P.seq.size() && pos.seq != cur && !drag && !g_active) { cur = pos.seq; selS = -1; }
    fixSel(); keys(); if (g_refit) { fitView(); g_refit = false; }
    if (job && job->done) { WaitForSingleObject(jobTh, INFINITE); CloseHandle(jobTh); say(job->ok ? F("Wrote %s", strrchr(job->path, '\\') ? strrchr(job->path, '\\') + 1 : job->path) : "Could not write the WAV"); delete job; job = 0; }
    map(); instruments(); inspector(); topBar(); bottom(); fixSel();
    if (drag == D_INST) {
        Col c = colOf(dInst); bool over = inside(mapRc()); if (hypotf(MX - dX, MY - dY) > 4) { float r = (PRE[dInst].poly ? 170 : 105) * (over ? zoom : 0.25f); g.disc(MX, MY, r, alpha(c, 0.15f)); g.ring(MX, MY, r, 1.5f, c); g.text(MX, MY - 4, PRE[dInst].name, INK, 1); }
        if (!in.ld) { drag = D_NONE; if (over) addCircle(dInst, wldX(MX), wldY(MY)); }
    }
    Rc m = mapRc(); std::string t = g_time - g_msgAt < 3 ? g_msg : g_hint; if (!t.empty()) { float w = g.textW(t.c_str()) + 14.0f; g.panel(m.x + 6, m.y + m.h - 23, w, 17, 5, alpha(PANEL, 0.94f), EDGE); g.text(m.x + 13, m.y + m.h - 19, t.c_str(), INK); }
    popupFrame(); if (!in.ld && !in.rd && !in.md) g_active = 0;
    in.lp = in.lr = in.rp = in.rr = in.mp = false; in.wheel = 0; in.keys.clear(); in.chars.clear();
    if (g_dirty) { A.setProject(P); g_dirty = false; } if (!g_test) title();
    memset(&g_push, 0, sizeof g_push); g_push.res[0] = W; g_push.res[1] = H; g_push.res[2] = (float)fmod(g_time, 3600.0); g_push.res[3] = ui; if (!g_test) R.frame(g.v, g_push);
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto at = [&]() { in.px = (float)GET_X_LPARAM(l); in.py = (float)GET_Y_LPARAM(l); }; auto up = [&]() { if (!in.ld && !in.rd && !in.md) ReleaseCapture(); };
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_GETMINMAXINFO: { MINMAXINFO* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = 1150; mm->ptMinTrackSize.y = 720; return 0; }
    case WM_MOUSEMOVE: at(); return 0;
    case WM_LBUTTONDOWN: at(); SetCapture(h); in.ld = in.lp = true; return 0;
    case WM_LBUTTONUP: at(); in.ld = false; in.lr = true; up(); return 0;
    case WM_RBUTTONDOWN: at(); SetCapture(h); in.rd = in.rp = true; return 0;
    case WM_RBUTTONUP: at(); in.rd = false; in.rr = true; up(); return 0;
    case WM_MBUTTONDOWN: at(); SetCapture(h); in.md = in.mp = true; return 0;
    case WM_MBUTTONUP: at(); in.md = false; up(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.0f; return 0;
    case WM_KEYDOWN: if (!(l & (1 << 30)) || w == 'Z' || w == 'Y' || w == VK_UP || w == VK_DOWN) in.keys.push_back((int)w); return 0;
    case WM_CHAR: in.chars += (char)w; return 0;
    case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU) return 0; break;
    case WM_KILLFOCUS: in.ld = in.rd = in.md = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    g_test = strstr(cmd, "--selftest") != 0; SetProcessDPIAware(); GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) *s = 0; }
    g.initFont(); pos.block = pos.queued = -1; if (g_test) demoProject(P); else if (!loadProject(P, g_auto().c_str())) blankProject(P); if (!g_test && __argc > 1 && __argv[1][0] != '-') { Project q; if (loadProject(q, __argv[1])) { P = q; snprintf(g_file, sizeof g_file, "%s", __argv[1]); } }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "ggtracker"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); int k = tmax(1, tmin((int)(wa.right - wa.left) / 1280, (int)(wa.bottom - wa.top - 32) / 720)); RECT r = { 0, 0, 1280 * k, 720 * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
    R.fontPx = g.atlas.data(); R.fontW = Draw::AW; R.fontH = (u32)g.atlasH; g_hwnd = CreateWindowA("ggtracker", "ggtracker", WS_OVERLAPPEDWINDOW, wa.left + tmax(0L, ((wa.right - wa.left) - ww) / 2), wa.top + tmax(0L, ((wa.bottom - wa.top) - wh) / 2), ww, wh, 0, 0, hi, 0); R.init(g_hwnd, hi);
    if (g_test) { int bad = selftest(); R.shutdown(); return bad; }
    A.start(P); if (!A.ok) say("No sound device found. You can edit, but not hear it."); ShowWindow(g_hwnd, SW_SHOW); LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double saved = 0; bool since = false;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart), 0, 0.1f); t0 = t1; g_time += dt; if (IsIconic(g_hwnd)) { Sleep(16); continue; }
        RECT rc; GetClientRect(g_hwnd, &rc); since |= g_dirty || g_unsaved; frame(dt, (float)tmax(1L, rc.right), (float)tmax(1L, rc.bottom)); if (R.dirty) Sleep(1);
        if (since && g_time - saved > 30 && !drag && !g_active) { saveProject(P, g_auto().c_str()); saved = g_time; since = false; }
    }
    if (job) { WaitForSingleObject(jobTh, INFINITE); CloseHandle(jobTh); } saveProject(P, g_auto().c_str()); A.stop(); R.shutdown(); return 0;
}
