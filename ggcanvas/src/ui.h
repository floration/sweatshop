// ui.h - the bench around the canvas. Immediate mode: every frame draws the whole interface and reports what was clicked.
#pragma once
#include "app.h"
#include "font.h"

struct Rect { float x, y, w, h; bool has(v2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; } };
static u32 rgba(int r, int g, int b, int a = 255) { return (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)a << 24; }
static u32 fade(u32 c, float k) { return (c & 0xffffff) | (u32)((c >> 24) * k) << 24; }
// Neutral greys on purpose: a coloured interface would skew how the paint looks. Linseed yellow marks what is chosen.
static const u32 C_PANEL = rgba(58, 57, 55), C_WELL = rgba(40, 39, 38), C_BTN = rgba(76, 74, 71), C_HOT = rgba(96, 93, 88), C_TEXT = rgba(236, 231, 220), C_DIM = rgba(172, 166, 154), C_PICK = rgba(226, 178, 74), C_INK = rgba(30, 27, 22), C_LINE = rgba(88, 86, 82);

struct UI {
    App& a; Font font; std::vector<UiV> v; float s = 1, user = 1, built = 0; int W = 1600, H = 900;
    v2 m = {}; bool down = false, click = false, right = false, shift = false; int act = 0, hot = 0, id = 0; const char* tip = 0; bool help = false, fresh = false; std::string msg; double msgT = -9; float zoom = 0; v2 pan = {}; int newSup = 0, newShape = 0; bool overPanel = false;
    bool wantSave = false, wantOpen = false;
    // Resolution: cell is the place of the slider in the list of cell sizes. wantGrid counts the frames until the change is made.
    float cell = -1; bool cellMoved = false; int wantGrid = 0; bool gridKeep = false; float gridZ = 2;
    UI(App& x) : a(x) {}
    static int cellNow() { int k = 0; for (int i = 1; i < NCELLMM; i++) if (fabsf(logf(CELLMM[i] * g_Z * 5)) < fabsf(logf(CELLMM[k] * g_Z * 5))) k = i; return k; }
    float cellZ() { return .2f / CELLMM[clampv((int)(cell + .5f), 0, NCELLMM - 1)]; }
    void askNew() { fresh = true; newSup = a.support; newShape = a.shapeId; cell = (float)cellNow(); cellMoved = false; }
    void askGrid(bool keep) { gridZ = cellZ(); gridKeep = keep; wantGrid = 3; fresh = false; say("Changing to %.3g mm cells...", .2f / gridZ); }
    void changeGrid() {
        if (!gridKeep) { a.support = newSup; a.shapeId = newShape; } bool ok = a.setGrid(gridZ, a.vk.blockFor(gridZ), gridKeep); fit(); cell = (float)cellNow();
        if (ok) say(gridKeep ? "The painting is now on %.3g mm cells" : "New canvas, %.3g mm cells", .2f / g_Z); else say(gridKeep ? "Not enough graphics memory. It stays at %.3g mm." : "Low on graphics memory, so the sheet is smaller. %.3g mm cells", .2f / g_Z);
    }

    void scale() { float k = clampv(tmin(W / 1600.0f, H / 900.0f) * user, .7f, 3.0f); s = k; if (fabsf(k - built) > .01f) { built = k; font.build(10.4f * k, 12.5f * k, 21 * k); a.vk.setFont(font.bits, font.W, font.H); } }
    void quad(v2 p0, v2 p1, v2 p2, v2 p3, v2 u0, v2 u1, v2 u2, v2 u3, u32 c, float b0, float b1, float b2, float b3) { v2 p[4] = { p0, p1, p2, p3 }, u[4] = { u0, u1, u2, u3 }; for (int i : { 0, 1, 2, 0, 2, 3 }) v.push_back({ p[i].x, p[i].y, u[i].x, u[i].y, c, { b0, b1, b2, b3 } }); }
    void box(Rect r, u32 c, float rad = 0, float line = 0) { float hw = r.w / 2, hh = r.h / 2, e = 1; v2 o = { r.x + hw, r.y + hh }; quad(o + v2{ -hw - e, -hh - e }, o + v2{ hw + e, -hh - e }, o + v2{ hw + e, hh + e }, o + v2{ -hw - e, hh + e }, { -hw - e, -hh - e }, { hw + e, -hh - e }, { hw + e, hh + e }, { -hw - e, hh + e }, c, hw, hh, tmin(rad, tmin(hw, hh)), line); }
    void line(v2 p, v2 q, float w, u32 c) { v2 d = q - p; float L = len(d); if (L < .01f) return; d = d * (1 / L); v2 n = { -d.y, d.x }, o = (p + q) * .5f; float hw = L / 2 + w / 2, hh = w / 2, e = 1; auto P = [&](float x, float y) { return o + d * x + n * y; }; quad(P(-hw - e, -hh - e), P(hw + e, -hh - e), P(hw + e, hh + e), P(-hw - e, hh + e), { -hw - e, -hh - e }, { hw + e, -hh - e }, { hw + e, hh + e }, { -hw - e, hh + e }, c, hw, hh, hh, 0); }
    // y is the baseline
    float text(float x, float y, const char* t, u32 c, int z = 0) { y = roundf(y); for (; *t; t++) { const Font::G& g = font.g[z][*t & 127]; if (g.w) { v2 p = { roundf(x + g.ox), y + roundf(g.oy) }; quad(p, p + v2{ g.w, 0 }, p + v2{ g.w, g.h }, p + v2{ 0, g.h }, { g.u0, g.v0 }, { g.u1, g.v0 }, { g.u1, g.v1 }, { g.u0, g.v1 }, c, -1, 0, 0, 0); } x += g.adv; } return x; }
    void textC(Rect r, const char* t, u32 c, int z = 0) { text(r.x + (r.w - font.width(z, t)) / 2, r.y + r.h / 2 + font.px[z] * .48f, t, c, z); }
    bool hit(Rect r, int i) { bool h = r.has(m) && (act == 0 || act == i); if (h) hot = i; if (h && click) act = i; return h && click; }
    bool button(Rect r, const char* t, bool on = false, const char* tp = 0) { int i = ++id; bool k = hit(r, i); if (hot == i && tp) tip = tp; box(r, on ? C_PICK : hot == i ? C_HOT : C_BTN, 4 * s); textC(r, t, on ? C_INK : C_TEXT); return k; }
    bool slider(Rect r, const char* t, const char* val, float& x, float lo, float hi, float curve = 1, const char* tp = 0) {
        int i = ++id; hit(r, i); if (hot == i && tp) tip = tp; bool ch = false; float y = r.y + r.h - 8 * s, x0 = r.x + 6 * s, w = r.w - 12 * s; if (act == i && down) { float f = clampv((m.x - x0) / w, 0.0f, 1.0f); float n = lo + (hi - lo) * powf(f, curve); ch = n != x; x = n; } float f = powf(clampv((x - lo) / (hi - lo), 0.0f, 1.0f), 1 / curve);
        text(r.x, r.y + 12 * s, t, C_DIM); text(r.x + r.w - font.width(0, val), r.y + 12 * s, val, C_TEXT); box({ r.x, y - 2 * s, r.w, 4 * s }, C_WELL, 2 * s); box({ r.x, y - 2 * s, x0 - r.x + w * f, 4 * s }, C_DIM, 2 * s); float R = (hot == i || act == i ? 7 : 6) * s; box({ x0 + w * f - R, y - R, 2 * R, 2 * R }, act == i ? C_PICK : C_TEXT, R); return ch;
    }
    void check(Rect r, const char* t, bool& on, const char* tp = 0) { int i = ++id; if (hit(r, i)) on = !on; if (hot == i && tp) tip = tp; float b = 14 * s; Rect q = { r.x, r.y + (r.h - b) / 2, b, b }; box(q, on ? C_PICK : C_WELL, 3 * s); if (on) { line({ q.x + 3 * s, q.y + 7.5f * s }, { q.x + 6 * s, q.y + 10.5f * s }, 2 * s, C_INK); line({ q.x + 6 * s, q.y + 10.5f * s }, { q.x + 11 * s, q.y + 3.5f * s }, 2 * s, C_INK); } text(r.x + b + 7 * s, r.y + r.h / 2 + font.px[0] * .48f, t, hot == i ? C_TEXT : C_DIM); }
    void say(const char* f, ...) { char b[300]; va_list l; va_start(l, f); vsnprintf(b, sizeof b, f, l); va_end(l); msg = b; msgT = a.t; }

    Rect center() { return { 226 * s, 0, W - (226 + 356) * s, H - 96 * s }; }
    void fit() { Rect c = center(); float w = (float)SHAPEW[a.shapeId], h = (float)SHAPEH[a.shapeId]; zoom = tmin((c.w - 44 * s) / w, (c.h - 44 * s) / h); pan = { c.x + (c.w - w * zoom) / 2, c.y + (c.h - h * zoom) / 2 }; }
    Rect palRect() { float w = 330 * s; return { W - 343 * s, 252 * s, w, w * PALH / PALW }; }
    // Screen point to painting cell
    int pick(v2 p, v2& c) { if (palRect().has(p)) { c = toCellLocked(p, 1); return 1; } if (overPanel) return -1; c = toCellLocked(p, 0); const float M = SHAPEH[a.shapeId] / 11.5f; return c.x > -M && c.y > -M && c.x < SHAPEW[a.shapeId] + M && c.y < SHAPEH[a.shapeId] + M ? 0 : -1; }
    // While a stroke is running it stays on the surface it started on, even past the edge
    v2 toCellLocked(v2 p, int region) { Rect r = palRect(); if (region == 1) return { PALX + (p.x - r.x) * PALW / r.w, (p.y - r.y) * PALW / r.w }; return { (p.x - pan.x) / zoom, (p.y - pan.y) / zoom }; }
    void zoomAt(v2 p, float k) { float z = clampv(zoom * k, .2f, 20.0f * tmax(1.0f, g_Z / 2)); pan = p - (p - pan) * (z / zoom); zoom = z; }

    void icon(int t, Rect r, u32 c) {
        float x = r.x + 13 * s, y = r.y + r.h / 2, k = s;
        switch (t) {
        case T_ROUND: box({ x - 4 * k, y - 4 * k, 8 * k, 8 * k }, c, 4 * k); break; case T_FLAT: box({ x - 8 * k, y - 3 * k, 16 * k, 6 * k }, c, 1); break; case T_FILBERT: box({ x - 8 * k, y - 4 * k, 16 * k, 8 * k }, c, 4 * k); break;
        case T_FAN: for (int i = -3; i <= 3; i++) line({ x, y + 6 * k }, { x + i * 2.7f * k, y - (6 - abs(i) * .8f) * k }, 1.3f * k, c); break; case T_RIGGER: box({ x - 1.5f * k, y - 1.5f * k, 3 * k, 3 * k }, c, 2 * k); break; case T_MOP: box({ x - 8 * k, y - 8 * k, 16 * k, 16 * k }, c, 8 * k); break;
        case T_KNIFE: line({ x - 8 * k, y + 5 * k }, { x + 7 * k, y - 5 * k }, 4 * k, c); break; case T_SPONGE: for (int i = 0; i < 6; i++) { float q = i * 1.05f; box({ x + cosf(q) * 5 * k - 2.5f * k, y + sinf(q) * 5 * k - 2.5f * k, 5 * k, 5 * k }, c, 2.5f * k); } break; case T_RAG: box({ x - 7 * k, y - 6 * k, 14 * k, 12 * k }, c, 2 * k, 1.6f * k); line({ x - 4 * k, y + 2 * k }, { x + 4 * k, y - 2 * k }, 1.4f * k, c); break;
        case T_SPRAY: for (int i = 0; i < 7; i++) box({ x + (i * 5 % 13 - 7) * k, y + (i * 7 % 13 - 7) * k, 2.4f * k, 2.4f * k }, c, 1.2f * k); break; case T_DRYER: for (int i = -1; i <= 1; i++) line({ x - 7 * k, y + i * 5 * k }, { x + (7 - abs(i) * 3) * k, y + i * 5 * k }, 1.6f * k, c); break; case T_TUBE: box({ x - 4 * k, y - 8 * k, 8 * k, 11 * k }, c, 2 * k); box({ x - 2 * k, y + 4 * k, 4 * k, 4 * k }, c, 1); break; }
    }
    void left() {
        Rect p = { 0, 0, 226 * s, (float)H }; box(p, C_PANEL); float x = 12 * s, w = 202 * s, y = 32 * s; text(x, y, "ggcanvas", C_TEXT, 2); y += 24 * s; text(x, y, "Paint", C_DIM, 1); y += 8 * s; float hw = (w - 6 * s) / 2, bh = 26 * s;
        for (int i = 0; i < NTYPE; i++) { Rect r = { x + (i & 1) * (hw + 6 * s), y + (i / 2) * (bh + 5 * s), hw, bh }; if (button(r, TYPE[i].name, a.type == i, TYPE[i].note)) a.setType(i); } y += 3 * (bh + 5 * s) + 15 * s; text(x, y, "Tool", C_DIM, 1); y += 8 * s;
        for (int i = 0; i < NTOOL; i++) { Rect r = { x, y + i * 24.5f * s, w, 23 * s }; int k = ++id; bool on = a.tool == i; if (hit(r, k)) a.setTool(i); if (hot == k) tip = TOOL[i].note; if (on || hot == k) box(r, on ? C_PICK : C_BTN, 4 * s); icon(i, r, on ? C_INK : C_DIM); text(r.x + 30 * s, r.y + r.h / 2 + font.px[0] * .48f, TOOL[i].name, on ? C_INK : C_TEXT); char b[24]; snprintf(b, 24, a.size[i] < 2.95f && a.size[i] != floorf(a.size[i]) ? "%.1f mm" : "%.0f mm", a.size[i]); text(r.x + r.w - font.width(0, b) - 6 * s, r.y + r.h / 2 + font.px[0] * .48f, b, on ? C_INK : C_DIM); }
        y += NTOOL * 24.5f * s + 10 * s; char b[64]; float sh = 36 * s; const PaintType& T = TYPE[a.type]; snprintf(b, 64, a.size[a.tool] < 2.95f && a.size[a.tool] != floorf(a.size[a.tool]) ? "%.1f mm" : "%.0f mm", a.size[a.tool]); slider({ x, y, w, sh - 6 * s }, "Size", b, a.size[a.tool], App::mmMin(), App::mmMax(), 1.7f, "Real width in millimeters. [ and ] keys."); y += sh;
        snprintf(b, 64, "%.0f%%", a.press * 100); slider({ x, y, w, sh - 6 * s }, "Pressure", b, a.press, .03f, 1, 1, "How hard the mouse presses. A pen uses its own pressure."); y += sh; bool re = false;
        snprintf(b, 64, "%.0f%%", a.load * 100); re |= slider({ x, y, w, sh - 6 * s }, "Paint on brush", b, a.load, .05f, 1.6f, 1, "A loaded brush lays thick paint, a starved one skips over the weave."); y += sh;
        snprintf(b, 64, "%.0f%%", a.thin * 100); re |= slider({ x, y, w, sh - 6 * s }, T.thinner, b, a.thin, 0, .97f, .6f, "Share of thinner by volume. Thin paint runs, levels, and shows what is under it."); y += sh;
        snprintf(b, 64, "%.0f%%", a.med * 100); re |= slider({ x, y, w, sh - 6 * s }, T.mediumName, b, a.med, 0, 3, 1.6f, a.type == OIL ? "Extra oil: glassy, transparent, slow. Keep later layers at least this fat, or they crack." : "Extra binder: glossier and more transparent."); y += sh; if (re && a.tool < T_RAG) dipLater = true;
        check({ x, y, w, 20 * s }, "Dip again for every stroke", a.redip, "Tops the brush up. It does not clean it."); y += 22 * s; check({ x, y, w, 20 * s }, "Flat tools turn with stroke", a.follow, "Off: hold the angle, for calligraphy edges."); y += 22 * s; check({ x, y, w, 20 * s }, "Show wetness", a.dampView, "Blue is water or solvent, orange is open oil or binder."); y += 22 * s; check({ x, y, w, 20 * s }, "Show the brush", showBrush, "Off: only an outline, when the brush is in the way. B key.");
        // Resolution. Let go of the slider and the painting moves to the new grid, or, if the sheet would shrink, a new canvas is offered.
        y += 32 * s; if (cell < 0 || (!cellMoved && !wantGrid && !fresh)) cell = (float)cellNow(); snprintf(b, 64, "%.3g mm", .2f / cellZ()); if (slider({ x, y, w, sh - 6 * s }, "Resolution", b, cell, 0, NCELLMM - 1, 1, "Size of one cell of the simulation. Finer shows more and costs more. Very fine ones get a smaller sheet.")) cellMoved = true;
        if (wantGrid) cellMoved = false; if (cellMoved && !down && !fresh) { cellMoved = false; cell = floorf(cell + .5f); if ((int)cell != cellNow()) { if (a.sameSheet(cellZ())) askGrid(true); else { float c = cell; askNew(); cell = c; } } }
    }
    bool showBrush = true;
    bool dipLater = false; int lastTube = 10; double skipShown = 0;
    void rightPanel() {
        // the panel is drawn around the palette, which is part of the live picture underneath
        float px = W - 356 * s; { Rect q = palRect(); box({ px, 0, 356 * s, q.y }, C_PANEL); box({ px, q.y + q.h, 356 * s, H - q.y - q.h }, C_PANEL); box({ px, q.y, q.x - px, q.h }, C_PANEL); box({ q.x + q.w, q.y, W - q.x - q.w, q.h }, C_PANEL); } float x = px + 13 * s, y = 12 * s, cw = 330 * s / 8, th = 46 * s; int over = -1;
        for (int i = 0; i < 16; i++) {
            Rect r = { x + (i & 7) * cw, y + (i >> 3) * (th + 6 * s), cw - 5 * s, th }; int k = ++id; bool c = hit(r, k); if (hot == k) over = i; if (c) { if (shift) a.parts[i] += 1; else { memset(a.parts, 0, sizeof a.parts); a.parts[i] = 1; } lastTube = i; a.reload(!shift); } if (r.has(m) && right && act == 0) { a.parts[i] += 1; lastTube = i; a.reload(false); }
            // the swatch: masstone above, a thin film over white below, like a paint maker's chart
            float um[16] = {}; um[i] = 45 * PIG[i].fill; u32 mass = packRGB(paintColor(um, 1.48f, .9f)); um[i] = 2.6f * PIG[i].fill; u32 und = packRGB(paintColor(um, 1.48f, .92f)); box(r, a.parts[i] > 0 ? C_PICK : hot == k ? C_TEXT : C_WELL, 5 * s); float e = 2 * s; box({ r.x + e, r.y + e, r.w - 2 * e, r.h * .66f }, mass, 3 * s); box({ r.x + e, r.y + r.h * .62f, r.w - 2 * e, r.h * .38f - e }, und, 3 * s);
            if (a.parts[i] > 1) { char b[8]; snprintf(b, 8, "%.0f", a.parts[i]); textC({ r.x, r.y, r.w, r.h * .66f }, b, i < 5 ? C_INK : C_TEXT); }
        }
        y += 2 * (th + 6 * s) + 14 * s; int sh = over >= 0 ? over : lastTube; char b[128]; text(x, y, PIG[sh].name, C_TEXT, 1); snprintf(b, 128, "%s  %s", PIG[sh].code, PIG[sh].n < 1.72f ? "transparent" : PIG[sh].n < 2.1f ? "semi-opaque" : PIG[sh].s < 1.0f ? "semi-opaque" : "opaque"); text(x + 330 * s - font.width(0, b), y, b, C_DIM); if (over >= 0) tip = "Click: clean brush, this paint. Right-click or Shift: add a part to the mix.";
        y += 12 * s; // what is really on the hairs
        float tot = 0, um[16], ps = 0; for (int i = 0; i < 21; i++) tot += a.brushSum[i]; for (int i = 0; i < 16; i++) ps += a.brushSum[i]; const Tool& T = TOOL[a.tool]; float area = 3.14159f * a.radius() * a.radius() * (a.tool == T_FILBERT ? .36f * .9f : T.aspect < 1 ? T.aspect * 1.27f : 1) * (T.aspect < 1 && a.tool != T_KNIFE ? 1.6f : a.tool <= T_MOP ? 1.25f : 1), fill = a.tool < T_RAG ? clampv(tot / (area * (T.tip + T.belly) * 1.0f), 0.0f, 1.6f) / 1.6f : 0;
        for (int i = 0; i < 16; i++) um[i] = tot > 0 ? a.brushSum[i] / tot * 130 : 0; box({ x, y, 58 * s, 46 * s }, C_WELL, 5 * s); if (tot > 1 && ps > 0) box({ x + 3 * s, y + 3 * s, 52 * s, 40 * s }, packRGB(paintColor(um, 1.45f, .9f)), 3 * s);
        text(x + 68 * s, y + 12 * s, a.tool < T_RAG ? "On the brush now" : "No paint on this tool", C_DIM); box({ x + 68 * s, y + 19 * s, 110 * s, 6 * s }, C_WELL, 3 * s); if (fill > .01f) box({ x + 68 * s, y + 19 * s, 110 * s * fill, 6 * s }, C_TEXT, 3 * s);
        int np = 0; for (float q : a.parts) if (q > 0) np++; snprintf(b, 128, np > 1 ? "Dips in a mix of %d" : "Dips in 1 color", np); text(x + 68 * s, y + 42 * s, b, C_DIM); if (button({ x + 192 * s, y, 138 * s, 21 * s }, "Dip  (R)", false, "Fill the brush up from the tubes you picked.")) a.reload(false); if (button({ x + 192 * s, y + 25 * s, 66 * s, 21 * s }, "Water", false, "Rinse in water. Cleans anything except oil.")) a.wash(false); if (button({ x + 264 * s, y + 25 * s, 66 * s, 21 * s }, "Turps", false, "Rinse in turpentine. Cleans oil, not much else.")) a.wash(true);
        y += 68 * s; text(x, y, "Palette", C_DIM, 1); if (button({ x + 206 * s, y - 14 * s, 124 * s, 20 * s }, "Scrape clean", false, "Clears the glass.")) { Op o = {}; o.k = Op::INIT; o.s.region = 1; a.ops.push_back(o); }
        Rect r = palRect(); box({ r.x - 1, r.y - 1, r.w + 2, r.h + 2 }, C_LINE, 0, 2);
        y = r.y + r.h + 14 * s; const Support& S = SUPPORT[a.support]; box({ x, y, 330 * s, 1 }, C_LINE); y += 22 * s; text(x, y, S.name, C_TEXT, 1); y += 20 * s; wrap(x, y, 330 * s, S.note, C_DIM); y += 40 * s;
        wrap(x, y, 330 * s, tip ? tip : a.redip ? "Mix right on the glass: it is the same simulation as the canvas." : "The brush runs dry. Press R to dip it again.", tip ? C_TEXT : C_DIM);
    }
    float wrap(float x, float y, float w, const char* t, u32 c) { std::string l, wd; for (;; t++) { if (*t == ' ' || !*t) { if (font.width(0, (l + wd).c_str()) > w && !l.empty()) { text(x, y, l.c_str(), c); y += 17 * s; l.clear(); } l += wd + " "; wd.clear(); if (!*t) break; } else wd += *t; } text(x, y, l.c_str(), c); return y + 17 * s; }
    void bottom() {
        float x0 = 226 * s, w = W - (226 + 356) * s, y0 = H - 96 * s; box({ x0, y0, w, 96 * s }, C_PANEL); box({ x0, y0, w, 1 }, C_LINE); float x = x0 + 14 * s, y = y0 + 10 * s, bh = 26 * s; char b[96]; int d = (int)(a.studio / 86400), sec = (int)fmod(a.studio, 86400.0); snprintf(b, 96, "Day %d  %02d:%02d:%02d", d + 1, sec / 3600, sec / 60 % 60, sec % 60); text(x, y + 18 * s, b, C_TEXT, 1); x += 152 * s;
        static const struct { const char* n; double k; } SPD[4] = { { "1x", 1 }, { "10x", 10 }, { "60x", 60 }, { "1 h/s", 3600 } }; for (auto& q : SPD) { if (button({ x, y, 46 * s, bh }, q.n, a.timeScale == q.k, "How fast the studio clock runs. At 1x a wash dries in about ten minutes and oil in days.")) a.timeScale = q.k; x += 50 * s; } x += 12 * s; text(x, y + 18 * s, "Wait", C_DIM); x += 38 * s;
        static const struct { const char* n; double k; } SK[3] = { { "10 min", 600 }, { "1 day", 86400 }, { "1 week", 604800 } }; for (auto& q : SK) { if (button({ x, y, 62 * s, bh }, q.n, false, "Leave it alone and come back later.")) a.skip += q.k; x += 66 * s; }
        float rx = x0 + w - 14 * s; const char* BT[6] = { "Help", "Save", "Open", "Redo", "Undo", "New" }; const char* TP[6] = { "Every control on one page (F1).", "Saves the painting, still wet, plus a PNG (Ctrl+S).", "Open a saved painting (Ctrl+O).", "Ctrl+Y", "Ctrl+Z. Not very physical, but kind.", "Stretch a new canvas (Ctrl+N)." };
        y += 40 * s; float bw = 50 * s; for (int i = 0; i < 6; i++) { rx -= bw; if (button({ rx, y, bw - 4 * s, bh }, BT[i], false, TP[i])) { if (i == 0) help = true; if (i == 1) wantSave = true; if (i == 2) wantOpen = true; if (i == 3) a.queue(Op::REDO); if (i == 4) a.queue(Op::UNDO); if (i == 5) askNew(); } }
        x = x0 + 14 * s; float sw = (rx - x - 128 * s - 4 * 12 * s) / 3; snprintf(b, 96, a.tilt < 1 ? "flat" : "%.0f deg", a.tilt); if (slider({ x, y - 4 * s, sw, 34 * s }, "Easel", b, a.tilt, 0, 90, 1, "Tip the canvas up and thin paint runs down it.")) a.wakeAll(); x += sw + 12 * s;
        snprintf(b, 96, "%.0f deg", a.lightHt); slider({ x, y - 4 * s, sw, 34 * s }, "Lamp height", b, a.lightHt, 8, 85, 1, "Low, raking light shows every ridge."); x += sw + 12 * s; snprintf(b, 96, "%.0f deg", a.lightAng); slider({ x, y - 4 * s, sw, 34 * s }, "Lamp side", b, a.lightAng, 0, 360, 1, "Where the light comes from."); x += sw + 12 * s;
        if (button({ x, y, 124 * s, bh }, LAMP[a.lamp], false, "Change the lamp. Colors that match in one light may not in another.")) { a.lamp = (a.lamp + 1) % 4; setLamp(a.lamp); a.relight(); }
    }
    static u32 lerpC(u32 p, u32 q, float t) { u32 o = 0; for (int i = 0; i < 32; i += 8) o |= (u32)(((p >> i) & 255) * (1 - t) + ((q >> i) & 255) * t + .5f) << i; return o; }
    void solid(v2 p0, v2 p1, v2 p2, v2 p3, u32 c) { v2 z = {}; quad(p0, p1, p2, p3, z, z, z, z, c, 999, 999, 0, 0); }
    // a round thing seen from the side, drawn as strips from its shadow edge to its lit edge
    void tube(v2 p, v2 q, float w0, float w1, u32 dark, u32 mid, u32 light) { v2 d = q - p; float l = len(d); if (l < .1f) return; d = d * (1 / l); v2 n = { d.y, -d.x }; if (n.x > 0) n = n * -1.0f; const int N = 9; for (int i = 0; i < N; i++) { float t0 = i * 2.0f / N - 1, t1 = (i + 1) * 2.0f / N - 1, t = (t0 + t1) * .5f, b = clampv(.55f - .62f * fabsf(t - .38f) + .25f * t, 0.0f, 1.0f); u32 c = b < .5f ? lerpC(dark, mid, b * 2) : lerpC(mid, light, b * 2 - 1); solid(p + n * (w0 * t0), p + n * (w0 * t1), q + n * (w1 * t1), q + n * (w1 * t0), c); } }
    u32 onBrush(bool& any) { float tot = 0, ps = 0, um[16]; for (int i = 0; i < 21; i++) { tot += a.brushSum[i]; if (i < 16) ps += a.brushSum[i]; } any = tot > 1 && ps > 0; for (int i = 0; i < 16; i++) um[i] = tot > 0 ? a.brushSum[i] / tot * 130 : 0; return packRGB(paintColor(um, 1.45f, .9f)); }
    // The brush itself: the same hairs that are painting, drawn from ferrule to tip.
    void brushView(v2 at, float k) {
        Hairs& H = a.hairs; float R = a.radius(); H.make(a.tool, R); const HairKind& K = HAIR[a.tool]; bool on = a.st.on; float dry = a.dryness(); if (!on) { H.at = {}; H.P = 0; H.pose = Pose(); H.aim(a.angle); H.lag = {}; }
        const v2 up = { .40f, -.9165f }, n = { .9165f, .40f }; bool flat = TOOL[a.tool].aspect < 1; float L = H.len_ * k, high = L * (on ? .80f - .30f * H.P : .92f); v2 F = at + H.lag * k + up * high; bool any; u32 paint = onBrush(any);
        static const u32 HC[6] = { rgba(126, 68, 34), rgba(226, 206, 164), rgba(208, 178, 124), rgba(214, 190, 146), rgba(110, 58, 32), rgba(92, 78, 70) }; u32 hc = HC[a.tool]; float ca = cosf(a.angle), sa = sinf(a.angle), hw = tmax((flat ? tmax(fabsf(ca * n.x + sa * n.y), .26f) : 1.0f) * R * K.ferr * k, 2.2f * s);
        // soft shadow on the canvas, away from the lamp
        v2 sh = v2{ -a.G.light[0], -a.G.light[1] } * (high * .55f); for (int i = 10; i > 0; i--) line(at + H.lag * (k * .5f) + sh * .2f, F + sh, hw * (.5f + i * .22f), rgba(0, 0, 0, 7)); int N = (int)H.h.size(), sk = tmax(1, N / 340); float w = clampv((flat ? 1.7f : 2.6f) * hw / sqrtf((float)N / sk), 1.1f, 3.2f * s);
        for (int i = 0; i < N; i += sk) {
            const Hairs::H& q = H.h[i]; v2 r = H.rest(q, dry), t = on && q.on ? q.T : r; if (!on) t = t * (a.tool == T_FAN || flat ? 1.0f : .8f); v2 tip = on ? at + (t - H.at) * k : at + t * k; if (!on || !q.on) tip = tip + up * (L * (.04f + q.thr * .35f));
            v2 u = flat ? v2{ (ca * q.u.x - sa * q.u.y), (sa * q.u.x + ca * q.u.y) } : q.u; float across = (u.x * n.x + u.y * n.y) * (flat ? R * K.ferr * k : hw); across = clampv(across, -hw, hw); v2 root = F + n * across, mid = root + up * (-high * .52f); if (a.tool == T_ROUND || a.tool == T_MOP) mid = mid + n * (across * .45f);
            float tone = clampv(.75f + .30f * (across / hw) + .25f * (q.r1 - .5f), .35f, 1.15f); auto lit = [&](u32 c) { return rgba((int)tmin(255.0f, (c & 255) * tone), (int)tmin(255.0f, (c >> 8 & 255) * tone), (int)tmin(255.0f, (c >> 16 & 255) * tone)); };
            v2 prev = root; for (int j = 1; j <= 4; j++) { float g = j / 4.0f, e = 1 - g; v2 p = root * (e * e) + mid * (2 * e * g) + tip * (g * g); float soak = any ? clampv((g - .18f) * 2.6f * (1.15f - dry * .6f), 0.0f, 1.0f) : 0; line(prev, p, w * (1 - .45f * g), lit(lerpC(hc, paint, soak))); prev = p; }
        }
        // ferrule: tinned steel with two crimps; then a lacquered handle that swells and tapers
        float fl = tmax(hw * (flat ? 1.5f : 2.4f), 20 * s), hh = clampv(hw * (flat ? .55f : .92f), 2.0f * s, 13 * s); v2 F1 = F + up * fl; u32 S0 = rgba(74, 76, 80), S1 = rgba(164, 167, 172), S2 = rgba(246, 247, 249); tube(F - up * (1.5f * s), F1, hw * 1.05f, hh, S0, S1, S2);
        for (float g : { .60f, .74f }) { float cw = hw * 1.05f + (hh - hw * 1.05f) * g; v2 p = F + up * (fl * g); line(p - n * cw, p + n * cw, 1.6f * s, rgba(50, 52, 56, 170)); }
        float hl = 230 * s; v2 pr = F1; float pw = hh; for (int i = 1; i <= 12; i++) { float g = i / 12.0f, wd = hh * (g < .22f ? 1 + .35f * sinf(g / .22f * 1.5708f) : 1.35f - 1.0f * powf((g - .22f) / .78f, .8f)); v2 p = F1 + up * (hl * g); bool cap = i > 10; tube(pr, p, pw, wd, cap ? rgba(40, 34, 30) : rgba(92, 24, 20), cap ? rgba(70, 62, 56) : rgba(166, 48, 36), cap ? rgba(150, 140, 130) : rgba(240, 150, 128)); pr = p; pw = wd; }
    }
    void cursor() {
        if (act && !a.st.on) return; if (help || fresh) return; v2 c; if (showBrush && Hairs::has(a.tool)) { int g = a.st.on ? a.st.region : pick(m, c); if (g >= 0) brushView(m, g ? palRect().w / PALW : zoom); return; } int r = a.st.on ? a.st.region : pick(m, c); if (r < 0) return; float k = r ? palRect().w / PALW : zoom, R = a.radius() * k, asp = TOOL[a.tool].aspect, ca = cosf(a.angle), sa = sinf(a.angle); const int N = 40; v2 prev = {};
        for (int i = 0; i <= N; i++) { float q = i * 6.2831853f / N, x = cosf(q), y = sinf(q); if (asp < 1 && a.tool != T_FILBERT) { float mx = tmax(fabsf(x), fabsf(y)); x /= mx; y /= mx; } if (a.tool == T_FAN) { x *= R; y = y * R * asp - .3f * x * x / R; } else { x *= R; y *= R * asp; } v2 p = m + v2{ ca * x - sa * y, sa * x + ca * y }; if (i) { line(prev, p, 2.6f, rgba(0, 0, 0, 70)); line(prev, p, 1.1f, rgba(255, 255, 255, 190)); } prev = p; }
    }
    void helpPage() {
        box({ 0, 0, (float)W, (float)H }, rgba(20, 19, 18, 190)); Rect r = { W / 2 - 390 * s, H / 2 - 300 * s, 780 * s, 600 * s }; box(r, C_PANEL, 8 * s); float x = r.x + 28 * s, y = r.y + 42 * s; text(x, y, "How it works", C_TEXT, 2); y += 34 * s;
        static const char* L[][2] = { { "Left drag", "Paint, on the canvas or on the glass palette. Pen pressure works." }, { "Click a tube", "Clean brush, that paint. Right-click or Shift-click adds a part to the mix." }, { "R", "Dip again" }, { "1 to 6", "Paint type" }, { "Wheel", "Zoom. Shift + wheel: brush size. Ctrl + wheel: pressure" }, { "Middle drag, Space drag", "Move the view. F fits it again" }, { "[  ]", "Smaller, larger" }, { ",  .", "Turn a flat brush by hand (switch off turning with the stroke first)" }, { "W    B", "Show wetness. Show the brush or just its outline" }, { "Ctrl+Z  Ctrl+Y", "Undo, redo" }, { "Ctrl+S  Ctrl+O  Ctrl+N", "Save, open, new canvas" }, { "Ctrl + and Ctrl -", "Interface size" } };
        for (auto& l : L) { text(x, y, l[0], C_PICK); text(x + 210 * s, y, l[1], C_TEXT); y += 23 * s; } y += 14 * s; text(x, y, "Worth trying", C_TEXT, 1); y += 24 * s;
        static const char* K[] = { "Lay ultramarine watercolor on rough paper and wait 10 minutes: the grains sit in the pits.", "Drop clean water into a half-dry wash for a backrun.", "Tip the easel to 90 and load the mop with wet paint.", "Paint watercolor over dry oil and watch it bead.", "Put a lean oil layer over a very oily dry one, then wait a week. It cracks.", "Make gray from two different mixes and switch the lamp." }; for (const char* k : K) { box({ x + 2 * s, y - 6 * s, 4 * s, 4 * s }, C_PICK, 2 * s); text(x + 16 * s, y, k, C_TEXT); y += 21 * s; }
        if (button({ r.x + r.w - 128 * s, r.y + r.h - 46 * s, 100 * s, 28 * s }, "Paint", true)) help = false;
    }
    void newPage() {
        box({ 0, 0, (float)W, (float)H }, rgba(20, 19, 18, 190)); Rect r = { W / 2 - 330 * s, H / 2 - 241 * s, 660 * s, 482 * s }; box(r, C_PANEL, 8 * s); float x = r.x + 26 * s, y = r.y + 40 * s; text(x, y, "New canvas", C_TEXT, 2); y += 20 * s; float w = 608 * s;
        for (int i = 0; i < NSUPPORT; i++) { Rect q = { x, y + i * 33 * s, w, 30 * s }; int k = ++id; if (hit(q, k)) newSup = i; bool on = newSup == i; box(q, on ? C_PICK : hot == k ? C_HOT : C_BTN, 4 * s); float R3[3] = {}; for (int j = 0; j < 3; j++) for (int b = 0; b < 8; b++) R3[j] += g_W[j][b] * SUPPORT[i].R[b]; box({ q.x + 6 * s, q.y + 6 * s, 28 * s, 18 * s }, packRGB({ R3[0], R3[1], R3[2] }), 2 * s); float ty = q.y + q.h / 2 + font.px[0] * .48f; text(q.x + 44 * s, ty, SUPPORT[i].name, on ? C_INK : C_TEXT); text(q.x + 206 * s, ty, SUPPORT[i].note, on ? C_INK : C_DIM); }
        y += NSUPPORT * 33 * s + 10 * s; const float z = cellZ(); const int blk = a.vk.blockFor(z); { char b[160], q[24]; snprintf(q, 24, "%.3g mm", .2f / z); slider({ x, y, 300 * s, 32 * s }, "Resolution", q, cell, 0, NCELLMM - 1, 1);
            const bool less = blk / z < 61; float half = clampv((int)(32 * z + .5f) * 8, 64, 1024) / 2 / z, mm = half > 125 ? 49 : (half - 4) / 1.15f * .4f; snprintf(b, 160, "%.1f million cells, %.1f GB, brushes up to %.0f mm", 1e-6 * SHAPEW.cells(newShape, blk) * SHAPEH.cells(newShape, blk), (Renderer::paintMB(blk) + Renderer::undoMB(blk)) / 1024, mm); text(x + 322 * s, y + 12 * s, b, C_DIM); text(x + 322 * s, y + 30 * s, less ? "Smaller sheet, to fit your graphics card" : "Full size sheet", less ? C_PICK : C_DIM); }
        y += 48 * s; for (int i = 0; i < 3; i++) { char b[64]; snprintf(b, 64, "%s %.0f x %.0f mm", SHAPENAME[i], SHAPEW.units(i, z, blk) / 5, SHAPEH.units(i, z, blk) / 5); if (button({ x + i * 204 * s, y, 200 * s, 28 * s }, b, newShape == i)) newShape = i; }
        y += 46 * s; if (a.modified) text(x, y + 18 * s, "The current painting has not been saved.", C_PICK); if (button({ x + w - 226 * s, y, 96 * s, 28 * s }, "Cancel")) fresh = false; if (button({ x + w - 122 * s, y, 122 * s, 28 * s }, "Stretch it", true)) { if (clampv((int)(cell + .5f), 0, NCELLMM - 1) != cellNow()) askGrid(false); else { a.newCanvas(newSup, newShape); fresh = false; fit(); } }
    }
    void build() {
        scale(); v.clear(); id = 0; hot = 0; tip = 0; if (zoom <= 0) fit(); overPanel = m.x < 226 * s || m.x > W - 356 * s || m.y > H - 96 * s; if (!down) act = 0; bool modal = help || fresh, ck = click, rk = right; v2 mm = m; if (modal) { click = right = false; m = { -9999, -9999 }; } bool h0 = help, f0 = fresh;
        left(); bottom(); rightPanel(); cursor(); m = mm; click = ck; right = rk; if (h0) { hot = 0; helpPage(); } else if (f0) { hot = 0; newPage(); } if (dipLater && !down) { a.reload(true); dipLater = false; }
        if (a.t - msgT < 4 && !msg.empty()) { float w = font.width(1, msg.c_str()) + 32 * s, cx = (226 * s + W - 356 * s) / 2; box({ cx - w / 2, H - 140 * s, w, 32 * s }, C_PANEL, 6 * s); textC({ cx - w / 2, H - 140 * s, w, 32 * s }, msg.c_str(), C_TEXT, 1); }
        float cv[4] = { zoom, pan.x, pan.y, 0 }, pv[4]; Rect r = palRect(); pv[0] = r.w / PALW; pv[1] = r.x; pv[2] = r.y; pv[3] = 0; memcpy(a.G.cv, cv, 16); memcpy(a.G.pv, pv, 16); click = right = false;
    }
};
