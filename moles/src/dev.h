#pragma once
// The dev panel (F1, spider theme): every enemy shot flying in a loop, with the two colors it blinks between and how fast.
// The game stands still behind it. Changes count at once and are kept in moles_dev.txt next to the exe.
static const char* const SHOT_NAME[SHOTS] = { "Rocket", "Grenade", "Machine gun" };
static const char* const SHOT_KEY[SHOTS] = { "rocket", "grenade", "bullet" };
static int g_devShot, g_devSide, g_devDrag = -1; static bool g_devDirty;
static std::string g_devPath;

static std::string colorText(u32 c) { return c >> 24 ? fmt("layer%d", (int)(c & 7)) : fmt("%02x%02x%02x", CR(c), CG(c), CB(c)); }
static bool colorParse(const char* s, u32& c) { int n; unsigned h; if (sscanf(s, "layer%d", &n) == 1) { if (n < 0 || n > 7) return false; c = TK(n); return true; } if (strlen(s) != 6 || sscanf(s, "%x", &h) != 1) return false; c = RAW(h); return true; }
static void devSave() { if (g_devPath.empty()) return; if (FILE* f = fopen(g_devPath.c_str(), "w")) { for (int i = 0; i < SHOTS; i++) fprintf(f, "%s %s %s %.1f\n", SHOT_KEY[i], colorText(g_blink[i].a).c_str(), colorText(g_blink[i].b).c_str(), g_blink[i].rate); fclose(f); } }
static void devLoad() {
    FILE* f = g_devPath.empty() ? 0 : fopen(g_devPath.c_str(), "r"); if (!f) return; char k[32], a[32], b[32]; float r;
    while (fscanf(f, "%31s %31s %31s %f", k, a, b, &r) == 4) for (int i = 0; i < SHOTS; i++) if (!strcmp(k, SHOT_KEY[i])) { u32 ca, cb; if (colorParse(a, ca) && colorParse(b, cb) && r >= 0 && r <= RATE_MAX) g_blink[i] = { ca, cb, r }; }
    fclose(f);
}

static const int PVW = 42, PVH = 22;   // the preview at its real size; it is shown four times as big, and once as it is
static void previewAt(int kind, float a, float& x, float& y) {
    if (kind == SH_ROCKET) { x = 21 + sinf(a * .022f) * 12 + sinf(a * .11f) * 1.6f; y = 11 + sinf(a * .044f) * 5 + cosf(a * .13f) * 1.4f; }
    else if (kind == SH_GRENADE) { float t = a / 300; x = 7 + t * 28; y = 15.5f - fabsf(sinf(t * PI * 3)) * 9 * (1 - t * .6f); }
    else { x = fmodf(a * 1.7f, 60.f) - 6; y = 14 - x * .12f; }
}
static const int PVX = 300, PVY = 170;   // where they are painted before the panel goes over it
static void preview(int kind, float time) {
    rectFill(PVX, PVY, PVW, PVH, TK(1)); int age = (int)(time * 60) % 300;
    for (int n = kind == SH_BULLET ? 3 : 1; n-- > 0;) { Shot s = {}; s.kind = kind; s.age = age + n * 7; s.life = 300 - age; previewAt(kind, (float)s.age, s.x, s.y); float ox, oy; previewAt(kind, s.age - 1.f, ox, oy); s.vx = kind == SH_BULLET ? 1.7f : s.x - ox; s.vy = kind == SH_BULLET ? -.2f : s.y - oy; for (int i = 0; i < Shot::TRAIL; i++) previewAt(kind, tmax(0.f, s.age - 2.f * (i + 1)), s.tx[i], s.ty[i]); drawShot(s, -PVX, -PVY); }
}
static bool over(int x, int y, int w, int h) { return g_curX >= x && g_curX < x + w && g_curY >= y && g_curY < y + h; }
static bool clicked(int x, int y, int w, int h) { if (!g_lmbHit || !over(x, y, w, h)) return false; g_lmbHit = false; sfx(S_CLICK); return true; }
static bool slider(int id, int x, int y, int w, float& v, float hi, u32 c) {   // y: the middle
    if (g_lmbHit && over(x - 4, y - 6, w + 8, 13)) { g_devDrag = id; g_lmbHit = false; } bool on = g_devDrag == id, moved = false;
    if (on) { float n = tclamp((g_curX - x) / (float)(w - 1), 0.f, 1.f) * hi; moved = n != v; v = n; }
    int k = (int)(v / hi * (w - 1) + .5f); rectFill(x, y - 1, w, 3, TK(2)); rectFill(x, y - 1, k, 3, c); rectFill(x + k - 2, y - 5, 5, 11, TK(0)); rectFill(x + k - 1, y - 4, 3, 9, on || over(x - 4, y - 6, w + 8, 13) ? TK(7) : TK(5)); return moved;
}
static bool smallButton(int x, int y, int w, const char* s) { bool h = over(x, y, w, 20); rectFill(x, y, w, 20, h ? TK(2) : TK(0)); rectLine(x, y, w, 20, h ? TK(7) : TK(3)); textC(x + w / 2, y + 5, s, TK(h ? 7 : 6)); return clicked(x, y, w, 20); }
static bool drawDev(float time) {   // false when it is closed
    static u32 pv[SHOTS][PVH][PVW]; for (int i = 0; i < SHOTS; i++) { preview(i, time); for (int y = 0; y < PVH; y++) memcpy(pv[i][y], &FB[(PVY + y) * W + PVX], PVW * 4); }
    if (!g_lmb) { g_devDrag = -1; if (g_devDirty) { devSave(); g_devDirty = false; } }
    rectFill(36, 8, 568, 344, TK(0)); rectLine(36, 8, 568, 344, TK(3)); textC(W / 2, 16, "Enemy shots", TK(7), 2);
    for (int i = 0; i < SHOTS; i++) {
        int x = 48 + i * 188, y = 46; Blink& b = g_blink[i]; bool sel = g_devShot == i; rectLine(x - 2, y - 2, 172, 154, sel ? TK(5) : TK(2)); text(x + 4, y + 3, SHOT_NAME[i], TK(sel ? 7 : 5));
        for (int j = 0; j < PVH * 4; j++) for (int k = 0; k < PVW * 4; k++) pset(x + k, y + 20 + j, pv[i][j / 4][k / 4]);
        for (int j = 2; j < PVH - 1; j++) for (int k = 0; k < PVW; k++) pset(x + PVW * 3 + k, y - 2 + j, pv[i][j][k]);   // real size, beside the name
        for (int s = 0; s < 2; s++) { int bx = x + 4 + s * 84, by = y + 113; bool on = sel && g_devSide == s; rectFill(bx, by, 78, 15, s ? b.b : b.a); rectLine(bx, by, 78, 15, on ? TK(7) : TK(3)); if (on) rectLine(bx - 2, by - 2, 82, 19, TK(7)); if (clicked(bx, by, 78, 15)) { g_devShot = i; g_devSide = s; } }
        float r = b.rate; if (slider(i, x + 6, y + 141, 104, r, RATE_MAX, TK(5))) { g_devShot = i; b.rate = floorf(r * 2 + .5f) / 2; g_devDirty = true; } text(x + 118, y + 135, b.rate > 0 ? fmt("%.1f / s", b.rate).c_str() : "off", TK(7));
        if (clicked(x, y, 168, 108)) g_devShot = i;
    }
    // the selected color: shades that follow the layer, some fixed ones, or any mix
    u32& c = g_devSide ? g_blink[g_devShot].b : g_blink[g_devShot].a; text(48, 208, fmt("%s, color %d: %s", SHOT_NAME[g_devShot], g_devSide + 1, c >> 24 ? fmt("layer shade %d", (int)(c & 7) + 1).c_str() : ("#" + colorText(c)).c_str()).c_str(), TK(7));
    static const u32 FIXED[24] = { PURE, RAW(0xd6c6ae), RAW(0x8c7266), RAW(0x130310), RAW(0x3c0921), RAW(0x7d0f1f), RAW(0xa8141d), RAW(0xd3181c), RAW(0xff252b), RAW(0xff0546), RAW(0xff6a00), RAW(0xffb000),
        RAW(0xf2e749), RAW(0xb6ff2e), RAW(0x2fe05a), RAW(0x00c896), RAW(0x0ce6f2), RAW(0x0098db), RAW(0x1e579c), RAW(0x5a4bff), RAW(0xa040ff), RAW(0xff40e0), RAW(0x808080), RAW(0x000000) };
    auto swatch = [&](int x, int y, u32 v) { rectFill(x, y, 20, 14, v); rectLine(x, y, 20, 14, c == v ? TK(7) : over(x, y, 20, 14) ? TK(6) : TK(2)); if (clicked(x, y, 20, 14)) { c = v; g_devDirty = true; } };
    text(48, 230, "Follow the layer", TK(5)); for (int i = 0; i < 8; i++) swatch(48 + i * 22, 246, TK(i)); text(48, 266, "Fixed", TK(5)); for (int i = 0; i < 24; i++) swatch(48 + i % 12 * 22, 282 + i / 12 * 16, FIXED[i]);
    u32 now = c >> 24 ? PAL8[hudZone()][c & 7] & 0xFFFFFF : c; float ch[3] = { (float)CR(now), (float)CG(now), (float)CB(now) }; static const char* const N[3] = { "R", "G", "B" }; static const u32 BAR[3] = { RAW(0xff252b), RAW(0x2fe05a), RAW(0x0098db) };
    text(348, 230, "Mix", TK(5)); for (int i = 0; i < 3; i++) { int y = 252 + i * 19; text(348, y - 5, N[i], TK(6)); if (slider(10 + i, 366, y, 180, ch[i], 255, BAR[i])) { c = (u32)(ch[0] + .5f) | (u32)(ch[1] + .5f) << 8 | (u32)(ch[2] + .5f) << 16; g_devDirty = true; } text(556, y - 5, fmt("%d", (int)(ch[i] + .5f)).c_str(), TK(6)); }
    if (smallButton(348, 310, 118, "Reset all")) { memcpy(g_blink, BLINK0, sizeof g_blink); g_devDirty = true; }
    return !smallButton(474, 310, 118, "Close");
}
