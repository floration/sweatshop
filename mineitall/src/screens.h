// screens.h - the seven tabs, the top bar, the stockpile and the log, drawn and handled in one pass each frame.
#pragma once
#include "ui.h"
#include "game.h"

struct Part { float x, y, vx, vy, life, max; u32 col; int kind; char txt[24]; };
enum Tab { TAB_MINE, TAB_WORKS, TAB_MARKET, TAB_CREW, TAB_TECH, TAB_WORLD, TAB_LEDGER, N_TAB };
static const char* TAB_NAMES[N_TAB] = { "MINE", "WORKS", "MARKET", "CREW", "RESEARCH", "WORLD", "LEDGER" };

static std::string costStr(const Cost& c) {
    std::string s; if (c.cash > 0) s = fmtM(c.cash);
    for (int k = 0; k < 2; k++) if (c.mat[k].n > 0) { if (!s.empty()) s += " + "; s += fmtN(c.mat[k].n); s += " "; s += ITEMS[c.mat[k].item].name; }
    if (s.empty()) s = "free"; return s;
}

struct App {
    Game g; UI ui; int tab; float scroll[N_TAB], scrollMax[N_TAB], stockScroll, stockMax; std::vector<Part> parts; float time; int resetArm; float digCool, autosave; bool holdSpace;
    int L, R, T, B;     // the centre panel
    char savePath[512];

    void init() { tab = 0; memset(scroll, 0, sizeof scroll); memset(scrollMax, 0, sizeof scrollMax); stockScroll = stockMax = 0; time = 0; resetArm = 0; digCool = 0; autosave = 0; holdSpace = false; ui.initFont(); ui.frameN = 0; }
    int bulk() const { return ui.ctrl ? 100 : ui.shift ? 10 : 1; }
    std::string costTip(const char* head, const Cost& c, const char* extra = 0) {
        std::string s = head; s += "\n";
        if (c.cash > 0) { s += "Cash "; s += fmtM(c.cash); s += g.P.cash >= c.cash ? "  (ok)" : "  (short)"; s += "\n"; }
        for (int k = 0; k < 2; k++) if (c.mat[k].n > 0) { char b[96]; snprintf(b, sizeof b, "%s %s / %s%s\n", ITEMS[c.mat[k].item].name, fmtN(g.P.stock[c.mat[k].item]), fmtN(c.mat[k].n), g.P.stock[c.mat[k].item] >= c.mat[k].n ? "" : "  (short)"); s += b; }
        double imp = g.importTotal(c); if (imp > 0) { s += "Right-click: import the missing materials for "; s += fmtM(imp); s += " and build.\n"; }
        if (extra) s += extra; return s;
    }
    // right-clicking a cost button imports what is missing; returns true when the cost can now be paid
    bool rclickImport(float x, float y, float w, float h, const Cost& c) {
        if (!(ui.rpressed && ui.hover(x, y, w, h))) return false; ui.rpressed = false;
        if (g.afford(c)) return true; if (g.importFor(c) && g.afford(c)) return true; sfx(S_ERR, 0.3f); return false;
    }
    void spark(float x, float y, u32 col, int n, float sp = 60) { for (int i = 0; i < n; i++) { Part p = {}; p.x = x; p.y = y; float a = rnd(-PI, 0), v = rnd(0.3f, 1) * sp; p.vx = cosf(a) * v; p.vy = sinf(a) * v; p.life = p.max = rnd(0.4f, 0.9f); p.col = col; p.kind = 0; parts.push_back(p); } }
    void floatText(float x, float y, const char* t, u32 col) { Part p = {}; p.x = x; p.y = y; p.vy = -18; p.life = p.max = 1.1f; p.col = col; p.kind = 1; snprintf(p.txt, sizeof p.txt, "%s", t); parts.push_back(p); }

    // ================================================================ top bar, nav, stockpile, log
    void drawTop() {
        int W = ui.W; ui.vgrad(0, 0, (float)W, 20, HEX(0x3c2e22), HEX(0x201812)); ui.rect(0, 20, (float)W, 1, COL_EDGE); ui.rect(0, 21, (float)W, 1, COL_INK);
        // the logo: a little pick and the name in sheen gold
        ui.rect(6, 6, 7, 2, HEX(0xb4b4be)); ui.rect(5, 7, 1, 2, HEX(0x8c8c96)); ui.rect(13, 7, 1, 2, HEX(0x8c8c96)); ui.rect(9, 8, 1, 7, HEX(0x8a5a30));
        int x = 18; x += ui.text((float)x, 7, "MINE IT ALL", COL_GOLD, 1, 2) + 12;
        ui.rect((float)x - 6, 4, 1, 13, COL_EDGE);
        x += ui.text((float)x, 7, fmtM(g.P.cash), COL_GOLD) + 4; char b[64];
        snprintf(b, sizeof b, "%s%s/s", g.incomeRate >= 0 ? "+" : "", fmtM(g.incomeRate)); x += ui.text((float)x, 7, b, g.incomeRate >= 0 ? COL_GOOD : COL_BAD) + 10;
        if (ui.hover(18, 0, (float)x, 20)) ui.setTip("Cash, and what you are making per second after wages.");
        int x0 = x; x += ui.text((float)x, 7, "RP", COL_DIM) + 3; x += ui.text((float)x, 7, fmtN(g.P.rp), COL_BLUE) + 3; snprintf(b, sizeof b, "+%s/s", fmtN(g.rpRate)); x += ui.text((float)x, 7, b, cmul(COL_BLUE, 0.7f)) + 10;
        if (ui.hover((float)x0, 0, (float)(x - x0), 20)) ui.setTip("Research points. Engineers and labs make them; spend them in RESEARCH.");
        x0 = x; x += ui.text((float)x, 7, "CREW", COL_DIM) + 3; snprintf(b, sizeof b, "%d/%d", g.crew(), g.crewCap()); x += ui.text((float)x, 7, b, g.crew() >= g.crewCap() ? COL_BAD : COL_TEXT) + 10;
        if (ui.hover((float)x0, 0, (float)(x - x0), 20)) ui.setTip("Crew and housing. Build bunkhouses in CREW for more beds.");
        if (g.powerSup > 0 || g.powerDem > 0) { x0 = x; x += ui.text((float)x, 7, "PWR", COL_DIM) + 3; snprintf(b, sizeof b, "%s/%s", fmtN(g.powerSup), fmtN(g.powerDem)); x += ui.text((float)x, 7, b, g.powerRatio < 0.999 ? COL_BAD : COL_GOOD) + 10;
            if (ui.hover((float)x0, 0, (float)(x - x0), 20)) ui.setTip("Power made / power wanted. Short power slows every electric machine and rig."); }
        // world progress, right aligned
        double pct = g.P.lifeMined / earthMass() * 100; if (pct < 1e-3) snprintf(b, sizeof b, "%.2e%%", pct); else if (pct < 10) snprintf(b, sizeof b, "%.4f%%", pct); else snprintf(b, sizeof b, "%.2f%%", pct);
        float bw = 60; float bx = W - bw - 6; ui.bar(bx, 7, bw, 7, pct > 0 ? tmax(0.02, pct / 100) : 0, HEX(0x5ab4dc)); int tw = ui.textW(b); ui.text(bx - tw - 4, 7, b, COL_TEXT); ui.textR(bx - tw - 8, 7, "WORLD", COL_DIM);
        if (ui.hover(bx - tw - 50, 0, bw + tw + 56, 20)) ui.setTip("How much of the planet you have dug up. 5.97 sextillion tonnes to go.");
    }
    bool techBadge() const { for (int t = 0; t < N_TECH; t++) if (g.techAfford(t)) return true; return false; }
    bool worksBadge() const { for (int m = 0; m < N_MACH; m++) if (g.P.units[m] && g.P.ops[m] < g.opsNeeded(m)) return true; return false; }
    void drawNav() {
        float y = 26; for (int t = 0; t < N_TAB; t++) {
            bool on = tab == t; float x = 4, w = 72, h = 18;
            if (on) { ui.panel(x, y, w + 4, h, HEX(0x3a2c20), COL_GOLD); } else if (ui.hover(x, y, w, h)) ui.panel(x, y, w, h, HEX(0x2c221a), COL_EDGE_HI);
            char k[4]; snprintf(k, sizeof k, "%d", t + 1); ui.text(x + 5, y + 6, k, on ? COL_GOLD : COL_DIM, 1, 1); ui.text(x + 14, y + 6, TAB_NAMES[t], on ? COL_GOLD : COL_TEXT);
            bool badge = (t == TAB_TECH && techBadge()) || (t == TAB_WORKS && worksBadge()); if (badge) { float bx = x + w - 8, by = y + 6; ui.rect(bx, by, 4, 6, COL_BAD); ui.rect(bx + 1, by + 7, 2, 1, COL_BAD); }
            if (ui.clicked(x, y, w, h)) { tab = t; sfx(S_CLICK, 0.5f); }
            y += h + 2;
        }
        // a little summary under the tabs
        y += 6; ui.rect(6, y, 68, 1, COL_EDGE); y += 5; char b[64];
        ui.text(6, y, "TOOL", COL_DIM); y += 10; ui.wrap(6, y, 70, TOOLS[g.P.tool].name, COL_TEXT); y += ui.wrapH(70, TOOLS[g.P.tool].name) + 2;
        ui.text(6, y, "DUG / S", COL_DIM); y += 10; snprintf(b, sizeof b, "%s t", fmtN(g.dugRate)); ui.text(6, y, b, COL_TEXT); y += 12;
        ui.text(6, y, "WAGES / S", COL_DIM); y += 10; ui.text(6, y, fmtM(g.wagesPerSec), g.unpaid ? COL_BAD : COL_TEXT); y += 12;
        ui.text(6, y, "PLAYED", COL_DIM); y += 10; ui.text(6, y, fmtT(g.P.playTime), COL_TEXT);
    }
    void drawStock() {
        int W = ui.W, H = ui.H; float x = (float)W - 156, y = 26, w = 152, h = (float)H - 30; ui.panel(x, y, w, h);
        ui.text(x + 5, y + 4, "STOCKPILE", COL_GOLD); char b[64]; snprintf(b, sizeof b, "cap %s", fmtN(g.storageCap())); ui.textR(x + w - 5, y + 4, b, COL_DIM);
        if (ui.hover(x, y, w, 14)) ui.setTip("Everything you hold. Each material is capped by your warehouses (CREW tab); anything over the cap is lost. Numbers on the right are the change per second.");
        float top = y + 15, bot = y + h - 3; ui.clip((int)x + 1, (int)top, (int)(x + w - 1), (int)bot);
        if (ui.hover(x, top, w, bot - top) && ui.wheel) { stockScroll -= ui.wheel * 30; }
        stockScroll = clampf(stockScroll, 0, tmax(0.0f, stockMax)); float yy = top - stockScroll; int lastCat = -1; static const char* CN[5] = { "RAW", "CONCENTRATES", "CRUDE METAL", "PURE METAL", "MATERIALS" };
        for (int i = 0; i < N_ITEMS; i++) {
            if (!g.P.seen[i]) continue;
            if (ITEMS[i].cat != lastCat) { lastCat = ITEMS[i].cat; yy += 2; ui.text(x + 5, yy, CN[lastCat], HEX(0x6a5a48), 1, 1); yy += 10; }
            bool hv = ui.hover(x + 2, yy - 1, w - 4, 10); if (hv) ui.rect(x + 2, yy - 1, w - 4, 10, HEX(0x3a2e24));
            ui.swatch(x + 5, yy + 1, HEX(ITEMS[i].col)); ui.text(x + 12, yy, ITEMS[i].name, COL_TEXT);
            double s = g.P.stock[i], cap = g.storageCap(); ui.textR(x + w - 38, yy, fmtN(s), s >= cap * 0.999 ? COL_BAD : s >= cap * 0.8 ? COL_GOLD : COL_TEXT);
            double r = g.rate[i]; if (fabs(r) > 1e-4) { snprintf(b, sizeof b, "%s%s", r > 0 ? "+" : "", fmtN(r)); ui.textR(x + w - 5, yy, b, r > 0 ? cmul(COL_GOOD, 0.8f) : cmul(COL_BAD, 0.85f)); }
            if (hv) { char t[320]; snprintf(t, sizeof t, "%s\n%s\nPrice now %s/t (base %s)\nChange %s/s, lifetime made %s", ITEMS[i].name, ITEMS[i].desc, fmtM(g.price(i)), fmtM(ITEMS[i].price), fmtN(r), fmtN(g.P.made[i])); ui.setTip(t); }
            yy += 10;
        }
        stockMax = yy + stockScroll - bot + 4; ui.noClip();
        if (stockMax > 0) { float th = bot - top; float kh = tmax(10.0f, th * th / (th + stockMax)); float ky = top + (th - kh) * (stockScroll / tmax(1.0f, stockMax)); ui.rect(x + w - 3, ky, 2, kh, COL_EDGE_HI); }
    }
    void drawLog() {
        float x = (float)L, y = (float)B + 3, w = (float)(R - L), h = (float)ui.H - 4 - y; ui.panel(x, y, w, h, HEX(0x1c1612));
        ui.text(x + 5, y + 4, ">", COL_GOLD); ui.text(x + 12, y + 4, g.hint(), COL_GOLD);
        int n = (int)g.log.size(); float yy = y + 15; for (int k = 0; k < 1 && n - 1 - k >= 0; k++) { const Msg& m = g.log[n - 1 - k]; float age = (float)(g.P.playTime - m.at); u32 c = HEX(m.col); if (age > 20) c = cmix(c, COL_DIM, 0.6f); ui.text(x + 5, yy, m.t, c); yy += 10; }
        if (ui.hover(x, y, w, h) && n) { std::string s = "Recent events:\n"; for (int k = n - 1; k >= 0 && k >= n - 8; k--) { s += g.log[k].t; s += "\n"; } ui.setTip(s); }
    }
    // a scrolling region in the centre; returns the y to start drawing at
    float beginScroll(float top) {
        ui.clip(L, (int)top, R, B); if (ui.hover((float)L, top, (float)(R - L), B - top) && ui.wheel) scroll[tab] -= ui.wheel * 36;
        scroll[tab] = clampf(scroll[tab], 0, tmax(0.0f, scrollMax[tab])); return top - scroll[tab];
    }
    void endScroll(float top, float yEnd) {
        scrollMax[tab] = yEnd + scroll[tab] - B + 4; ui.noClip();
        if (scrollMax[tab] > 0) { float th = B - top; float kh = tmax(10.0f, th * th / (th + scrollMax[tab])); float ky = top + (th - kh) * (scroll[tab] / tmax(1.0f, scrollMax[tab])); ui.rect((float)R - 3, ky, 2, kh, COL_EDGE_HI); }
    }
    void heading(float x, float y, const char* t) { ui.text(x, y, t, COL_GOLD, 1, 2); ui.rect(x + ui.textW(t) + 4, y + 3, (float)R - 6 - (x + ui.textW(t) + 4), 1, COL_EDGE); }

    // ================================================================ MINE
    u32 layerColor(int s, int l) const {
        const LayerDef& Ld = SITES[s].L[l]; float r = 0, gg = 0, b = 0, W = 0;
        for (int k = 0; k < 8; k++) if (Ld.comp[k].n > 0) { u32 c = HEX(ITEMS[Ld.comp[k].item].col); float w = (float)Ld.comp[k].n; r += CR(c) * w; gg += CG(c) * w; b += CB(c) * w; W += w; }
        u32 c = RGBA((int)(r / W), (int)(gg / W), (int)(b / W)); return cmix(cmul(c, 0.55f), HEX(0x2a1e16), 0.35f);
    }
    void drawMiner(float x, float y, float t, int i, bool lamp) {   // y is the floor
        float ph = t * 3.2f + i * 1.7f; bool up = fmodf(ph, 1.0f) < 0.5f; float bob = up ? 0 : 1;
        ui.rect(x + 1, y - 8 + bob, 3, 1, HEX(0xf0c840)); ui.rect(x + 1, y - 7 + bob, 3, 1, HEX(0xd8a838)); if (lamp) ui.rect(x + 4, y - 7 + bob, 1, 1, HEX(0xffffc0));
        ui.rect(x + 1, y - 6 + bob, 3, 1, HEX(0xd8a080)); ui.rect(x, y - 5 + bob, 5, 2, HEX(0x3c64a0)); ui.rect(x + 1, y - 3 + bob, 3, 1, HEX(0x3c64a0)); ui.rect(x + 1, y - 2, 1, 2, HEX(0x3a2c22)); ui.rect(x + 3, y - 2, 1, 2, HEX(0x3a2c22));
        if (up) { ui.rect(x + 4, y - 10, 1, 5, HEX(0x8a5a30)); ui.rect(x + 3, y - 11, 4, 1, HEX(0xb4b4be)); }
        else { ui.rect(x + 5, y - 4, 3, 1, HEX(0x8a5a30)); ui.rect(x + 8, y - 5, 1, 4, HEX(0xb4b4be)); }
    }
    void drawRig(float x, float y, int r, float t, int i) {
        float sh = sinf(t * 8 + i) > 0 ? 0 : 1;
        if (r == R_SHOVEL) { ui.rect(x, y - 6, 10, 4, HEX(0xd8a030)); ui.rect(x + 1, y - 2, 9, 2, HEX(0x403830)); ui.rect(x + 2, y - 9, 3, 3, HEX(0x806040)); ui.rect(x + 10, y - 8 + sh, 5, 1, HEX(0x9a8a70)); ui.rect(x + 14, y - 7 + sh, 3, 3, HEX(0x707070)); }
        else if (r == R_BUCKET) { ui.rect(x, y - 5, 12, 3, HEX(0xe0b030)); ui.rect(x, y - 2, 12, 2, HEX(0x403830)); ui.rect(x + 10, y - 9, 8, 1, HEX(0xe0b030)); float a = t * 4; for (int k = 0; k < 6; k++) { float aa = a + k * 1.047f; ui.rect(x + 18 + cosf(aa) * 4, y - 9 + sinf(aa) * 4, 2, 2, HEX(0x909090)); } }
        else if (r == R_TBM) { ui.rect(x, y - 8, 16, 7, HEX(0x707880)); ui.rect(x + 1, y - 7, 14, 1, HEX(0xa0a8b0)); ui.rect(x + 16, y - 9, 2, 9, sh ? HEX(0xc0c0c0) : HEX(0xe0e0e0)); ui.rect(x, y - 1, 16, 1, HEX(0x303030)); }
        else if (r == R_MANTLE) { ui.rect(x + 3, y - 12, 6, 10, HEX(0xb03020)); ui.rect(x + 4, y - 11, 1, 8, HEX(0xe06040)); ui.rect(x + 5, y - 2, 2, 2 + sh, HEX(0xffd060)); ui.rect(x, y - 3, 12, 1, HEX(0x403030)); }
        else { float gl = 0.6f + 0.4f * sinf(t * 6 + i); ui.rect(x + 1, y - 4, 5, 3, cmul(HEX(0x40e0f0), gl)); ui.rect(x, y - 1, 1, 1, HEX(0x40e0f0)); ui.rect(x + 6, y - 1, 1, 1, HEX(0x40e0f0)); ui.rect(x + 3, y - 5, 1, 1, HEX(0xffffff)); }
    }
    void drawMineViz(int s, float x, float y, float w, float h) {
        const SiteDef& S = SITES[s]; const MineState& M = g.P.mine[s]; ui.panel(x - 2, y - 2, w + 4, h + 4, COL_INK);
        ui.clip((int)x, (int)y, (int)(x + w), (int)(y + h));
        float skyH = 26; ui.vgrad(x, y, w, skyH, cmul(HEX(S.sky), 0.7f), cmix(HEX(S.sky), HEX(0xffe0b0), 0.35f));
        for (int k = 0; k < 3; k++) { float cx = x + fmodf(time * (3 + k) + k * 53.0f + s * 31, w + 40) - 20; ui.rect(cx, y + 5 + k * 5, 14, 2, calpha(HEX(0xffffff), 70)); ui.rect(cx + 3, y + 4 + k * 5, 7, 1, calpha(HEX(0xffffff), 70)); }
        int nl = S.nl; float gy = y + skyH, hb = (h - skyH) / nl; ui.rect(x, gy - 2, w, 3, HEX(S.grass)); ui.rect(x, gy - 2, w, 1, cmix(HEX(S.grass), HEX(0xffffff), 0.3f));
        int faces = g.facesOf(s); float cw = clampf(18.0f + faces * 7.0f, 18, w - 20), cx = x + (w - cw) / 2 + 6, shx = cx - 9;
        u32 seed = 1000 + s * 77;
        for (int l = 0; l < nl; l++) {
            const LayerDef& Ld = S.L[l]; float ly = gy + 1 + l * hb; u32 base = layerColor(s, l); ui.rect(x, ly, w, hb, base); ui.rect(x, ly, w, 1, cmix(base, COL_INK, 0.4f));
            double W = 0; for (int k = 0; k < 8; k++) W += Ld.comp[k].n;
            for (int cy = 0; cy < (int)(hb / 3); cy++) for (int cxx = 0; cxx < (int)(w / 3); cxx++) {
                u32 hsh = hash2(cxx, cy + l * 200, seed); if ((hsh & 255) > 46) continue; double pick = ((hsh >> 8) & 0xffff) / 65536.0 * W; int it = Ld.comp[0].item;
                for (int k = 0; k < 8; k++) { pick -= Ld.comp[k].n; if (pick < 0) { it = Ld.comp[k].item; break; } }
                u32 c = HEX(ITEMS[it].col); bool rare = ITEMS[it].price >= 80; if (!rare) c = cmix(c, base, 0.45f);
                float px = x + cxx * 3 + (hsh >> 24) % 2, py = ly + 2 + cy * 3 + (hsh >> 26) % 2; ui.rect(px, py, rare ? 2.0f : 1.0f, rare ? 2.0f : 1.0f, c); if (rare && ((hsh >> 20) & 7) == 0) ui.rect(px, py, 1, 1, cmix(c, HEX(0xffffff), 0.7f));
            }
            ui.text(x + 3, ly + 3, Ld.name, calpha(COL_TEXT, 200));
        }
        // the dug cavity, layer by layer
        float floorY = gy + 1; int wl = g.workLayer(s);
        for (int l = 0; l < nl; l++) {
            double p = M.mined[l] / S.L[l].mass; if (p <= 0) break; float ly = gy + 1 + l * hb, hc = (float)(hb * p); if (hc < 2 && p > 0) hc = 2;
            ui.rect(cx, ly, cw, hc, HEX(0x0e0a08)); ui.rect(cx, ly, 1, hc, HEX(0x1c1410)); ui.rect(cx + cw - 1, ly, 1, hc, HEX(0x1c1410));
            for (float bx = cx + 6; bx < cx + cw - 3; bx += 14) ui.rect(bx, ly, 2, hc, HEX(0x5a3a20));
            for (float by = ly + 8; by < ly + hc - 2; by += 12) ui.rect(cx, by, cw, 1, HEX(0x4a3018));
            if (g.has(T_LIGHT)) for (float bx = cx + 12; bx < cx + cw - 3; bx += 28) for (float by = ly + 4; by < ly + hc - 2; by += 24) { ui.rect(bx, by, 1, 1, HEX(0xffe8a0)); ui.rect(bx - 1, by + 1, 3, 1, calpha(HEX(0xffe8a0), 60)); }
            floorY = ly + hc;
        }
        // the shaft: a ladder and the hauling bucket
        if (floorY > gy + 2) {
            ui.rect(shx, gy - 2, 7, floorY - gy + 2, HEX(0x0c0806)); for (float ly2 = gy; ly2 < floorY; ly2 += 3) ui.rect(shx + 1, ly2, 5, 1, HEX(0x5a3a20));
            int hauls = tmin(M.haulers, 4); for (int k = 0; k < hauls + 1; k++) { float ph = fmodf(time * 0.25f + k * 0.37f, 1.0f); float by = gy + (floorY - gy) * (ph < 0.5f ? ph * 2 : 2 - ph * 2); ui.rect(shx + 3, gy - 2, 1, by - gy + 2, HEX(0x9a8a70)); ui.rect(shx + 1, by, 5, 3, ph < 0.5f ? HEX(0x707070) : HEX(0x8a6a4a)); }
            if (g.has(T_HEADFRAME)) { ui.rect(shx - 3, gy - 18, 1, 16, HEX(0x5a5a60)); ui.rect(shx + 9, gy - 18, 1, 16, HEX(0x5a5a60)); ui.rect(shx - 3, gy - 18, 13, 1, HEX(0x5a5a60)); ui.rect(shx + 2, gy - 20, 3, 3, HEX(0x8a8a90)); }
            else { ui.rect(shx - 1, gy - 8, 1, 6, HEX(0x6a4a2a)); ui.rect(shx + 7, gy - 8, 1, 6, HEX(0x6a4a2a)); ui.rect(shx - 1, gy - 8, 9, 1, HEX(0x6a4a2a)); }
        }
        // the crew and rigs on the floor
        float fx = cx + 3; int shown = 0, maxShow = (int)((cw - 4) / 8);
        for (int r = 0; r < R_REPL && shown < maxShow; r++) for (int k = 0; k < (int)M.rigs[r] && shown < maxShow; k++) { drawRig(fx, floorY, r, time, k); fx += r == R_SHOVEL ? 18 : r == R_BUCKET ? 24 : r == R_TBM ? 20 : 14; shown += 2; }
        if (g.P.repl >= 1 && wl >= 0) { int nr = tmin(6, (int)log2(g.P.repl) + 1); for (int k = 0; k < nr && shown < maxShow; k++) { drawRig(fx, floorY, R_REPL, time, k); fx += 9; shown++; } }
        for (int k = 0; k < M.miners && shown < maxShow; k++) { drawMiner(fx, floorY, time, k, g.has(T_LIGHT)); fx += 8; shown++; }
        // you, at the top of the shaft
        drawMiner(shx - 8, gy - 2, digCool > 0 ? time * 3 : 0.2f, 99, false);
        // layers not yet opened
        for (int l = M.depth + 1; l < nl; l++) {
            float ly = gy + 1 + l * hb; ui.rect(x, ly, w, hb, calpha(COL_INK, 150)); for (float d = -hb; d < w; d += 8) for (float k = 0; k < hb; k += 2) ui.rect(x + d + k, ly + k, 1, 1, calpha(HEX(0x000000), 120));
            ui.textC(x + w / 2, ly + hb / 2 - 3, "SEALED", COL_DIM);
        }
        if (wl < 0) { const char* t = g.exhausted(s) ? "WORKED OUT" : "OPEN THE NEXT LAYER"; float tw = (float)ui.textW(t); ui.rect(x + w / 2 - tw / 2 - 4, floorY - 14, tw + 8, 11, calpha(COL_INK, 200)); ui.textC(x + w / 2, floorY - 12, t, COL_GOLD); }
        ui.noClip();
        // dig by clicking
        if (ui.hover(x, y, w, h)) ui.setTip("Click to dig (or hold SPACE).");
        if (ui.clicked(x, y, w, h)) doDig(cx + cw / 2, floorY);
        lastFloorX = cx + cw / 2; lastFloorY = floorY;
    }
    float lastFloorX, lastFloorY;
    void doDig(float px, float py) {
        double t = g.clickDig(); if (t <= 0) { sfx(S_ERR, 0.3f); return; }
        int s = g.P.cur, l = g.workLayer(s); u32 c = l >= 0 ? HEX(ITEMS[SITES[s].L[l].comp[(int)rnd(0, 2.99f)].item].col) : HEX(0x806040);
        spark(px + rnd(-6, 6), py - 1, c, 6, 50); char b[32]; snprintf(b, sizeof b, "+%st", fmtN(t)); floatText(px + rnd(-8, 8), py - 10, b, COL_TEXT); sfx(rnd() < 0.5f ? S_DIG : S_DIG2, 0.55f, rnd(0.85f, 1.15f)); digCool = 0.25f;
    }
    // a row: label, value, then buttons laid out from the right
    void tabMine() {
        int s = g.P.cur; if (!g.P.mine[s].owned) s = g.P.cur = 0; const SiteDef& S = SITES[s]; MineState& M = g.P.mine[s]; char b[160];
        // site switcher
        int owned[16], no = 0, at = 0; for (int k = 0; k < N_SITES; k++) if (g.P.mine[k].owned) { if (k == s) at = no; owned[no++] = k; }
        float y = (float)T + 2;
        if (ui.button((float)L, y, 14, 13, "<", no > 1)) g.P.cur = owned[(at + no - 1) % no];
        if (ui.button((float)L + 16, y, 14, 13, ">", no > 1)) g.P.cur = owned[(at + 1) % no];
        ui.text((float)L + 36, y + 3, S.name, COL_GOLD, 1, 2); snprintf(b, sizeof b, "claim %d of %d", at + 1, no); ui.textR((float)R - 4, y + 3, b, COL_DIM);
        float vx = (float)L + 2, vy = y + 18, vw = tmin(150.0f, (R - L) * 0.4f), vh = (float)B - vy - 3; drawMineViz(s, vx, vy, vw, vh);
        // the info column
        float x = vx + vw + 8, xr = (float)R - 4, cw = xr - x; float yy = vy; int wl = g.workLayer(s); int li = wl >= 0 ? wl : M.depth;
        const LayerDef& Ld = S.L[li];
        snprintf(b, sizeof b, "LAYER %d/%d", li + 1, S.nl); int lw = ui.text(x, yy, b, COL_DIM); ui.text(x + lw + 5, yy, Ld.name, COL_TEXT); snprintf(b, sizeof b, "hardness %.1f", Ld.hard); ui.textR(xr, yy, b, COL_DIM); yy += 10;
        ui.bar(x, yy, cw, 6, M.mined[li] / Ld.mass, HEX(0xb48a50)); yy += 8; snprintf(b, sizeof b, "%s of %s t left", fmtN(Ld.mass - M.mined[li]), fmtN(Ld.mass)); ui.text(x, yy, b, COL_DIM); yy += 11;
        { double W = 0; for (int k = 0; k < 8; k++) W += Ld.comp[k].n; int n = 0; for (int k = 0; k < 8; k++) if (Ld.comp[k].n > 0) { float cx2 = x + (n % 2) * (cw / 2), cy2 = yy + (n / 2) * 9; ui.swatch(cx2, cy2 + 1, HEX(ITEMS[Ld.comp[k].item].col)); snprintf(b, sizeof b, "%s %s%%", ITEMS[Ld.comp[k].item].name, Ld.comp[k].n / W * 100 >= 1 ? fmtN(floor(Ld.comp[k].n / W * 100 + 0.5)) : fmtN(Ld.comp[k].n / W * 100)); ui.text(cx2 + 7, cy2, b, COL_TEXT); n++; } yy += ((n + 1) / 2) * 9 + 4; }
        ui.rect(x, yy, cw, 1, COL_EDGE); yy += 4;
        // the dig button and tool
        snprintf(b, sizeof b, "DIG  +%s t", fmtN(g.clickTons(s))); if (ui.button(x, yy, 88, 15, b, wl >= 0, 1, "Dig by hand with your tool. Hold SPACE to keep digging.")) doDig(lastFloorX, lastFloorY);
        if (wl < 0 && (M.miners || M.haulers)) { if (ui.button(x + 92, yy, cw - 92, 15, "MOVE CREW TO NEXT CLAIM", true, 0, "Nothing to dig here right now: send these miners and haulers to your deepest claim that still has work.")) g.moveCrew(s); }
        else { snprintf(b, sizeof b, "%s t per dig", fmtN(g.clickTons(s))); ui.text(x + 94, yy + 4, TOOLS[g.P.tool].name, COL_TEXT); }
        yy += 18;
        if (g.P.tool + 1 < N_TOOLS) {
            int t = g.P.tool + 1; Cost c = g.toolCost(t); bool tech = g.has(TOOLS[t].tech);
            std::string lab = std::string("TOOL: ") + TOOLS[t].name + " " + (tech ? costStr(c) : std::string("(needs ") + TECHS[TOOLS[t].tech].name + ")"); while (ui.textW(lab.c_str()) > cw - 8 && lab.size() > 4) lab.pop_back();
            char tipb[200]; snprintf(tipb, sizeof tipb, "Upgrade to the %s: digs %s t per click and makes every miner %.1fx faster.", TOOLS[t].name, fmtN(TOOLS[t].power), TOOLS[t].power / TOOLS[g.P.tool].power);
            std::string tp = tech ? costTip(tipb, c) : std::string(tipb) + "\nNeeds the research: " + TECHS[TOOLS[t].tech].name;
            if (ui.button(x, yy, cw, 13, lab.c_str(), tech && g.afford(c), tech && g.afford(c) ? 1 : 0, tp.c_str())) g.buyTool(); else if (tech && rclickImport(x, yy, cw, 13, c)) g.buyTool();
            yy += 16;
        }
        yy += 2;
        // crew
        auto crewRow = [&](const char* name, int r, int have, int cap, std::string info, const char* tp) {
            ui.text(x, yy + 3, name, COL_TEXT); snprintf(b, sizeof b, cap >= 0 ? "%d/%d" : "%d", have, cap); int nw = ui.text(x + 42, yy + 3, b, COL_GOLD);
            ui.text(tmax(x + 74, x + 42 + nw + 6), yy + 3, info.c_str(), COL_DIM);
            float bx = xr - 24; if (ui.button(bx, yy, 24, 13, "-", have > 0, 0, "Let one go (no refund).")) for (int k = 0; k < bulk(); k++) g.fire(r, s);
            bx -= 64; snprintf(b, sizeof b, "+ %s", fmtM(g.hireCost(r))); std::string tt = std::string(tp) + "\nShift: x10, Ctrl: x100."; if (g.crew() >= g.crewCap()) tt += "\nNo beds: build a bunkhouse in CREW.";
            if (ui.button(bx, yy, 62, 13, b, g.canHire(r, s), 0, tt.c_str())) for (int k = 0; k < bulk(); k++) if (!g.hire(r, s)) break;
            yy += 15;
        };
        snprintf(b, sizeof b, "%s t/s", fmtN(g.mDig[s])); crewRow("Miners", CR_MINER, M.miners, g.minersMax(s), b, "Hire a miner. Five can work each face of the mine.");
        snprintf(b, sizeof b, "%s t/s", fmtN(g.mHaul[s])); crewRow("Haulers", CR_HAULER, M.haulers, -1, b, "Hire a hauler. Miners can only send up what the haulers carry. Deeper layers haul slower.");
        if (wl >= 0) { bool hl = g.mDig[s] > g.mHaul[s] * 1.02; snprintf(b, sizeof b, "Output %s t/s", fmtN(g.mOut[s])); ui.text(x, yy, b, COL_TEXT); if (hl) ui.textR(xr, yy, "haul-limited! hire haulers", COL_BAD); else if (g.mDig[s] > 0 && g.mHaul[s] > g.mDig[s] * 1.5) ui.textR(xr, yy, "haulers idle", COL_DIM); yy += 11; }
        ui.rect(x, yy, cw, 1, COL_EDGE); yy += 4;
        // widen and deepen
        { Cost c = g.widenCost(s); snprintf(b, sizeof b, "Faces %d", g.facesOf(s)); ui.text(x, yy + 3, b, COL_TEXT); std::string lab = "WIDEN " + costStr(c);
          if (ui.button(x + 50, yy, cw - 50, 13, lab.c_str(), g.afford(c), 0, costTip("Widen the mine: +2 faces, room for 10 more miners and 2 more rigs.", c).c_str())) g.widen(s); else if (rclickImport(x + 50, yy, cw - 50, 13, c)) g.widen(s); yy += 15; }
        if (M.depth + 1 < S.nl) {
            int l = M.depth + 1; const LayerDef& N = S.L[l]; Cost c = g.layerCost(s, l); bool tech = g.has(N.tech);
            std::string lab = std::string("OPEN ") + N.name + " " + (tech ? costStr(c) : std::string("(needs ") + TECHS[N.tech].name + ")");
            char tp[200]; snprintf(tp, sizeof tp, "Open the next layer: the %s, %s t, hardness %.1f.", N.name, fmtN(N.mass), N.hard);
            if (ui.button(x, yy, cw, 13, lab.c_str(), tech && g.afford(c), wl < 0 ? 1 : 0, costTip(tp, c).c_str())) g.deepen(s); else if (tech && rclickImport(x, yy, cw, 13, c)) g.deepen(s); yy += 15;
        } else { ui.text(x, yy + 3, g.exhausted(s) ? "Every layer is worked out." : "This is the bottom layer.", COL_DIM); yy += 15; }
        // rigs
        bool anyRig = false; for (int r = 0; r < N_RIG; r++) if (g.has(RIGS[r].tech)) anyRig = true;
        if (anyRig) {
            ui.rect(x, yy, cw, 1, COL_EDGE); yy += 4; snprintf(b, sizeof b, "RIGS %d/%d", g.rigsIn(s), g.facesOf(s)); ui.text(x, yy, b, COL_DIM); snprintf(b, sizeof b, "%s t/s", fmtN(g.mRig[s])); ui.textR(xr, yy, b, COL_DIM); yy += 10;
            for (int r = 0; r < N_RIG; r++) { if (!g.has(RIGS[r].tech)) continue; Cost c = g.rigCost(s, r); double n = r == R_REPL ? g.P.repl : M.rigs[r];
                ui.text(x, yy + 3, RIGS[r].name, COL_TEXT); ui.text(x + 70, yy + 3, fmtN(floor(n)), COL_GOLD);
                bool room = g.rigRoom(s, r); int scrap = r != R_REPL && g.rigsIn(s) >= g.facesOf(s) ? g.rigToScrap(s, r) : -1;
                std::string note = scrap >= 0 ? std::string("Every face is busy: this replaces a ") + RIGS[scrap].name + "." : std::string();
                std::string lab = "+ " + costStr(c); if (ui.textW(lab.c_str()) > cw - 96 - 8) lab = std::string("+ ") + fmtM(c.cash) + " + materials"; std::string tp = costTip(RIGS[r].desc, c, room ? (scrap >= 0 ? note.c_str() : 0) : "No free faces: widen the mine.");
                if (ui.button(x + 96, yy, cw - 96, 13, lab.c_str(), room && g.afford(c), 0, tp.c_str())) g.buyRig(s, r); else if (room && rclickImport(x + 96, yy, cw - 96, 13, c)) g.buyRig(s, r); yy += 15; }
        }
    }

    // ================================================================ WORKS
    std::string chipLabel(int r) const {
        const RecipeDef& Rd = RECIPES[r]; if (!g.has(Rd.tech)) return "?"; std::string s;
        if (Rd.mach == M_CRUSHER) { s = ITEMS[Rd.in[0].item].name; size_t p = s.find(" Ore"); if (p != std::string::npos) s = s.substr(0, p); return s; }
        if (Rd.out[0].n > 0) return ITEMS[Rd.out[0].item].name; if (Rd.rp > 0) return std::string(ITEMS[Rd.in[0].item].name) + " > RP"; return std::string("burn ") + ITEMS[Rd.in[0].item].name;
    }
    void tabWorks() {
        float top = (float)T + 2; char b[200]; float x = (float)L + 2, xr = (float)R - 6;
        // power summary
        snprintf(b, sizeof b, "POWER  %s made / %s used", fmtN(g.powerSup), fmtN(g.powerDem)); ui.text(x, top + 2, b, g.powerRatio < 0.999 ? COL_BAD : COL_TEXT);
        snprintf(b, sizeof b, "operators run %sx machines each", fmtN(g.opMult())); ui.textR(xr, top + 2, b, COL_DIM); top += 13;
        float y = beginScroll(top);
        int shown = 0;
        for (int m = 0; m < N_MACH; m++) {
            if (!g.machUnlocked(m)) continue; shown++; const MachDef& D = MACHS[m]; Cost c = g.machCost(m);
            float rh = 0; float y0 = y;
            {   // measure the recipe chips first so the panel fits them
                float cx = x + 4; int lines = 1; if (D.powerGen > 0) { snprintf(b, sizeof b, "+%s power each", fmtN(D.powerGen)); cx += ui.textW(b) + 8; }
                for (int r = 0; r < N_RECIPES; r++) { if (RECIPES[r].mach != m) continue; float w = ui.btnW(chipLabel(r).c_str(), 20); if (cx + w > xr - 66) { cx = x + 4; lines++; } cx += w + 2; }
                rh = 17 + lines * 13 + 2;
            }
            ui.panel(x, y, xr - x, rh, HEX(0x2a2119));
            ui.text(x + 4, y + 4, D.name, COL_GOLD); snprintf(b, sizeof b, "x%d", g.P.units[m]); ui.text(x + 4 + ui.textW(D.name) + 5, y + 4, b, COL_TEXT);
            if (ui.hover(x + 2, y + 2, 120, 10)) { snprintf(b, sizeof b, "%s\nSpeed %.2f cycles/s each.", D.desc, D.speed); ui.setTip(b); }
            // status
            const char* st = 0; u32 sc = COL_DIM; int need = g.opsNeeded(m);
            if (!g.P.units[m]) st = "not built"; else if (!g.P.ops[m]) { st = "no operator"; sc = COL_BAD; }
            else if (D.powerUse > 0 && g.powerRatio < 0.999) { snprintf(b, sizeof b, "power %d%%", (int)(g.powerRatio * 100)); st = b; sc = COL_BAD; }
            else if (g.machLoad[m] < 0.02) { st = D.powerGen > 0 ? "no fuel" : "starved"; sc = COL_BAD; }
            else { static char lb[32]; snprintf(lb, sizeof lb, "busy %d%%", (int)tmin(100.0, g.machLoad[m] * 100 + 0.5)); st = lb; sc = COL_GOOD; }
            ui.textR(xr - 5, y + 20, st, sc);
            // build and operator buttons, from the right
            std::string lab = "BUILD " + costStr(c); float bw = ui.btnW(lab.c_str(), 60); float bx = xr - 3 - bw;
            if (ui.button(bx, y + 2, bw, 13, lab.c_str(), g.afford(c), 0, costTip(D.desc, c, "\nShift: x10, Ctrl: x100.").c_str())) { for (int k = 0; k < bulk(); k++) if (!g.buyMach(m)) break; } else if (rclickImport(bx, y + 2, bw, 13, c)) g.buyMach(m);
            bx -= 20; if (ui.button(bx, y + 2, 18, 13, "-", g.P.ops[m] > 0, 0, "Let an operator go.")) for (int k = 0; k < bulk(); k++) g.fire(CR_OPERATOR, m);
            bx -= 20; snprintf(b, sizeof b, "Hire an operator for %s.%s", fmtM(g.hireCost(CR_OPERATOR)), g.crew() >= g.crewCap() ? "\nNo beds: build a bunkhouse in CREW." : "");
            if (ui.button(bx, y + 2, 18, 13, "+", g.canHire(CR_OPERATOR, m), 0, b)) for (int k = 0; k < bulk(); k++) if (!g.hire(CR_OPERATOR, m)) break;
            { char cnt[16]; snprintf(cnt, sizeof cnt, "x%d", g.P.units[m]); float nameEnd = x + 4 + ui.textW(D.name) + 5 + ui.textW(cnt);
              snprintf(b, sizeof b, "ops %d/%d", g.P.ops[m], need); if (bx - 4 - ui.textW(b) < nameEnd + 6) snprintf(b, sizeof b, "%d/%d", g.P.ops[m], need);
              ui.textR(bx - 4, y + 5, b, g.P.ops[m] < need ? COL_BAD : COL_DIM); }
            // recipe chips
            float cx = x + 4, cy = y + 17;
            if (D.powerGen > 0) { snprintf(b, sizeof b, "+%s power each", fmtN(D.powerGen)); ui.text(cx, cy + 2, b, COL_BLUE); cx += ui.textW(b) + 8; }
            for (int r = 0; r < N_RECIPES; r++) {
                const RecipeDef& Rd = RECIPES[r]; if (Rd.mach != m) continue; bool unl = g.has(Rd.tech);
                std::string lab2 = chipLabel(r);
                float w = ui.btnW(lab2.c_str(), 20); if (cx + w > xr - 66) { cx = x + 4; cy += 13; }
                std::string tp; { char t2[300]; std::string ins, outs; for (int k = 0; k < 3; k++) if (Rd.in[k].n > 0) { if (!ins.empty()) ins += " + "; ins += std::string(fmtN(Rd.in[k].n)) + " " + ITEMS[Rd.in[k].item].name; }
                    for (int k = 0; k < 3; k++) if (Rd.out[k].n > 0) { if (!outs.empty()) outs += " + "; outs += std::string(fmtN(Rd.out[k].n * g.yieldMult(m))) + " " + ITEMS[Rd.out[k].item].name; }
                    if (Rd.rp > 0) outs = std::string(fmtN(Rd.rp * g.rpMult())) + " RP"; if (D.powerGen > 0) outs = "power";
                    if (unl) snprintf(t2, sizeof t2, "%s -> %s\nRunning %s cycles/s.\nClick to switch on or off. Machines work the recipes left to right.", ins.c_str(), outs.c_str(), fmtN(g.recRate[r])); else snprintf(t2, sizeof t2, "Needs the research: %s", TECHS[Rd.tech].name); tp = t2; }
                bool on = g.P.recipeOn[r] && unl; int stl = on ? 3 : 2;
                if (ui.button(cx, cy, w, 12, lab2.c_str(), unl, stl, tp.c_str())) g.P.recipeOn[r] ^= 1;
                if (on && g.recRate[r] > 1e-9) ui.rect(cx + w - 4, cy + 2, 2, 2, HEX(0xc8ff9c));
                cx += w + 2;
            }
            y = y0 + rh + 3;
        }
        if (!shown) { ui.wrap(x, y + 4, xr - x, "No machines yet. Research Sifting or Fire Clay in RESEARCH to build your first.", COL_DIM); y += 20; }
        endScroll(top, y);
    }

    // ================================================================ MARKET
    void tabMarket() {
        float top = (float)T + 2; char b[200]; float x = (float)L + 2, xr = (float)R - 6;
        snprintf(b, sizeof b, "Market depth %s", fmtM(g.liquidity())); ui.text(x, top + 2, b, COL_TEXT);
        if (ui.hover(x, top, 120, 10)) ui.setTip("How much the market can swallow. Selling pushes a price down by about (value sold / depth); prices drift back over a few minutes. Grows with your fortune and with trade research.");
        int used = 0; for (int i = 0; i < N_ITEMS; i++) if (g.P.autoSell[i]) used++;
        snprintf(b, sizeof b, "brokers %d: auto-selling %d of %d", g.P.brokers, tmin(used, g.brokerSlots()), g.brokerSlots()); ui.textR(xr, top + 2, b, g.has(T_LEDGER) ? COL_DIM : HEX(0x5a4c3c));
        if (ui.hover(xr - 160, top, 160, 10)) ui.setTip("Brokers sell every commodity you mark AUTO as soon as it lands. Research Bookkeeping, then hire them in CREW.");
        top += 12; ui.text(x + 8, top, "COMMODITY", COL_DIM); ui.textR(x + 136, top, "HELD", COL_DIM); ui.textR(x + 184, top, "PRICE", COL_DIM); ui.textR(x + 214, top, "TREND", COL_DIM); top += 10;
        float y = beginScroll(top);
        for (int i = 0; i < N_ITEMS; i++) {
            if (!g.P.seen[i]) continue; bool hv = ui.hover(x, y - 1, xr - x, 13); if (hv) ui.rect(x, y - 1, xr - x, 13, HEX(0x2e241c));
            ui.swatch(x + 1, y + 3, HEX(ITEMS[i].col)); ui.text(x + 8, y + 3, ITEMS[i].name, COL_TEXT); ui.textR(x + 136, y + 3, fmtN(g.P.stock[i]), COL_TEXT);
            ui.textR(x + 184, y + 3, fmtM(g.price(i)), COL_GOLD); double ch = (g.P.mult[i] - 1) * 100; snprintf(b, sizeof b, "%s%d%%", ch >= 0 ? "+" : "", (int)floor(ch + 0.5)); ui.textR(x + 214, y + 3, b, ch >= 0 ? COL_GOOD : COL_BAD);
            if (hv) { snprintf(b, sizeof b, "%s\n%s\nBase price %s/t. Selling all of it now would fetch about %s.", ITEMS[i].name, ITEMS[i].desc, fmtM(ITEMS[i].price), fmtM(g.liquidity() * g.P.mult[i] * (1 - exp(-g.P.stock[i] * ITEMS[i].price / g.liquidity())))); ui.setTip(b); }
            float bx = xr - 34; bool on = g.P.autoSell[i] != 0;
            if (ui.button(bx, y, 34, 12, "AUTO", g.has(T_LEDGER), on ? 3 : 2, "Brokers sell this automatically, as fast as it comes in.")) g.P.autoSell[i] ^= 1;
            bx -= 30; if (ui.button(bx, y, 28, 12, "ALL", g.P.stock[i] > 0, 0, "Sell everything you hold of this.")) { double r = g.sell(i, g.P.stock[i]); if (r > 0) { snprintf(b, sizeof b, "+%s", fmtM(r)); floatText(bx, y, b, COL_GOLD); sfx(S_COIN, 0.6f); } }
            bx -= 30; if (ui.button(bx, y, 28, 12, "HALF", g.P.stock[i] > 0, 0, "Sell half of what you hold.")) { double r = g.sell(i, g.P.stock[i] * 0.5); if (r > 0) { snprintf(b, sizeof b, "+%s", fmtM(r)); floatText(bx, y, b, COL_GOLD); sfx(S_COIN, 0.5f, 1.1f); } }
            { double n = 10.0 * bulk(); double ic = g.importCost(i, n); bx -= 30; char tp[200]; snprintf(tp, sizeof tp, "Import %s t of %s for %s (2.5x the going price, and it pushes the price up).\nShift: 100 t, Ctrl: 1,000 t.", fmtN(n), ITEMS[i].name, fmtM(ic));
              if (ui.button(bx, y, 28, 12, "BUY", g.P.cash >= ic && g.P.stock[i] + n <= g.storageCap(), 0, tp)) g.buy(i, n); }
            y += 13;
        }
        y += 4; ui.wrap(x, y, xr - x, "Anything you have ever held can be imported with BUY. Right-click a greyed-out build button to import whatever it is short of.", COL_DIM); y += 22;
        endScroll(top, y);
    }

    // ================================================================ CREW
    void tabCrew() {
        float top = (float)T + 2; char b[220]; float x = (float)L + 2, xr = (float)R - 6; float y = beginScroll(top);
        heading(x, y + 2, "CREW"); y += 14;
        snprintf(b, sizeof b, "%d crew, %d beds.  Wages %s/s.", g.crew(), g.crewCap(), fmtM(g.wagesPerSec)); ui.text(x, y, b, COL_TEXT); if (g.unpaid) ui.textR(xr, y, "UNPAID!", COL_BAD); y += 12;
        for (int r = 0; r < N_ROLE; r++) {
            bool unl = g.has(ROLES[r].tech); int n = g.roleCount(r); ui.panel(x, y, xr - x, 26, HEX(0x2a2119));
            ui.text(x + 4, y + 4, ROLES[r].name, unl ? COL_GOLD : COL_DIM); snprintf(b, sizeof b, "%d", n); ui.text(x + 56, y + 4, b, COL_TEXT);
            snprintf(b, sizeof b, "wage %s/s", fmtM(ROLES[r].wage)); ui.text(x + 80, y + 4, b, COL_DIM);
            const char* d = ROLES[r].desc; if (!unl) { snprintf(b, sizeof b, "Needs the research: %s", TECHS[ROLES[r].tech].name); d = b; } ui.text(x + 4, y + 15, d, COL_DIM);
            if (r <= CR_OPERATOR) { ui.textR(xr - 4, y + 4, r == CR_OPERATOR ? "hire in WORKS" : "hire in MINE", COL_DIM); }
            else if (unl) {
                float bx = xr - 26; if (ui.button(bx, y + 2, 22, 13, "-", n > 0, 0, "Let one go.")) for (int k = 0; k < bulk(); k++) g.fire(r, 0);
                bx -= 70; char lab[48]; snprintf(lab, sizeof lab, "HIRE %s", fmtM(g.hireCost(r))); char tp[200];
                snprintf(tp, sizeof tp, "%s%s%s", ROLES[r].desc, g.crew() >= g.crewCap() ? "\nNo beds: build a bunkhouse." : "", r == CR_FOREMAN && g.P.foremen >= g.foremanMax() ? "\nOne foreman per 15 crew." : "");
                if (ui.button(bx, y + 2, 68, 13, lab, g.canHire(r, 0), 0, tp)) for (int k = 0; k < bulk(); k++) if (!g.hire(r, 0)) break;
                if (r == CR_ENGINEER) { snprintf(b, sizeof b, "%s RP/s", fmtN(n * 0.15 * g.rpMult())); ui.textR(bx - 6, y + 4, b, COL_BLUE); }
                if (r == CR_FOREMAN) { snprintf(b, sizeof b, "+%d%%", (int)((g.foremanBonus() - 1) * 100 + 0.5)); ui.textR(bx - 6, y + 4, b, COL_GOOD); }
                if (r == CR_BROKER) { snprintf(b, sizeof b, "%d slots", g.brokerSlots()); ui.textR(bx - 6, y + 4, b, COL_DIM); }
            }
            y += 29;
        }
        y += 4; heading(x, y + 2, "BUILDINGS"); y += 14;
        { Cost c = g.bunkCost(); snprintf(b, sizeof b, "Bunkhouses %d", g.P.bunks); ui.text(x, y + 3, b, COL_TEXT); std::string lab = "BUILD " + costStr(c); float bw = ui.btnW(lab.c_str(), 80);
          char tp[128]; snprintf(tp, sizeof tp, "A bunkhouse sleeps %d more crew.", 8 * (g.has(T_HOUSING) ? 5 : 1)); if (ui.button(xr - bw, y, bw, 13, lab.c_str(), g.afford(c), 0, costTip(tp, c).c_str())) g.buyBunk(); else if (rclickImport(xr - bw, y, bw, 13, c)) g.buyBunk(); y += 16; }
        { Cost c = g.wareCost(); snprintf(b, sizeof b, "Warehouses %d", g.P.wares); ui.text(x, y + 3, b, COL_TEXT); std::string lab = "BUILD " + costStr(c); float bw = ui.btnW(lab.c_str(), 80);
          char tp[160]; snprintf(tp, sizeof tp, "Each warehouse multiplies how much of every material you can hold by 4. Now %s each.", fmtN(g.storageCap())); if (ui.button(xr - bw, y, bw, 13, lab.c_str(), g.afford(c), 0, costTip(tp, c).c_str())) g.buyWare(); else if (rclickImport(xr - bw, y, bw, 13, c)) g.buyWare(); y += 16; }
        if (g.wasted > 0) { snprintf(b, sizeof b, "Lost to full stockpiles so far: %s t", fmtN(g.wasted)); ui.text(x, y + 2, b, COL_DIM); y += 12; }
        endScroll(top, y);
    }

    // ================================================================ RESEARCH
    void tabTech() {
        float top = (float)T + 2; char b[240]; float x = (float)L + 2, xr = (float)R - 6;
        snprintf(b, sizeof b, "%s RP  (+%s/s)", fmtN(g.P.rp), fmtN(g.rpRate)); ui.text(x, top + 2, b, COL_BLUE); int done = 0; for (int t = 0; t < N_TECH; t++) done += g.P.tech[t]; snprintf(b, sizeof b, "%d of %d researched", done, N_TECH); ui.textR(xr, top + 2, b, COL_DIM); top += 13;
        float y = beginScroll(top);
        auto row = [&](int t, int mode) {   // mode 0 available, 1 locked
            const TechDef& D = TECHS[t]; ui.panel(x, y, xr - x, 26, mode ? HEX(0x201914) : HEX(0x2a2119), mode ? HEX(0x3a2e24) : COL_EDGE);
            ui.text(x + 4, y + 4, D.name, mode ? COL_DIM : COL_BLUE); std::string cs = std::string(fmtN(D.rp)) + " RP"; Cost c = g.techCost(t); if (c.cash > 0 || c.mat[0].n > 0) cs += " + " + costStr(c);
            ui.text(x + 4 + ui.textW(D.name) + 8, y + 4, cs.c_str(), mode ? HEX(0x5a4c3c) : COL_DIM);
            if (mode == 0) { ui.text(x + 4, y + 15, D.desc, COL_TEXT); bool ok = g.techAfford(t); std::string tp = costTip(D.desc, c); tp += std::string("Research ") + fmtN(g.P.rp) + " / " + fmtN(D.rp);
                if (ui.button(xr - 70, y + 6, 66, 14, "RESEARCH", ok, ok ? 1 : 0, tp.c_str())) g.research(t); else if (g.P.rp >= D.rp && rclickImport(xr - 70, y + 6, 66, 14, c)) g.research(t); }
            else { std::string need = "needs "; for (int k = 0; k < 2; k++) if (D.pre[k] >= 0 && !g.P.tech[D.pre[k]]) { if (need.size() > 6) need += ", "; need += TECHS[D.pre[k]].name; } ui.text(x + 4, y + 15, need.c_str(), HEX(0x6a5a48));
                if (ui.hover(x, y, xr - x, 26)) ui.setTip(D.desc); }
            y += 28;
        };
        heading(x, y + 2, "AVAILABLE"); y += 14; int na = 0;
        for (int t = 0; t < N_TECH; t++) if (g.techReady(t)) { row(t, 0); na++; }
        if (!na) { ui.text(x, y, "Nothing right now.", COL_DIM); y += 12; }
        // locked techs one step away
        y += 4; heading(x, y + 2, "NEXT"); y += 14; int nn = 0;
        for (int t = 0; t < N_TECH && nn < 6; t++) { if (g.P.tech[t] || g.techReady(t)) continue; bool close = false; for (int k = 0; k < 2; k++) { int p = TECHS[t].pre[k]; if (p >= 0 && (g.P.tech[p] || g.techReady(p))) close = true; } if (close) { row(t, 1); nn++; } }
        y += 4; heading(x, y + 2, "KNOWN"); y += 14; float cx = x;
        for (int t = 0; t < N_TECH; t++) if (g.P.tech[t]) { float w = (float)ui.textW(TECHS[t].name) + 8; if (cx + w > xr) { cx = x; y += 11; } ui.text(cx, y, TECHS[t].name, cmul(COL_BLUE, 0.6f)); if (ui.hover(cx, y - 1, w, 10)) ui.setTip(TECHS[t].desc); cx += w; }
        y += 14; endScroll(top, y);
    }

    // ================================================================ WORLD
    void drawEarth(float ccx, float ccy, float rad) {
        // shells: crust (claims 0-5), upper mantle (6), lower mantle (7), outer core (8), inner core (9); the dug share of each shell is cut away as a wedge
        static const float RO[5] = { 1.0f, 0.9f, 0.76f, 0.55f, 0.2f }; static const u32 SC[5] = { 0x6a5038, 0xc8602c, 0xa83c24, 0xf0a030, 0xfff0a0 };
        double frac[5] = { 0, 0, 0, 0, 0 }, mass[5] = { 0, 0, 0, 0, 0 };
        for (int s = 0; s < N_SITES; s++) { int k = s <= 5 ? 0 : s - 5; frac[k] += g.siteMined(s); mass[k] += g.siteMass(s); } for (int k = 0; k < 5; k++) frac[k] = mass[k] > 0 ? frac[k] / mass[k] : 0;
        int r0 = (int)rad; for (int yy = -r0; yy <= r0; yy++) {
            int run0 = 0; u32 runC = 0; bool inRun = false;
            for (int xx = -r0; xx <= r0 + 1; xx++) {
                u32 c = 0; float d = sqrtf((float)(xx * xx + yy * yy)) / rad;
                if (xx <= r0 && d <= 1) {
                    int k = 4; for (int j = 0; j < 4; j++) if (d > RO[j + 1]) { k = j; break; }
                    float ang = atan2f((float)xx, (float)-yy); if (ang < 0) ang += 2 * PI; float a01 = ang / (2 * PI);
                    float shade = 1 - 0.35f * smooth(0.6f, 1.0f, (xx + yy * 0.6f) / rad + 0.4f);
                    if (a01 < frac[k]) c = cmul(HEX(0x100c0a), 1); else {
                        u32 base = HEX(SC[k]); if (k == 0) { float n = hashf((int)(ang * 9), 0, 5) * 0.6f + hashf((int)(ang * 23), 1, 6) * 0.4f; if (d > 0.965f) base = n > 0.55f ? HEX(0x4a8a3a) : HEX(0x2c5a9a); }
                        float band = 0.9f + 0.1f * sinf(d * 60); c = cmul(base, shade * band);
                    }
                    if (d > 0.985f) c = cmix(c, HEX(0x9ad0ff), 0.35f);
                }
                if (inRun && c != runC) { if (CA(runC)) ui.rect(ccx + run0, ccy + yy, (float)(xx - run0), 1, runC); inRun = false; }
                if (!inRun && c) { inRun = true; run0 = xx; runC = c; }
            }
        }
        // claim markers on the surface
        for (int s = 0; s <= 4; s++) { float a = -1.2f + s * 0.45f; float px = ccx + sinf(a) * rad, py = ccy - cosf(a) * rad; u32 c = g.P.mine[s].owned ? COL_GOLD : HEX(0x6a6a6a); ui.rect(px - 1, py - 1, 3, 3, COL_INK); ui.rect(px, py, 1, 1, c); }
    }
    void tabWorld() {
        float top = (float)T + 2; char b[220]; float x = (float)L + 2, xr = (float)R - 6;
        float rad = tmin(((float)B - top) / 2 - 8, (R - L) * 0.2f); float ccx = x + rad + 4, ccy = top + 6 + rad;
        for (int k = 0; k < 40; k++) { float sx = x + hashf(k, 1, 9) * (rad * 2 + 8), sy = top + hashf(k, 2, 9) * (rad * 2 + 12); ui.rect(sx, sy, 1, 1, calpha(HEX(0xffffff), 60 + (int)(hashf(k, 3, 9) * 120))); }
        drawEarth(ccx, ccy, rad);
        double pct = g.P.lifeMined / earthMass() * 100; if (pct < 1e-3) snprintf(b, sizeof b, "%.3e%%", pct); else snprintf(b, sizeof b, "%.4f%%", pct); ui.textC(ccx, ccy + rad + 4, b, COL_TEXT);
        if (ui.hover(ccx - rad, ccy - rad, rad * 2, rad * 2)) ui.setTip("The Earth, cut open: crust, upper and lower mantle, outer and inner core. The dug-out share of each shell is the dark wedge.");
        float lx = ccx + rad + 12; float y = beginScroll(top); ui.clip((int)lx - 2, (int)top, R, B);
        for (int s = 0; s < N_SITES; s++) {
            const SiteDef& S = SITES[s]; const MineState& M = g.P.mine[s]; bool tech = g.has(S.tech); ui.panel(lx, y, xr - lx, 30, M.owned ? HEX(0x2a2119) : HEX(0x201914), s == g.P.cur ? COL_GOLD : COL_EDGE);
            ui.text(lx + 4, y + 4, S.name, M.owned ? COL_GOLD : tech ? COL_TEXT : COL_DIM);
            if (M.owned) { double p = g.siteMined(s) / g.siteMass(s); ui.bar(lx + 4, y + 15, 70, 5, p, HEX(0xb48a50)); snprintf(b, sizeof b, "%s / %s t", fmtN(g.siteMined(s)), fmtN(g.siteMass(s))); ui.text(lx + 78, y + 14, b, COL_DIM);
                if (ui.button(xr - 40, y + 4, 36, 13, s == g.P.cur ? "HERE" : "GO", s != g.P.cur, 0, "Look at this claim in the MINE tab.")) { g.P.cur = s; tab = TAB_MINE; } }
            else { ui.clip((int)lx, (int)top, (int)xr - 3, B); ui.text(lx + 4, y + 15, S.desc, COL_DIM); ui.clip((int)lx - 2, (int)top, R, B); std::string lab = tech ? std::string("BUY ") + fmtM(S.price) : std::string("needs ") + TECHS[S.tech].name; float bw = ui.btnW(lab.c_str(), 50);
                snprintf(b, sizeof b, "%s\n%s\n%d layers, %s t in all. Starts with %d faces.", S.name, S.desc, S.nl, fmtN(g.siteMass(s)), S.faces);
                if (ui.button(xr - bw - 4, y + 3, bw, 13, lab.c_str(), tech && g.afford(g.siteCost(s)), tech ? 1 : 0, b)) g.buySite(s); }
            if (ui.hover(lx, y, 100, 12)) { snprintf(b, sizeof b, "%s\n%s", S.name, S.desc); ui.setTip(b); }
            y += 33;
        }
        endScroll(top, y);
    }

    // ================================================================ LEDGER
    void tabLedger() {
        float top = (float)T + 2; char b[220]; float x = (float)L + 2, xr = (float)R - 6; float y = beginScroll(top);
        heading(x, y + 2, "LEDGER"); y += 14;
        auto line = [&](const char* k, const char* v) { ui.text(x, y, k, COL_DIM); ui.text(x + 120, y, v, COL_TEXT); y += 10; };
        line("Time played", fmtT(g.P.playTime)); snprintf(b, sizeof b, "%s t", fmtN(g.P.lifeMined)); line("Dug in all", b); line("Earned in all", fmtM(g.P.lifeCash)); line("Research in all", fmtN(g.P.lifeRP));
        snprintf(b, sizeof b, "%d", g.P.clicks); line("Shovelfuls by hand", b); snprintf(b, sizeof b, "%s t", fmtN(earthMass())); line("Mass of the Earth", b);
        if (g.P.repl > 0) { line("Replicators", fmtN(g.P.repl)); }
        y += 6; heading(x, y + 2, "MADE SO FAR"); y += 14; float cx = x; int col = 0; float cw = (xr - x) / 2;
        for (int i = 0; i < N_ITEMS; i++) if (g.P.made[i] > 0) { ui.swatch(cx, y + 1, HEX(ITEMS[i].col)); ui.text(cx + 7, y, ITEMS[i].name, COL_TEXT); ui.textR(cx + cw - 8, y, fmtN(g.P.made[i]), COL_DIM); col++; if (col % 2) cx += cw; else { cx = x; y += 10; } }
        if (col % 2) y += 10;
        y += 6; heading(x, y + 2, "OPTIONS"); y += 14;
        if (ui.button(x, y, 90, 14, g.P.sound ? "SOUND: ON" : "SOUND: OFF", true, g.P.sound ? 3 : 0)) g.P.sound ^= 1;
        if (ui.button(x + 94, y, 90, 14, g.P.music ? "MUSIC: ON" : "MUSIC: OFF", true, g.P.music ? 3 : 0)) g.P.music ^= 1;
        if (ui.button(x + 188, y, 70, 14, "SAVE NOW", true, 0, "The game also saves every 30 seconds and when you quit.")) { g.save(savePath); g.msg(0x8cdcff, "Saved."); }
        y += 18;
        if (ui.button(x, y, 150, 14, resetArm ? "CLICK AGAIN TO WIPE" : "START OVER", true, 4, "Wipe the save and start again with bare hands.")) { if (resetArm) { g.reset(); g.save(savePath); resetArm = 0; tab = 0; g.msg(0xffd870, "A fresh start. Pick up a handful of dirt."); } else resetArm = 1; }
        y += 20; heading(x, y + 2, "KEYS"); y += 14;
        const char* keys = "SPACE dig (hold to keep digging). 1-7 switch tabs. Mouse wheel scrolls lists. Shift-click buys or hires 10, Ctrl-click 100. Left/Right switch claim in the MINE tab. F11 fullscreen. The game keeps running while it is closed, for up to 12 hours.";
        y += ui.wrap(x, y, xr - x, keys, COL_DIM);
        endScroll(top, y);
    }

    // ================================================================ the frame
    void particles(float dt) {
        for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; }
            if (p.kind == 0) { p.vy += 160 * dt; p.x += p.vx * dt; p.y += p.vy * dt; ui.rect(floorf(p.x), floorf(p.y), 2, 2, p.col); }
            else { p.y += p.vy * dt; int a = (int)(255 * tmin(1.0f, p.life / p.max * 2)); ui.text(floorf(p.x), floorf(p.y), p.txt, calpha(p.col, a)); }
            i++; }
    }
    void frame(float dt) {
        time += dt; if (digCool > 0) digCool -= dt; int W = ui.W, H = ui.H; L = 82; R = W - 160; T = 24; B = H - 34;
        ui.rect(0, 0, (float)W, (float)H, COL_BG);
        drawTop(); drawNav(); drawStock();
        ui.panel((float)L - 2, (float)T, (float)(R - L) + 4, (float)(B - T) + 1, HEX(0x1e1813));
        switch (tab) { case TAB_MINE: tabMine(); break; case TAB_WORKS: tabWorks(); break; case TAB_MARKET: tabMarket(); break; case TAB_CREW: tabCrew(); break; case TAB_TECH: tabTech(); break; case TAB_WORLD: tabWorld(); break; default: tabLedger(); break; }
        if (tab != TAB_LEDGER) resetArm = 0;
        drawLog(); particles(dt);
        if (holdSpace && digCool <= 0 && tab == TAB_MINE) doDig(lastFloorX, lastFloorY);
        else if (holdSpace && digCool <= 0) { if (g.clickDig() > 0) { sfx(S_DIG, 0.35f, rnd(0.9f, 1.1f)); digCool = 0.25f; } }
        if (g.P.won) { float w = 260, h = 46, x = (W - w) / 2, y = 60; ui.rect(x + 3, y + 3, w, h, calpha(COL_INK, 180)); ui.panel(x, y, w, h, HEX(0x2a2119), COL_GOLD); ui.textC(x + w / 2, y + 8, "YOU MINED IT ALL", COL_GOLD, 2, 2); char b[96]; snprintf(b, sizeof b, "The whole planet, in %s.", fmtT(g.P.wonTime)); ui.textC(x + w / 2, y + 30, b, COL_TEXT); }
        ui.drawTip();
    }
};
