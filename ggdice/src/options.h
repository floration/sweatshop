// options.h - the options menu: which theme, in which colors, and the sound. Kept in options.txt next to the autosave.
#pragma once
#include "grim.h"

namespace opt {
using namespace alch;
static const int THEMES = 2, SETS = 8;
static const char *NAME[THEMES] = { "Alchemy", "Dark fantasy" }, *KEY[THEMES] = { "alchemy", "grim" };   // KEY goes into the file, never change it
struct Colors { const char* name; u32 c[4]; };   // paper, ink, accent, glow
static const Colors SET[THEMES][SETS] = {
    { { "Parchment", { 0xCFB88E, 0x18120E, 0xA4241A, 0xD09A2C } }, { "Vellum", { 0xE8E0CA, 0x1C1A24, 0x8C2A52, 0xC8963A } }, { "Verdigris", { 0xA6BFA4, 0x0E1E1A, 0xA8431E, 0xD0A030 } }, { "Quicksilver", { 0xB9BDC2, 0x15171C, 0x7C2438, 0xA89A5C } }, { "Rosewater", { 0xE4BDB2, 0x2C1420, 0xA82850, 0xD49A34 } }, { "Lapis", { 0x1C2C58, 0xE8D8A4, 0xE0603C, 0xE8B440 } }, { "Cinnabar", { 0x7E2418, 0xF4DDA8, 0xF2A63A, 0xF0C050 } }, { "Nigredo", { 0x1A1613, 0xD8C49A, 0xD0452C, 0xD09A2C } } },
    { { "Nightshade", { 0x1B191C, 0xD69AEC, 0xF0486E, 0xF2C46C } }, { "Bone", { 0x161517, 0xD9D2C0, 0xC8322A, 0xE0AC5C } }, { "Blood", { 0x180A0B, 0xDE4C40, 0xF2DCC0, 0xF09A48 } }, { "Moss", { 0x10160F, 0xA6C486, 0xE0703C, 0xE6C860 } }, { "Moonlit", { 0x0D1420, 0xA8C6EC, 0xE8788C, 0xF0E0A8 } }, { "Ember", { 0x17100C, 0xE89C50, 0xE0402C, 0xFFE08C } }, { "Lilac page", { 0xCF9FE4, 0x1A161C, 0x8A1238, 0xF6E8C0 } }, { "Bone page", { 0xE6E2D8, 0x29272B, 0x9C2028, 0xC8923C } } } };
static u32 mine[THEMES][4]; static int pick[THEMES] = {}; static int age = 0;   // pick: -1 is colors of your own

static void apply(bool first = false) { SIDE = grim() ? 296 : 280; ROOF = grim() ? 34 : 24; RISE = grim() ? 138 : 92; const u32* c = mine[g_theme]; setColors(c[0], c[1], c[2], c[3]); if (A.side != SIDE) { A.side = SIDE; if (!first) { if (A.showRoll) lookAtRoll(); else setAim(); } } A.wantFrame = true; if (!first) dirty = true; }
static void use(int theme, int set) { g_theme = theme; if (set >= 0) { pick[theme] = set; memcpy(mine[theme], SET[theme][set].c, sizeof mine[theme]); } apply(); }
static std::string text() { std::string t = std::string("theme ") + KEY[g_theme] + "\nsound " + (A.sound ? "1" : "0") + "\n"; for (int i = 0; i < THEMES; i++) { char b[96]; snprintf(b, sizeof b, "colors %s %06X %06X %06X %06X\n", KEY[i], mine[i][0], mine[i][1], mine[i][2], mine[i][3]); t += b; } return t; }
static void load(const std::string& t) {
    size_t p = 0; while (p < t.size()) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string l = t.substr(p, e - p); p = e + 1; char k[16] = ""; u32 c[4]; int on; if (sscanf(l.c_str(), "theme %15s", k) == 1) { for (int i = 0; i < THEMES; i++) if (!strcmp(k, KEY[i])) g_theme = i; } else if (sscanf(l.c_str(), "sound %d", &on) == 1) A.sound = ::S.on = on != 0; else if (sscanf(l.c_str(), "colors %15s %x %x %x %x", k, &c[0], &c[1], &c[2], &c[3]) == 5) for (int i = 0; i < THEMES; i++) if (!strcmp(k, KEY[i])) { for (int j = 0; j < 4; j++) mine[i][j] = c[j] & 0xFFFFFF; pick[i] = -1; for (int j = 0; j < SETS; j++) if (!memcmp(mine[i], SET[i][j].c, sizeof mine[i])) pick[i] = j; } }
}
static void start() { makeGrain(); g_theme = 0; for (int i = 0; i < THEMES; i++) { pick[i] = 0; memcpy(mine[i], SET[i][0].c, sizeof mine[i]); } std::vector<u8> f; if (!A.home.empty() && readFile(A.home + "options.txt", f)) load(std::string(f.begin(), f.end())); apply(true); }
static void save() { if (!dirty) return; dirty = false; if (A.home.empty()) return; std::string t = text(); writeFile(A.home + "options.txt", t.data(), t.size()); }

static const int CW = 246, CH = 124;
static UI& card(int theme) {   // a small picture of a theme in its own colors
    static UI pic[THEMES]; static u32 was[THEMES][4]; UI& c = pic[theme]; if (c.w && !memcmp(was[theme], mine[theme], sizeof was[theme])) return c; memcpy(was[theme], mine[theme], sizeof was[theme]); int t0 = g_theme, r0 = g_rev; g_theme = theme; const u32* m = mine[theme]; setColors(m[0], m[1], m[2], m[3]); c.w = CW; c.h = CH; c.px.assign((size_t)CW * CH, 0); c.rect(0, 0, CW, CH, PAPER); float x = CW / 2.f, y = CH / 2.f;
    if (!theme) { c.ring(x, y, 57, 1.8f, INK); c.ring(x, y, 53, .8f, RED); sunFace(c, x, y, 27, OCHRE); for (int s = -1; s < 2; s += 2) { moonFace(c, x + s * 92, y - 30, 12); star(c, x + s * 72, y + 36, 6, RED); star(c, x + s * 106, y + 14, 4, INK); star(c, x + s * 98, y + 46, 3, INK); } }
    else { static Relief face; if (face.p.empty()) carveSkull(face, .16f); for (int k = 0; k < 40; k++) { float a = k * PI / 20, q = k & 1 ? 74.f : 90.f; c.fill({ x + sinf(a - .045f) * 40, y - cosf(a - .045f) * 40, x + sinf(a) * q, y - cosf(a) * q, x + sinf(a + .045f) * 40, y - cosf(a + .045f) * 40 }, k & 1 ? RED : INK); } stipple(c, face, (CW - SKULL_W) / 2, -3, STARC, NIGHT, RED, OCHRE); for (int s = -1; s < 2; s += 2) { c.disc(x + s * .295f / SKULL_U, 58, 2.6f, RED); gr::scroll(c, x + s * 102, 23, 20, s * 1.5f, s, INK, PAPER); gr::scroll(c, x + s * 102, CH - 23.f, 20, s * 1.6f, -s, INK, PAPER); } }
    g_theme = t0; m = mine[t0]; setColors(m[0], m[1], m[2], m[3]); g_rev = r0; return c;
}
static void close() { open = ui.modal = false; save(); }
static void sheet_(int W, int H) {
    if (!ui.modal) age = 0; ui.modal = true; ui.blocked = ui.pop != 0; const int w = 520, h = 452, x = (W - w) / 2, y0 = std::max(20, (H - h) / 2 - 30); int X = x + 10, y = y0 + 16; const int in_ = w - 20; sheet(x, y0, w, h, 8); title(X, y, in_, "Options"); head(X, y, in_, "Theme"); y += 4;
    for (int i = 0; i < THEMES; i++) { UI& c = card(i); int q = X + i * (CW + 8); bool ho = ui.over(q, y, CW, CH + 20) && !ui.active, on = g_theme == i; ui.spot(NAME[i], q + CW / 2, y + CH / 2); ui.blit(c, q, y); frame(ui, q - 1.f, y - 1.f, CW + 2.f, CH + 2.f, 0, on ? 3.f : 1.6f, on || ho ? RED : INK); if (on) block(ui, q + 40.f, y + CH + 5.f, CW - 80.f, 20, 4, INK); ui.textC(q + CW / 2, y + CH + 11, NAME[i], on ? LIGHT : ho ? RED : INK); if (ui.hit(q, y, CW, CH + 20) && !on) use(i, -1); }
    y += CH + 30; head(X, y, in_, "Theme colors"); y += 2; for (int i = 0; i < SETS; i++) { const Colors& s = SET[g_theme][i]; int q = X + i * 63 + 1, bw = 57, bh = 36; bool ho = ui.over(q, y, bw, bh) && !ui.active, on = pick[g_theme] == i; ui.spot(s.name, q + bw / 2, y + bh / 2); ui.rect(q, y, bw, bh, s.c[0]); ui.rect(q + 7, y + 8, 19, 3, s.c[1]); ui.rect(q + 7, y + 16, 15, 3, s.c[1]); ui.rect(q + 7, y + 24, 19, 3, s.c[1]); ui.disc(q + 40.f, y + 12.f, 6, s.c[2]); ui.disc(q + 40.f, y + 26.f, 5, s.c[3]); frame(ui, q - 1.f, y - 1.f, bw + 2.f, bh + 2.f, 0, on ? 3.f : 1.4f, on || ho ? RED : INK); if (ho) ui.tip = s.name; if (ui.hit(q, y, bw, bh)) use(g_theme, i); }
    y += 42; ui.textC(X + in_ / 2, y, pick[g_theme] < 0 ? "Your own colors" : SET[g_theme][pick[g_theme]].name, DIM); y += 12; head(X, y, in_, "Mix your own"); static const char *L[4] = { "Paper", "Ink", "Accent", "Glow" }, *T[4] = { "What everything is printed on", "Lines and letters", "Marks, and whatever is under the mouse", "Gold, candlelight" }; for (int i = 0; i < 4; i++) { u32 c = mine[g_theme][i]; if (flask(X + 30 + i * 62, y + 32, L[i], c, T[i])) { mine[g_theme][i] = c; pick[g_theme] = -1; apply(); } }
    int bx = X + 262, bw = in_ - 262 - 66; if (button(bx, y + 6, bw, 24, "Swap paper and ink", false, "Dark on light, or light on dark")) { std::swap(mine[g_theme][0], mine[g_theme][1]); pick[g_theme] = -1; for (int j = 0; j < SETS; j++) if (!memcmp(mine[g_theme], SET[g_theme][j].c, sizeof mine[0])) pick[g_theme] = j; apply(); } if (button(bx, y + 36, bw, 24, "Back to the original", false, "The colors this theme came with", pick[g_theme] != 0)) use(g_theme, 0);
    bool snd = A.sound; openEye(X + in_ - 30, y + 32, "Sound", snd, "Clatter on or off"); if (snd != A.sound) { A.sound = ::S.on = snd; dirty = true; } y += 78; if (button(X + in_ / 2 - 70, y, 140, 24, "Done")) { close(); return; }
    Input& in = ui.in; if (age++ > 0 && !ui.pop && ((in.press && !(in.mx >= x && in.my >= y0 && in.mx < x + w && in.my < y0 + h)) || in.key(VK_ESCAPE))) close();
}
}
