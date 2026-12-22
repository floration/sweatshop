// game.h - screens, camera, input to tilt, scene building, trophies and saving.
#pragma once
#include "render.h"
#include "audio.h"

struct Input { bool key[256], hit[256]; float mdx, mdy, mx, my; int wheel; bool lhit, rdown, moved; float lx, ly, rx, ry; bool pOk, pBack, pStart, pRetry; int pdx, pdy; };
enum Screen { SC_TITLE, SC_MENU, SC_PLAY, SC_PAUSE, SC_RESULT, SC_FAIL };
struct Theme { vec3 a, b, c; };
enum { C_TROPHY = WORLDS, C_SET, C_QUIT, C_N };   // menu columns after the worlds
static const Theme THEMES[WORLDS] = { { {.004f,.010f,.030f}, {.020f,.085f,.26f}, {.30f,.62f,1} }, { {.018f,.004f,.030f}, {.17f,.025f,.24f}, {1,.38f,.85f} }, { {.003f,.018f,.024f}, {.018f,.19f,.22f}, {.45f,1,.95f} }, { {.026f,.010f,.003f}, {.28f,.10f,.018f}, {1,.66f,.26f} },
    { {.028f,.004f,.008f}, {.27f,.022f,.05f}, {1,.42f,.42f} }, { {.010f,.005f,.034f}, {.075f,.045f,.33f}, {.66f,.58f,1} }, { {.007f,.020f,.006f}, {.055f,.20f,.045f}, {.70f,1,.48f} }, { {.011f,.012f,.015f}, {.10f,.115f,.145f}, {.84f,.92f,1} } };
struct TrophyDef { const char* name; const char* desc; int tier; };   // tier 1 bronze 2 silver 3 gold 4 platinum
static const TrophyDef TROPHY[] = {
    { "First Pour", "Finish a board.", 1 }, { "Cell Division", "Split the mercury in two.", 1 }, { "Whole Again", "Join two parts back together.", 1 }, { "Color Theory", "Mix two dyes into a third.", 1 }, { "Cold Snap", "Freeze the mercury solid.", 1 }, { "Butterfingers", "Lose every last drop.", 1 }, { "Not a Drop", "Finish an open board without losing any.", 2 },
    { "Cast", "Finish every Cast board.", 2 }, { "Pigment", "Finish every Pigment board.", 2 }, { "Cryo", "Finish every Cryo board.", 2 }, { "Alloy", "Finish every Alloy board.", 2 }, { "Assayer", "Take gold on eight boards.", 3 }, { "White Hot", "Fill a basin with white.", 3 }, { "Liquidus", "Take gold on every board.", 4 },
    { "Flux", "Finish every Flux board.", 2 }, { "Warp", "Finish every Warp board.", 2 }, { "Brittle", "Finish every Brittle board.", 2 }, { "Pulse", "Finish every Pulse board.", 2 }, { "Refined", "Take gold on 32 boards.", 3 }, { "There and Back", "Go through a portal.", 1 } };
enum { TR_FIRST, TR_SPLIT, TR_JOIN, TR_MIX, TR_FREEZE, TR_LOSE, TR_NODROP, TR_W0, TR_W1, TR_W2, TR_W3, TR_GOLD8, TR_WHITE, TR_ALL, TR_W4, TR_W5, TR_W6, TR_W7, TR_GOLD32, TR_WARP, TR_N };   // the order is the save file's, so new ones go last
static const u32 MEDAL[5] = { 0xff585048, 0xff3a78c8, 0xffd8d0c8, 0xff30b8ff, 0xfffff0e0 };

struct Game {
    Sim sim; Surface surf; FrameIn fi; Audio* au = 0; const Font* font = 0; Input in = {}; Screen sc = SC_TITLE; bool quit = false, wantFull = false, isFull = false, cursor = true; char savePath[600] = "";
    float best[NLV] = {}; int medal[NLV] = {}; u32 troph = 0; int setMus = 6, setSfx = 8, setSens = 5, setHint = 1;   // the save file
    float t = 0, acc = 0, scT = 0, fade = 1, mstX = 0, mstZ = 0, camYaw = 0, camPitch = 0.96f, zoom = 1, blur = 0, shift = 0; vec3 focus = {}; bool snapCam = true; int level = 0, loaded = -2; int pending = -1; float pendT = 0; Theme th = THEMES[0]; int lastTick = 0;
    int cat = 0, item[C_N] = {}; float catA = 0, itemA = 0, loadT = 0; int sel = 0; struct Hot { float x, y, w, h; int id; }; std::vector<Hot> hots; struct Toast { int id; float t; }; std::vector<Toast> toasts; int newMedal = 0; bool newBest = false; float endTime = 0;
    struct Fx { vec3 p, v, c; float life, max, size, grav; int mode; }; std::vector<Fx> fx; vec3 camR, camU; int UW = 1280, UH = 720; float S = 1;
    LevelDef titleDef = { "", "", 330, 1.0f, 1, { "###########", "#rr.....bb#", "#r...S...b#", "#....^....#", "#g.......w#", "#gg.....ww#", "###########" }, {}, "" };

    void snd(int id, float g = 0.5f, vec3 p = V(-1, 0, 0), float rate = 1) { if (au) au->play(id, g, p.x >= 0 && sim.W ? (p.x / sim.W - 0.5f) * 0.9f : 0, rate); }
    // ---- save file
    void load() { FILE* f = fopen(savePath, "r"); if (!f) return; int v = 0; if (fscanf(f, "liquidus %d", &v) == 1) {
            if (v == 1) for (int i = 0; i < 16; i++) { int k = i == 15 ? 31 : i / 4 * PER + i % 4; if (fscanf(f, "%f %d", &best[k], &medal[k]) != 2) break; }   // from when there were 16 boards
            if (fscanf(f, "%u %d %d %d %d", &troph, &setMus, &setSfx, &setSens, &setHint) != 5) {} if (v == 2) { float b; int m; char nm[64]; while (fscanf(f, "%f %d %63[^\n]", &b, &m, nm) == 3) for (int i = 0; i < NLV; i++) if (!strcmp(nm, levels()[i].name)) { best[i] = b; medal[i] = m; } } } fclose(f); for (int& m : medal) m = clampi(m, 0, 3); setMus = clampi(setMus, 0, 10); setSfx = clampi(setSfx, 0, 10); setSens = clampi(setSens, 1, 10); }
    void save() { if (!savePath[0]) return; FILE* f = fopen(savePath, "w"); if (!f) return; fprintf(f, "liquidus 2\n%u %d %d %d %d\n", troph, setMus, setSfx, setSens, setHint); for (int i = 0; i < NLV; i++) if (medal[i]) fprintf(f, "%.3f %d %s\n", best[i], medal[i], levels()[i].name); fclose(f); }
    void trophy(int id) { if (sc == SC_TITLE || sc == SC_MENU || (troph >> id & 1)) return; troph |= 1u << id; Toast q = { id, 0 }; toasts.push_back(q); save(); }
    int doneIn(int w) const { int n = 0; for (int i = 0; i < PER; i++) n += medal[w * PER + i] > 0; return n; }
    bool open(int w) const { return w == 0 || doneIn(w - 1) >= 3; }

    void init(const Font* f, Audio* a) { font = f; au = a; sim.load(titleDef); loaded = -1; }
    void loadBoard(int i) { sim.load(i < 0 ? titleDef : levels()[i]); loaded = i; acc = 0; snapCam = true; fx.clear(); lastTick = 0; }
    void go(int lv) { pending = lv; pendT = 0; snd(S_START, 0.35f); }   // fade out, then start the board (or -2: back to the menu)
    void setScreen(Screen s) { sc = s; scT = 0; sel = 0; }

    // ---- drawing helpers for the 2D layer. Units are 720ths of the window height.
    void quadUi(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, u32 c0, u32 c1, float k, float a, float b) { float s = S; UiV q[4] = { { x0 * s, y0 * s, u0, v0, c0, k, a, b }, { x1 * s, y0 * s, u1, v0, c0, k, a, b }, { x1 * s, y1 * s, u1, v1, c1, k, a, b }, { x0 * s, y1 * s, u0, v1, c1, k, a, b } }; const int T[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : T) fi.ui.push_back(q[i]); }
    void rect(float x, float y, float w, float h, u32 c) { quadUi(x, y, x + w, y + h, 0, 0, 0, 0, c, c, 0, 0, 0); }
    void grad(float x, float y, float w, float h, u32 c0, u32 c1) { quadUi(x, y, x + w, y + h, 0, 0, 0, 0, c0, c1, 0, 0, 0); }
    void round(float x, float y, float w, float h, float r, u32 c0, u32 c1) { float hw = w * S / 2, hh = h * S / 2; quadUi(x, y, x + w, y + h, -hw, -hh, hw, hh, c0, c1, 2 + tmin(r * S, tmin(hw, hh)) / 1000.0f, hw, hh); }
    void glass(float x, float y, float w, float h, float r, float a = 1) { round(x - 1.2f, y - 1.2f, w + 2.4f, h + 2.4f, r + 1, rgba(1, 1, 1, 0.30f * a), rgba(1, 1, 1, 0.06f * a)); round(x, y, w, h, r, rgba(.05f, .06f, .08f, 0.80f * a), rgba(.01f, .012f, .02f, 0.86f * a)); round(x + 3, y + 3, w - 6, tmin(h * 0.45f, 60.0f), r - 2, rgba(1, 1, 1, 0.13f * a), rgba(1, 1, 1, 0.015f * a)); }
    void disc(float x, float y, float r, u32 c, float inner = 0, float part = 1) { quadUi(x - r, y - r, x + r, y + r, -1, -1, 1, 1, c, c, 3, inner, part); }
    void glow(float x, float y, float rx, float ry, u32 c) { quadUi(x - rx, y - ry, x + rx, y + ry, -1, -1, 1, 1, c, c, 4, 0, 0); }
    void glyphs(float x, float y, float size, const char* s, u32 c, float pen, float soft) {
        float u = size / 8; for (; *s; s++) { int ch = (u8)*s & 127; if (ch != ' ') { float gx = x - Font::OX * u, gy = y - Font::OY * u, w = Font::CW / Font::U * u, h = Font::CH / Font::U * u; float u0 = (ch % 16 * Font::CW + 0.5f) / Font::AW, v0 = (ch / 16 * Font::CH + 0.5f) / Font::AH; quadUi(gx, gy, gx + w, gy + h, u0, v0, u0 + (Font::CW - 1.0f) / Font::AW, v0 + (Font::CH - 1.0f) / Font::AH, c, c, 1, pen, soft); } x += font->adv[ch] * u; }
    }
    // al: 0 left, 1 middle, 2 right
    float text(float x, float y, float size, const char* s, u32 c, int al = 0, float pen = 0.52f, float shine = 0) { float w = font->width(s, size); x -= al == 1 ? w / 2 : al == 2 ? w : 0; u32 a = c & 0xff000000; glyphs(x + size * 0.05f, y + size * 0.08f, size, s, withA(0x90000000, (a >> 24) / 255.0f), pen * 0.6f, 1.3f); if (shine > 0) glyphs(x, y, size, s, (c & 0xffffff) | (u32)(shine * (a >> 24)) << 24, 0.2f, 1.8f); glyphs(x, y, size, s, c, pen, 0); return w; }
    void icon(float x, float y, float size, int id, u32 c, float pen = 0.5f, float shine = 0) { char b[2] = { (char)id, 0 }; float w = 8 * size / 8; glyphs(x - w / 2 + size * 0.05f, y - size / 2 + size * 0.07f, size, b, withA(0x90000000, (c >> 24) / 255.0f), pen * 0.6f, 1.3f); if (shine > 0) glyphs(x - w / 2, y - size / 2, size, b, (c & 0xffffff) | (u32)(shine * (c >> 24)) << 24, 0.2f, 1.8f); glyphs(x - w / 2, y - size / 2, size, b, c, pen, 0); }
    static void fmtTime(char* o, size_t n, float s) { int c = (int)(s * 100 + 0.5f); snprintf(o, n, "%d:%02d.%02d", c / 6000, c / 100 % 60, c % 100); }
    static u32 maskUi(int m, float a = 1) { vec3 c = maskColor(m); return rgba(powf(c.x, 0.45f), powf(c.y, 0.45f), powf(c.z, 0.45f), a); }
    void medalAt(float x, float y, float r, int m, float a = 1) { u32 c = withA(MEDAL[m], a); disc(x, y, r, c); disc(x, y, r * 0.78f, withA(0x50000000, a), 0.86f); glow(x - r * 0.25f, y - r * 0.35f, r * 0.7f, r * 0.5f, withA(0x90ffffff, a)); if (!m) disc(x, y, r * 0.8f, withA(0xb0100c08, a)); }

    // ---- effects
    void puff(vec3 p, vec3 c, int n, float sp, float size, float up, float life, int mode = 0) { for (int i = 0; i < n && fx.size() < 900; i++) { vec3 d = norm(V(rnd(-1, 1), rnd(-0.2f, 1), rnd(-1, 1))); Fx f = { p + d * 0.15f, d * (sp * rnd(0.4f, 1)) + V(0, up, 0), c, life * rnd(0.5f, 1), 0, size * rnd(0.5f, 1), 0, mode }; f.max = f.life; fx.push_back(f); } }
    void ring(vec3 p, vec3 c, float size) { Fx f = { p + V(0, 0.05f, 0), V(0, 0, 0), c, 0.7f, 0.7f, size, 0, 3 }; fx.push_back(f); }
    void events() {
        bool live = sc == SC_PLAY; float g = live ? 0.5f : 0.0f; vec3 white = V(.7f, .85f, 1);
        for (Event& e : sim.ev) switch (e.type) {
        case E_SPLIT: snd(S_SPLIT, g, e.p); trophy(TR_SPLIT); break; case E_JOIN: snd(S_JOIN, g, e.p); trophy(TR_JOIN); break;
        case E_MIX: snd(S_MIX, g, e.p); ring(e.p, maskColor(e.a), 1.6f); puff(e.p + V(0, .3f, 0), maskColor(e.a), 26, 2, 0.12f, 1, 0.8f); trophy(TR_MIX); break; case E_DYE: snd(S_DYE, g, e.p, 0.9f + e.a * 0.04f); puff(e.p, maskColor(e.a), 18, 1.4f, 0.10f, 1.2f, 0.7f); break; case E_WASH: snd(S_WASH, g, e.p); puff(e.p, white, 20, 1.4f, 0.10f, 1.2f, 0.7f); break;
        case E_FREEZE: if (e.a > 10) { snd(S_FREEZE, g, e.p); trophy(TR_FREEZE); } ring(e.p, V(.4f, .9f, 1), 1.5f); puff(e.p + V(0, .3f, 0), V(.5f, .9f, 1), 24, 1.6f, 0.16f, 0.5f, 1.1f, 4); break; case E_THAW: snd(S_THAW, g, e.p); puff(e.p + V(0, .2f, 0), V(1, .4f, .1f), 24, 1.2f, 0.12f, 1.6f, 0.9f); break;
        case E_DOOR: snd(S_DOOR, g, e.p, 1); snd(S_PAD, g); break; case E_GOAL: { const Goal& q = sim.goals[e.a]; snd(S_GOAL, g, e.p); ring(e.p, maskColor(q.mask), 2.6f); puff(e.p, maskColor(q.mask), 50, 1.6f, 0.13f, 2.6f, 1.3f); puff(e.p, white, 8, 1.0f, 0.4f, 1.5f, 1.0f, 4); if (q.mask == 7 && live) trophy(TR_WHITE); break; }
        case E_LOST: snd(S_DROP, g * 0.6f, e.p, rnd(0.9f, 1.15f)); break; case E_WIN: snd(S_WIN, g); break; case E_FAIL: snd(S_FAIL, g); if (sim.live == 0 && !sim.taken) trophy(TR_LOSE); break;
        case E_TICK: snd(S_TICK, g * 0.7f, V(-1, 0, 0), e.a ? 1.0f : 0.75f); break; case E_CRUMBLE: snd(S_CRUMBLE, g * 0.45f, e.p, rnd(0.85f, 1.2f)); puff(e.p, V(.55f, .45f, .32f), 6, 0.9f, 0.12f, 0.2f, 0.7f); break;
        case E_WARP: { vec3 c = (e.a & 1) ? V(1, .6f, .2f) : V(.6f, .45f, 1); ring(e.p, c, 2.0f); puff(e.p, c, 24, 2.0f, 0.12f, 1.4f, 0.8f); if (e.a < 2) { snd(S_WARP, g, e.p); trophy(TR_WARP); } break; } }
        sim.ev.clear();
    }

    // ---- finishing a board
    void finish() {
        float time = sim.time, lost = sim.lost / (float)sim.total; const LevelDef& d = levels()[level]; int m = time <= d.par && lost <= 0.05f ? 3 : time <= d.par * 1.5f && lost <= 0.2f ? 2 : 1; newMedal = m; newBest = best[level] <= 0 || time < best[level]; endTime = time; if (newBest) best[level] = time; medal[level] = tmax(medal[level], m); save();
        setScreen(SC_RESULT); trophy(TR_FIRST); bool opn = false; for (const Tile& c : sim.t) if (c.type == T_VOID || c.type == T_GRATE) opn = true; if (opn && !sim.lost) trophy(TR_NODROP); for (int w = 0; w < WORLDS; w++) if (doneIn(w) == PER) trophy(w < 4 ? TR_W0 + w : TR_W4 + w - 4); int g = 0; for (int q : medal) g += q == 3; if (g >= 8) trophy(TR_GOLD8); if (g >= 32) trophy(TR_GOLD32); if (g == NLV) trophy(TR_ALL);
    }

    // ---- one frame
    struct Nav { int dx, dy; bool ok, back; };
    Nav nav() { Nav n; n.dx = (in.hit[VK_RIGHT] || in.hit['D'] || in.pdx > 0) - (in.hit[VK_LEFT] || in.hit['A'] || in.pdx < 0); n.dy = (in.hit[VK_DOWN] || in.hit['S'] || in.pdy > 0) - (in.hit[VK_UP] || in.hit['W'] || in.pdy < 0) - (in.wheel > 0) + (in.wheel < 0); n.ok = in.hit[VK_RETURN] || in.hit[VK_SPACE] || in.pOk; n.back = in.hit[VK_ESCAPE] || in.hit[VK_BACK] || in.pBack; return n; }
    int hover() const { for (size_t i = hots.size(); i-- > 0;) { const Hot& h = hots[i]; if (in.mx >= h.x * S && in.mx <= (h.x + h.w) * S && in.my >= h.y * S && in.my <= (h.y + h.h) * S) return h.id; } return -1; }

    void update(float dt, int W, int H) {
        UW = W; UH = H; S = H / 720.0f; t += dt; scT += dt; if (scT > 1000) scT = 1000; fi.ui.clear(); fi.w = W; fi.h = H; if (au) { au->volMus = setMus * 0.1f; au->volSfx = setSfx * 0.1f; }
        if (pending != -1) { pendT += dt; if (pendT > 0.35f) { int p = pending; pending = -1; if (p >= 0) { level = p; loadBoard(p); setScreen(SC_PLAY); mstX = mstZ = 0; } else { setScreen(SC_MENU); loadT = 0; cat = level / PER; catA = (float)cat; item[cat] = level % PER; itemA = (float)item[cat]; } fade = 1; } } fade = pending != -1 ? tmin(1.0f, pendT / 0.35f) : approach(fade, 0, dt * 2.2f);
        Nav n = nav(); bool lock = pending != -1; if (lock) { n.dx = n.dy = 0; n.ok = n.back = false; in.lhit = false; }
        bool run = sc != SC_PAUSE; float wx = 0, wz = 0;
        if (sc == SC_TITLE || sc == SC_MENU) { wx = 0.62f * sinf(t * 0.83f); wz = 0.55f * sinf(t * 1.21f + 1); if (sc == SC_MENU) { wx *= 0.5f; wz *= 0.5f; } if ((sim.won || sim.failed) && sim.endT > 2) loadBoard(loaded); }
        else if (sc == SC_PLAY && !lock) {
            float kx = (float)((in.key['D'] || in.key[VK_RIGHT]) - (in.key['A'] || in.key[VK_LEFT])), kz = (float)((in.key['S'] || in.key[VK_DOWN]) - (in.key['W'] || in.key[VK_UP])); float se = 0.0011f * setSens; if (!in.rdown) { mstX += in.mdx * se; mstZ += in.mdy * se; } else { camYaw -= in.mdx * 0.005f; camPitch = clampf(camPitch + in.mdy * 0.004f, 0.55f, 1.45f); } float l = hypotf(mstX, mstZ); if (l > 1) { mstX /= l; mstZ /= l; }
            if (kx || kz) { mstX = mstZ = 0; } else if (hypotf(in.lx, in.ly) > 0.14f) { kx = in.lx; kz = in.ly; mstX = mstZ = 0; } else { kx = mstX; kz = mstZ; } camYaw += ((in.key['E'] ? 1 : 0) - (in.key['Q'] ? 1 : 0) + in.rx) * dt * 1.6f; camPitch = clampf(camPitch + in.ry * dt, 0.55f, 1.45f); if (in.wheel) zoom = clampf(zoom * powf(0.9f, (float)in.wheel), 0.45f, 1.5f); if (in.hit['C']) { camYaw = 0; camPitch = 0.96f; zoom = 1; }
            float c = cosf(camYaw), s = sinf(camYaw); wx = kx * c + kz * s; wz = -kx * s + kz * c;
            if (in.hit['R'] || in.pRetry) { loadBoard(level); mstX = mstZ = 0; fade = 0.6f; snd(S_BACK, 0.3f); } else if (in.hit[VK_ESCAPE] || in.hit['P'] || in.pStart) { setScreen(SC_PAUSE); snd(S_BACK, 0.35f); n.back = n.ok = false; in.pStart = false; }
            if (sim.won && sim.endT > 1.5f) finish(); else if (sim.failed && sim.endT > 0.9f) setScreen(SC_FAIL);
        }
        if (run) { sim.wantX = wx; sim.wantZ = wz; acc += dt; int k = 0; while (acc >= Sim::DT && k++ < 8) { sim.step(); acc -= Sim::DT; } if (acc > Sim::DT) acc = 0; if (sc == SC_TITLE || sc == SC_MENU) sim.time = 0; }
        events(); if (au) { bool p = sc == SC_PLAY; int solid = 0; for (auto& c : sim.comps) if (c.solid) solid += c.n; au->roll = p ? clampf(sim.roll / 4.5f, 0, 1) : 0; au->ice = sim.live ? solid / (float)sim.live : 0; au->world = sc == SC_TITLE ? 0 : sc == SC_MENU ? tmin(cat, WORLDS - 1) : level / PER; au->bright = p ? 0.85f : 0.35f; }
        for (size_t i = 0; i < fx.size();) { Fx& f = fx[i]; f.life -= dt; if (f.life <= 0) { fx[i] = fx.back(); fx.pop_back(); continue; } f.p += f.v * dt; f.v = f.v * expf(-1.8f * dt); i++; }
        if (sc != SC_PAUSE) for (const Goal& g : sim.goals) if (!g.done && rnd() < dt * 7) { Fx f = { g.c + V(rnd(-.8f, .8f), 0.1f, rnd(-.8f, .8f)), V(0, rnd(0.4f, 0.9f), 0), maskColor(g.mask) * 0.8f, 1.3f, 1.3f, 0.05f, 0, 0 }; fx.push_back(f); }
        Theme want = THEMES[sc == SC_TITLE ? 0 : sc == SC_MENU ? (cat < WORLDS ? cat : 0) : level / PER]; float k = 1 - expf(-dt * 4); th.a = mixv(th.a, want.a, k); th.b = mixv(th.b, want.b, k); th.c = mixv(th.c, want.c, k); blur = lerpf(blur, sc == SC_PAUSE || sc == SC_RESULT || sc == SC_FAIL ? 1.0f : 0.0f, 1 - expf(-dt * 10)); if (blur < 0.01f) blur = 0; shift = lerpf(shift, sc == SC_MENU ? 0.42f : 0, 1 - expf(-dt * 5)); cursor = sc != SC_PLAY;
        switch (sc) { case SC_TITLE: title(n); break; case SC_MENU: menu(n, dt); break; case SC_PLAY: hud(1); break; default: hud(1 - tmin(1.0f, scT * 4)); panel(n); }
        drawToasts(dt); if (fade > 0) rect(0, 0, W / S, 720, rgba(0, 0, 0, fade)); scene(dt); fi.time = t; fi.blur = blur; fi.darken = blur * 0.35f; fi.bloom = 1;
    }

    // ---- screens
    void title(Nav n) {
        float w = UW / S, a = smooth(0.2f, 1.4f, scT); float ts = 84; float tw = font->width("LIQUIDUS", ts); glow(w / 2, 132, tw * 0.75f, 130, withA(rgba(th.c.x, th.c.y, th.c.z, 0.16f), a)); text(w / 2, 92, ts, "LIQUIDUS", rgba(1, 1, 1, a), 1, 0.40f, 0.5f);
        text(w / 2, 208, 14, "Tilt it. Split it. Dye it. Freeze it.", rgba(.8f, .88f, 1, a * 0.85f), 1, 0.55f); float p = 0.55f + 0.45f * sinf(t * 2.6f); text(w / 2, 648, 17, "Press any button", rgba(1, 1, 1, a * p), 1, 0.52f, 0.4f);
        bool any = n.ok || n.back || in.lhit || in.pStart; for (int i = 8; i < 256; i++) if (in.hit[i] && i != VK_F12 && i != VK_F11) any = true; if (any && scT > 0.3f && pending == -1) { setScreen(SC_MENU); snd(S_START, 0.4f); loadT = 0; loaded = -9; itemA = (float)item[cat]; }
    }
    int count(int c) const { return c < WORLDS ? PER : c == C_TROPHY ? TR_N : c == C_SET ? 5 : 1; }
    void menu(Nav n, float dt) {
        static const char* CN[3] = { "Trophies", "Settings", "Quit" }; static const int CI[C_N] = { IC_DROP, IC_FLASK, IC_SNOW, IC_INGOT, IC_MAGNET, IC_WARP, IC_CRACK, IC_CLOCK, IC_CUP, IC_SLIDERS, IC_POWER };
        int hv = in.lhit ? hover() : -1; if (hv >= 100) { n.dx = hv - 100 - cat; } else if (hv >= 0) { if (item[cat] == hv) n.ok = true; else { item[cat] = hv; snd(S_MOVE, 0.25f); loadT = 0; } }
        if (n.dx) { int c = clampi(cat + n.dx, 0, C_N - 1); if (c != cat) { cat = c; itemA = (float)item[cat]; snd(S_MOVE, 0.3f); loadT = 0; } } if (n.dy) { int k = clampi(item[cat] + n.dy, 0, count(cat) - 1); if (k != item[cat]) { item[cat] = k; snd(S_MOVE, 0.25f); loadT = 0; } } if (n.back) { setScreen(SC_TITLE); loadBoard(-1); snd(S_BACK, 0.35f); }
        catA += (cat - catA) * (1 - expf(-dt * 14)); itemA += (item[cat] - itemA) * (1 - expf(-dt * 16)); loadT += dt; int wantL = cat < WORLDS && open(cat) ? cat * PER + item[cat] : -1; if (loadT > 0.22f && loaded != wantL) loadBoard(wantL);
        if (n.ok) { if (cat < WORLDS) { if (open(cat)) go(cat * PER + item[cat]); else snd(S_FAIL, 0.2f); } else if (cat == C_SET) { int i = item[C_SET]; snd(S_OK, 0.3f); if (i == 0) setMus = (setMus + 1) % 11; if (i == 1) setSfx = (setSfx + 1) % 11; if (i == 2) setSens = setSens % 10 + 1; if (i == 3) wantFull = true; if (i == 4) setHint ^= 1; save(); } else if (cat == C_QUIT) quit = true; }
        float a = smooth(0, 0.4f, scT), bx = 250, iy = 205; hots.clear();
        for (int c = 0; c < C_N; c++) { float x = bx + (c - catA) * 124, f = clampf(1 - fabsf(c - catA), 0, 1), al = a * smooth(-60, 60, x) * (0.42f + 0.58f * f); if (x < -60 || x > UW / S + 60) continue; bool lk = c < WORLDS && !open(c); icon(x, iy, 38 + 18 * f, lk ? IC_LOCK : CI[c], rgba(1, 1, 1, al), 0.46f, f * (0.45f + 0.2f * sinf(t * 2.4f))); if (f > 0.01f) { text(x, iy + 40, 14, c < WORLDS ? WORLD_NAME[c] : CN[c - WORLDS], rgba(1, 1, 1, a * f), 1); if (c < WORLDS) { char q[24]; snprintf(q, sizeof q, "%d of %d", doneIn(c), PER); text(x + 62, iy + 42, 11, q, rgba(.82f, .88f, 1, a * f * 0.6f), 0, 0.56f); } } Hot h = { x - 45, iy - 40, 90, 95, 100 + c }; hots.push_back(h); }
        int N = count(cat); char b[96], tm[24];
        for (int i = 0; i < N; i++) {
            float d = i - itemA, y = d > -0.5f ? iy + 128 + d * 62 : iy - 88 + (d + 1) * 62; if (d > -1 && d < 0) y = lerpf(iy - 88, iy + 128, d + 1); float f = clampf(1 - fabsf(d), 0, 1), al = a * (0.38f + 0.62f * f) * smooth(0, 50, y) * smooth(660, 580, y) * (d < -0.02f && d > -0.98f ? 0.35f + 0.65f * fabsf(2 * d + 1) : 1); if (y < -20 || y > 740) continue; float x = bx, sz = 19 + 4 * f; const char* nm = ""; b[0] = 0; u32 wh = rgba(1, 1, 1, al);
            if (cat < WORLDS) { int k = cat * PER + i; nm = levels()[k].name; if (!open(cat)) snprintf(b, sizeof b, "Finish three %s boards to open", WORLD_NAME[cat - 1]); else if (best[k] > 0) { fmtTime(tm, sizeof tm, best[k]); char pt[24]; fmtTime(pt, sizeof pt, levels()[k].par); snprintf(b, sizeof b, "Best %s   gold under %s", tm, pt); } else { fmtTime(tm, sizeof tm, levels()[k].par); snprintf(b, sizeof b, "Not finished yet   gold under %s", tm); } medalAt(x, y + sz * 0.5f, 13 + 4 * f, medal[k], al); }
            else if (cat == C_TROPHY) { bool got = troph >> i & 1; nm = TROPHY[i].name; snprintf(b, sizeof b, "%s", TROPHY[i].desc); icon(x, y + sz * 0.5f, 26 + 8 * f, got ? IC_CUP : IC_LOCK, withA(got ? MEDAL[TROPHY[i].tier] : 0xffa09890, al * (got ? 1 : 0.6f)), 0.6f, got ? f * 0.6f : 0); }
            else if (cat == C_SET) { static const char* SN[5] = { "Music", "Sound effects", "Mouse tilt", "Fullscreen", "Hints" }; nm = SN[i]; if (i < 3) { int v = i == 0 ? setMus : i == 1 ? setSfx : setSens; snprintf(b, sizeof b, "%d of 10", v); for (int k = 0; k < 10; k++) round(x + 236 + k * 13, y + sz * 0.5f - 6, 9, 12, 2, k < v ? withA(rgba(th.c.x, th.c.y, th.c.z, 1), al) : rgba(1, 1, 1, 0.14f * al), k < v ? withA(rgba(th.c.x * 0.6f, th.c.y * 0.6f, th.c.z * 0.6f, 1), al) : rgba(1, 1, 1, 0.08f * al)); } else snprintf(b, sizeof b, "%s", (i == 3 ? isFull : setHint != 0) ? "On" : "Off"); disc(x, y + sz * 0.5f, 5 + 3 * f, wh, 0.6f); }
            else { nm = "Leave the lab"; snprintf(b, sizeof b, "Progress is saved"); icon(x, y + sz * 0.5f, 26 + 8 * f, IC_PLAY, wh); }
            text(x + 36, y, sz, nm, wh, 0, 0.50f, f * (0.35f + 0.2f * sinf(t * 2.4f))); if (b[0] && (f > 0.3f || cat >= WORLDS)) text(x + 36, y + sz + 11, 11.5f, b, rgba(.82f, .88f, 1, al * 0.8f), 0, 0.56f); Hot h = { x - 25, y - 14, 440, 56, i }; hots.push_back(h);
        }
        float w = UW / S; if (cat < WORLDS && loaded >= 0) { const LevelDef& d = levels()[loaded]; text(w * 0.71f, 668, 13, d.hint, rgba(.88f, .93f, 1, a * smooth(0.3f, 0.8f, loadT)), 1, 0.55f); }
        SYSTEMTIME st; GetLocalTime(&st); snprintf(b, sizeof b, "%d/%d  %d:%02d", st.wMonth, st.wDay, st.wHour, st.wMinute); text(w - 36, 30, 14, b, rgba(1, 1, 1, a * 0.8f), 2); rect(w - 190, 56, 190, 1, rgba(1, 1, 1, 0.25f * a)); text(36, 684, 11, "Arrows choose   Enter select   Esc back", rgba(1, 1, 1, a * 0.45f), 0, 0.56f);
    }
    void hud(float a) {
        if (a <= 0.01f) return; char b[64]; const LevelDef& d = levels()[level]; float w = UW / S; fmtTime(b, sizeof b, sim.time); bool late = sim.time > d.par; glass(28, 26, 212, 62, 12, a); text(44, 38, 12, d.name, rgba(.85f, .91f, 1, a * 0.9f), 0, 0.56f); text(44, 60, 18, b, late ? rgba(1, .72f, .45f, a) : rgba(1, 1, 1, a)); fmtTime(b, sizeof b, d.par); medalAt(156, 69, 7, late ? 2 : 3, a); text(170, 63.5f, 11, b, rgba(1, 1, 1, a * 0.6f), 0, 0.56f);
        // one gauge per basin
        int n = (int)sim.goals.size(); float gx = w - 28 - n * 74.0f; glass(gx, 26, n * 74.0f, 62, 12, a); for (int i = 0; i < n; i++) { const Goal& g = sim.goals[i]; float x = gx + 37 + i * 74, y = 57, f = g.done ? 1 : clampf(g.have / (float)tmax(1, g.need), 0, 1); u32 c = maskUi(g.mask, a); disc(x, y, 22, rgba(1, 1, 1, 0.13f * a), 0.72f); if (f > 0) disc(x, y, 22, c, 0.72f, f); disc(x, y, 9 + 3 * (g.done ? 1 : g.t), c); glow(x - 3, y - 4, 8, 6, rgba(1, 1, 1, 0.6f * a)); if (g.done) glow(x, y, 34, 34, withA(c, 0.5f)); }
        // how much mercury is left, with a mark at the least that still finishes the board
        float k = (sim.live + sim.taken) / (float)sim.total, bw = 260, bx = w / 2 - bw / 2, by = 680; int need = 0; for (auto& g : sim.goals) need += g.need; round(bx - 2, by - 2, bw + 4, 12, 6, rgba(0, 0, 0, 0.55f * a), rgba(0, 0, 0, 0.45f * a)); if (k > 0.03f) round(bx, by, bw * k, 8, 4, rgba(.95f, .97f, 1, a), rgba(.45f, .52f, .62f, a)); rect(bx + bw * need / sim.total, by - 4, 1.5f, 16, rgba(1, .5f, .3f, a)); icon(bx - 18, by + 4, 17, IC_DROP, rgba(1, 1, 1, 0.85f * a), 0.7f);
        if (sim.time < 5 && sc == SC_PLAY && !sim.won && !sim.failed) { float q = smooth(0.0f, 0.5f, sim.time) * smooth(2.4f, 1.9f, sim.time) * a; if (q > 0) { glow(w / 2, 300, 420, 90, rgba(0, 0, 0, 0.55f * q)); text(w / 2, 276, 44, d.name, rgba(1, 1, 1, q), 1, 0.42f, 0.5f); snprintf(b, sizeof b, "%s %d", WORLD_NAME[level / PER], level % PER + 1); text(w / 2, 250, 13, b, rgba(.8f, .9f, 1, q * 0.9f), 1, 0.56f); } }
        if (setHint && sc == SC_PLAY && !sim.won && !sim.failed) { float q = smooth(0.2f, 0.8f, sim.time) * smooth(11, 10, sim.time) * a; if (q > 0) { float tw = font->width(d.hint, 14); glass(w / 2 - tw / 2 - 20, 622, tw + 40, 34, 12, q); text(w / 2, 632, 14, d.hint, rgba(1, 1, 1, q), 1, 0.54f); } }
        if (sc == SC_PLAY && level == 0 && !sim.won && sim.time < 11 && setHint) text(w / 2, 588, 11.5f, "Mouse, WASD or left stick to tilt   R restart   Q E turn the view", rgba(.85f, .92f, 1, 0.75f * a * smooth(0.6f, 1.2f, sim.time)), 1, 0.56f);
    }
    void panel(Nav n) {
        float w = UW / S, a = smooth(0, 0.25f, scT), cx = w / 2; std::vector<const char*> it; bool last = level >= NLV - 1 || (level % PER == PER - 1 && !open(level / PER + 1)); if (sc == SC_PAUSE) it = { "Resume", "Restart", "Back to menu" }; else if (sc == SC_FAIL) it = { "Try again", "Back to menu" }; else if (last) it = { "Play again", "Back to menu" }; else it = { "Next board", "Play again", "Back to menu" };
        float ph = sc == SC_RESULT ? 392.0f : 266.0f + (sc == SC_FAIL ? -10 : 0), py = 360 - ph / 2 + (1 - a) * 18; glass(cx - 210, py, 420, ph, 18, a); char b[64]; float y = py + 30;
        if (sc == SC_PAUSE) { text(cx, y, 26, "Paused", rgba(1, 1, 1, a), 1, 0.46f, 0.3f); text(cx, y + 42, 12, levels()[level].name, rgba(.8f, .88f, 1, a * 0.8f), 1, 0.56f); y += 88; }
        else if (sc == SC_FAIL) { text(cx, y, 26, sim.live ? "Not enough left" : "All gone", rgba(1, .80f, .68f, a), 1, 0.46f, 0.3f); text(cx, y + 42, 12, sim.live ? "The basins need more mercury than you still have." : "Every drop went over the edge.", rgba(.8f, .88f, 1, a * 0.85f), 1, 0.56f); y += 96; }
        else { static const char* MN[4] = { "", "Bronze", "Silver", "Gold" }; float pop = 1 + 0.5f * expf(-tmax(0.0f, scT - 0.2f) * 7); glow(cx, y + 34, 120, 90, withA(MEDAL[newMedal], 0.30f * a)); medalAt(cx, y + 34, 34 * pop, newMedal, a * smooth(0.1f, 0.3f, scT)); text(cx, y + 86, 24, MN[newMedal], rgba(1, 1, 1, a), 1, 0.46f, 0.35f);
            fmtTime(b, sizeof b, endTime); text(cx - 130, y + 130, 11.5f, "Time", rgba(.75f, .84f, 1, a * 0.85f), 0, 0.56f); text(cx + 130, y + 127, 17, b, rgba(1, 1, 1, a), 2); fmtTime(b, sizeof b, newBest ? levels()[level].par : best[level]); text(cx - 130, y + 158, 11.5f, newBest ? "New best. Gold time" : "Your best", rgba(.75f, .84f, 1, a * 0.85f), 0, 0.56f); text(cx + 130, y + 155, 17, b, rgba(1, 1, 1, a * 0.8f), 2); snprintf(b, sizeof b, "%d%%", 100 - (int)ceilf(100.0f * sim.lost / sim.total)); text(cx - 130, y + 186, 11.5f, "Mercury kept", rgba(.75f, .84f, 1, a * 0.85f), 0, 0.56f); text(cx + 130, y + 183, 17, b, rgba(1, 1, 1, a), 2); y += 226; }
        hots.clear(); int N = (int)it.size(); for (int i = 0; i < N; i++) { Hot h = { cx - 180, y + i * 42 - 11, 360, 38, i }; hots.push_back(h); } int hv = hover(); if (hv >= 0 && in.moved && hv != sel) { sel = hv; snd(S_MOVE, 0.2f); } if (n.dy) { sel = (sel + n.dy + N) % N; snd(S_MOVE, 0.25f); }
        for (int i = 0; i < N; i++) { bool s = i == sel; float yy = y + i * 42; if (s) { round(cx - 170, yy - 10, 340, 36, 10, withA(rgba(th.c.x, th.c.y, th.c.z, 0.42f), a), withA(rgba(th.c.x, th.c.y, th.c.z, 0.12f), a)); } text(cx, yy, 16, it[i], rgba(1, 1, 1, a * (s ? 1 : 0.55f)), 1, 0.52f, s ? 0.35f : 0); }
        if (scT < 0.2f || pending != -1) return; int pick = n.ok || (in.lhit && hv >= 0) ? (in.lhit && hv >= 0 ? hv : sel) : -1; const char* c = pick >= 0 ? it[pick] : ""; if (sc == SC_PAUSE && (n.back || in.pStart || in.hit['P'])) c = "Resume"; if (sc != SC_PAUSE && n.back) c = "Back to menu"; if (in.hit['R'] || in.pRetry) c = "Restart"; if (!*c) return;
        if (!strcmp(c, "Resume")) { setScreen(SC_PLAY); snd(S_OK, 0.3f); in.mdx = in.mdy = 0; } else if (!strcmp(c, "Next board")) go(level + 1); else if (!strcmp(c, "Back to menu")) { go(-2); } else { loadBoard(level); setScreen(SC_PLAY); mstX = mstZ = 0; fade = 0.6f; snd(S_OK, 0.3f); }
    }
    void drawToasts(float dt) {
        if (toasts.empty()) return; Toast& q = toasts[0]; if (q.t == 0) snd(S_TROPHY, 0.45f); q.t += dt; float a = smooth(0, 0.3f, q.t) * smooth(4.2f, 3.8f, q.t), w = UW / S, x = w - 372 + (1 - a) * 40, y = 104; glass(x, y, 344, 66, 14, a); icon(x + 36, y + 33, 34, IC_CUP, withA(MEDAL[TROPHY[q.id].tier], a), 0.62f, 0.6f); text(x + 70, y + 15, 11.5f, "Trophy earned", rgba(.8f, .88f, 1, a * 0.9f), 0, 0.56f); text(x + 70, y + 36, 16, TROPHY[q.id].name, rgba(1, 1, 1, a)); if (q.t > 4.2f) toasts.erase(toasts.begin());
    }

    // ---- the 3D scene
    void tri4(std::vector<VV>& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, u32 ca, u32 cb, u32 cc, u32 cd, u32 m) { VV v[4] = { { a, n, ca, m }, { b, n, cb, m }, { c, n, cc, m }, { d, n, cd, m } }; const int T[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : T) o.push_back(v[i]); }
    void box(vec3 a, vec3 b, u32 c, u32 ti) { auto& o = fi.board; u32 m = 2 | ti << 16; tri4(o, V(a.x, b.y, a.z), V(b.x, b.y, a.z), b, V(a.x, b.y, b.z), V(0, 1, 0), c, c, c, c, m); tri4(o, V(a.x, a.y, b.z), V(b.x, a.y, b.z), b, V(a.x, b.y, b.z), V(0, 0, 1), c, c, c, c, m); tri4(o, a, V(b.x, a.y, a.z), V(b.x, b.y, a.z), V(a.x, b.y, a.z), V(0, 0, -1), c, c, c, c, m); tri4(o, a, V(a.x, a.y, b.z), V(a.x, b.y, b.z), V(a.x, b.y, a.z), V(-1, 0, 0), c, c, c, c, m); tri4(o, V(b.x, a.y, a.z), V(b.x, a.y, b.z), b, V(b.x, b.y, a.z), V(1, 0, 0), c, c, c, c, m); }
    static u32 hcode(float h) { return rgba((h + 2) / 4, 0, 0, 0); }
    void buildBoard() {
        auto& o = fi.board; o.clear(); fi.tiles.assign((size_t)sim.W * sim.D, GTile()); static const int DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 }; auto hollow = [](const Tile& c) { return c.type == T_VOID || c.type == T_GRATE; }; auto corner = [](const Tile& c, float x, float z) { return c.h + c.gx * (x - 0.5f) + c.gz * (z - 0.5f); };
        for (int z = 0; z < sim.D; z++) for (int x = 0; x < sim.W; x++) {
            const Tile& c = sim.at(x, z); u32 ti = z * sim.W + x; GTile& g = fi.tiles[ti]; float mb = surf.tileMax(x, z); g.h[0] = c.type == T_VOID ? -99 : c.h; g.h[1] = c.gx; g.h[2] = c.gz; g.h[3] = mb; g.s[0] = c.type; g.s[1] = c.st; g.s[2] = c.type == T_PAD || c.type == T_DOOR || c.type == T_PORTAL ? (float)c.id : (float)c.dir; g.s[3] = c.mask; if (c.type == T_VOID) continue; vec3 b = V((float)x, 0, (float)z);
            if (c.type == T_GRATE) { u32 m = rgba(.42f, .46f, .52f, 0); for (int k = 0; k < 4; k++) { float q = 0.125f + k * 0.25f; box(b + V(0, c.base - 0.12f, q - 0.035f), b + V(1, c.base, q + 0.035f), m, ti); } for (int k = 0; k < 2; k++) { float q = 0.25f + k * 0.5f; box(b + V(q - 0.025f, c.base - 0.16f, 0), b + V(q + 0.025f, c.base - 0.03f, 1), m, ti); } continue; }
            u32 same = 0, bev = 0; float h[4] = { corner(c, 0, 0), corner(c, 1, 0), corner(c, 1, 1), corner(c, 0, 1) };
            for (int k = 0; k < 4; k++) { int nx = x + DX[k], nz = z + DZ[k]; const Tile* nb = sim.in(nx, nz) ? &sim.at(nx, nz) : 0; if (nb && nb->type == c.type && nb->mask == c.mask && nb->id == c.id) same |= 1u << k; float bot = c.base - 0.35f, h0 = h[k], h1 = h[(k + 1) % 4], n0 = bot, n1 = bot; static const float CX[4] = { 0, 1, 1, 0 }, CZ[4] = { 0, 0, 1, 1 }; float ax = CX[k], az = CZ[k], bx = CX[(k + 1) % 4], bz = CZ[(k + 1) % 4];
                if (nb && !hollow(*nb)) { n0 = tmax(bot, corner(*nb, ax - DX[k], az - DZ[k])); n1 = tmax(bot, corner(*nb, bx - DX[k], bz - DZ[k])); } if (h0 <= n0 + 0.002f && h1 <= n1 + 0.002f) continue; if (h0 > n0 + 0.02f && h1 > n1 + 0.02f) bev |= 1u << k; n0 = tmin(n0, h0); n1 = tmin(n1, h1);
                vec3 A = b + V(ax, h0, az), B = b + V(bx, h1, bz), C = b + V(bx, n1, bz), D = b + V(ax, n0, az); u32 k0 = hcode(h0), k1 = hcode(h1); tri4(o, A, B, C, D, V((float)DX[k], 0, (float)DZ[k]), k0, k1, k1, k0, 1 | ti << 16); }
            vec3 n = norm(V(-c.gx, 1, -c.gz)); tri4(o, b + V(0, h[0], 0), b + V(1, h[1], 0), b + V(1, h[2], 1), b + V(0, h[3], 1), n, 0, 0, 0, 0, 0 | same << 8 | bev << 12 | ti << 16);
            if (c.type == T_COMB) for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { float q = 0.028f, X = (i + 0.5f) / 3, Z = (k + 0.5f) / 3; box(b + V(X - q, c.h, Z - q), b + V(X + q, c.h + 0.62f, Z + q), rgba(.62f, .66f, .72f, 0), ti); box(b + V(X - q, c.h + 0.62f, Z - q), b + V(X + q, c.h + 0.66f, Z + q), rgba(th.c.x, th.c.y, th.c.z, 0.35f), ti); }
            if (c.type == T_POST) { vec3 sx = V((float)DX[c.dir], 0, (float)DZ[c.dir]), lx = V(sx.z, 0, sx.x); vec3 m = b + V(0.5f, c.h, 0.5f), up = V(0, 0.6f, 0), tip = m - sx * 0.5f, L = m + sx * 0.5f + lx * 0.5f, R = m + sx * 0.5f - lx * 0.5f; u32 k0 = hcode(c.h + 0.6f), M = 1 | ti << 16; vec3 nl = norm(lx - sx * 0.5f), nr = norm(-lx - sx * 0.5f); tri4(o, tip + up, L + up, L, tip, nl, k0, k0, k0, k0, M); tri4(o, tip + up, R + up, R, tip, nr, k0, k0, k0, k0, M); tri4(o, tip + up, L + up, R + up, tip + up, V(0, 1, 0), k0, k0, k0, k0, M); }
        }
    }
    void buildFx() {
        auto& o = fi.fx; o.clear(); static const int DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 }; static const float CX[4] = { 0, 1, 1, 0 }, CZ[4] = { 0, 0, 1, 1 };
        for (int z = 0; z < sim.D; z++) for (int x = 0; x < sim.W; x++) { const Tile& c = sim.at(x, z); if (c.type != T_GATE && c.type != T_GOAL && c.type != T_PORTAL) continue; vec3 k = maskColor(c.mask); if (!c.mask) k = V(.6f, .8f, 1); if (c.type == T_PORTAL) k = c.id ? V(1, .5f, .12f) : V(.5f, .32f, 1); bool gate = c.type == T_GATE; float hh = gate ? 0.6f : 0.75f, st = c.st;
            for (int i = 0; i < 4; i++) { int nx = x + DX[i], nz = z + DZ[i]; if (sim.in(nx, nz)) { const Tile& q = sim.at(nx, nz); if (q.type == c.type && q.mask == c.mask && q.id == c.id) continue; if (gate && (q.type == T_WALL || q.type == T_POST || q.type == T_DOOR)) continue; } float in2 = gate ? 0.08f : 0.10f; auto P = [&](int j, float y) { return V(x + 0.5f + (CX[j] - 0.5f) + -DX[i] * in2, c.h + y, z + 0.5f + (CZ[j] - 0.5f) - DZ[i] * in2); }; int j = (i + 1) % 4; vec3 a = P(i, 0), b = P(j, 0); float u0 = i & 1 ? a.z : a.x, u1 = i & 1 ? b.z : b.x;
                float al = gate ? 0.8f : st > 1.5f ? 0.35f : 0.42f + 0.5f * st; u32 cc = rgba(k.x, k.y, k.z, al); VV v[4] = { { a, V(u0, 0, st), cc, gate ? 1u : 2u }, { b, V(u1, 0, st), cc, gate ? 1u : 2u }, { P(j, hh), V(u1, 1, st), cc, gate ? 1u : 2u }, { P(i, hh), V(u0, 1, st), cc, gate ? 1u : 2u } }; const int T[6] = { 0, 1, 2, 0, 2, 3 }; for (int q : T) o.push_back(v[q]); } }
        for (const Fx& f : fx) { float k = f.life / f.max, s = f.size; vec3 r = camR, u = camU; float a = k, e = 0; if (f.mode == 3) { r = V(1, 0, 0); u = V(0, 0, 1); s *= 1 - k * k; a = k; e = 0.12f; } else if (f.mode == 4) s *= 0.6f + 0.6f * sinf(k * PI); u32 c = rgba(f.c.x, f.c.y, f.c.z, a); const float Q[6][2] = { {-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1} }; for (auto& q : Q) { VV v = { f.p + r * (q[0] * s) + u * (q[1] * s), V(q[0], q[1], e), c, (u32)f.mode }; o.push_back(v); } }
    }
    void scene(float dt) {
        surf.build(sim, clampf(acc / Sim::DT, 0, 1)); buildBoard(); fi.merc.swap(surf.tris); fi.hmap = surf.hmap.data(); float asp = UW / (float)UH;
        vec3 bc = V(sim.W * 0.5f, 0, sim.D * 0.5f), mc = {}; int n = 0; for (auto& c : sim.comps) if (c.c.y > -0.4f) { mc += c.c * (float)c.n; n += c.n; } vec3 f = bc; bool play = sc >= SC_PLAY; if (n && play) f = mixv(bc, mc * (1.0f / n), 0.30f + 0.4f * clampf(1 - zoom, 0, 0.6f)); f.y = 0; if (snapCam) { focus = f; snapCam = false; } focus = mixv(focus, f, 1 - expf(-dt * 3));
        const float fov = 0.60f; float tn = tanf(fov / 2), aspU = play || sc == SC_TITLE ? asp : asp * 0.56f; float dist = tmax((sim.W * 0.5f + 0.5f) / (tn * aspU), (sim.D * 0.45f + 1.1f) / tn) * 1.02f + 1.5f; float yaw = camYaw, pit = camPitch; if (sc == SC_MENU) { yaw = 0.35f * sinf(t * 0.17f); pit = 0.80f; dist *= 1.32f; } else if (sc == SC_TITLE) { yaw = 0.25f * sinf(t * 0.2f); pit = 0.62f; dist *= 1.25f; focus.y = 1.3f; } if (play) { dist *= zoom; float e = 1 - smooth(0, 1.6f, sim.time + (sc != SC_PLAY ? 9 : 0)); dist *= 1 + 0.30f * e; yaw += 0.30f * e; }
        if (sc == SC_MENU) focus.y = dist * 0.055f; if (play) focus.y = -dist * 0.012f; mat3 R = sim.rot(); vec3 dir = V(sinf(yaw) * cosf(pit), sinf(pit), cosf(yaw) * cosf(pit)), fw = -dir, rt = norm(cross(fw, V(0, 1, 0))), up = cross(rt, fw); vec3 piv = V(focus.x, 0, focus.z), eye = focus + dir * dist, eL = piv + tmul(R, eye - piv), r = tmul(R, rt), u = tmul(R, up), w = tmul(R, fw); camR = r; camU = u;
        float px = 1 / (tn * asp), py = -1 / tn, zn = 0.5f, zf = 120, pz = zf / (zf - zn); SceneU& q = fi.u; memset(&q, 0, sizeof q); const float* rr = &r.x; const float* uu = &u.x; const float* ww = &w.x; float sh = shift; for (int c = 0; c < 3; c++) { q.vp[c * 4] = px * rr[c] + sh * ww[c]; q.vp[c * 4 + 1] = py * uu[c]; q.vp[c * 4 + 2] = pz * ww[c]; q.vp[c * 4 + 3] = ww[c]; q.rot[c * 4] = (&R.r[0].x)[c]; q.rot[c * 4 + 1] = (&R.r[1].x)[c]; q.rot[c * 4 + 2] = (&R.r[2].x)[c]; }
        float er = dot(r, eL), eu = dot(u, eL), ew = dot(w, eL); q.vp[12] = -(px * er + sh * ew); q.vp[13] = -py * eu; q.vp[14] = -pz * ew - pz * zn; q.vp[15] = -ew; q.rot[15] = 1; auto set = [](float* o, vec3 v, float a = 0) { o[0] = v.x; o[1] = v.y; o[2] = v.z; o[3] = a; }; set(q.cam, eL); q.dim[0] = (float)sim.W; q.dim[1] = (float)sim.D; set(q.thA, th.a); set(q.thB, th.b); set(q.thC, th.c); set(q.sun, tmul(R, norm(V(-0.50f, 1, -0.42f)))); q.misc[0] = fmodf(t, 3600); buildFx();
    }
};
