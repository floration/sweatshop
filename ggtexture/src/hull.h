// hull.h - module layouts for the sci-fi theme: one symmetrical, machined design per texture, stacked from shapes at different
// heights, with only a few small decals. Coordinates are for a 1024 x 1024 module and scale to the texture.
#pragma once

enum Layout { LY_GRID, LY_CROSS, LY_TRUSS, LY_BANDS, LY_CORE, LY_COLUMNS, LY_SPINE, LY_CHANNEL, LY_RACK, LY_GRATING, LY_SIGN, LY_STRAPS, LY_LOCKERS, LY_EXPOSED, LY_CONSOLE, LY_INTERFACE, LY_FLOOR, LY_PLAIN, LY_CLEAN, LY_EMBLEM, LY_COUNT };
static const char* LAYOUT_NAME[LY_COUNT] = { "Plate grid", "Cross brace", "Truss", "Shoulder bands", "Core module", "Columns", "Spine", "Channel", "Rack", "Grating", "Sign", "Strapped hull", "Lockers", "Exposed pipes", "Console", "Interface", "Deck plates", "Almost clean", "Clean", "Emblem" };
// strips, pillars and lamps have designs of their own; Tex::var says which one
static const char* const TRIM_DESIGN[] = { "Plate grid", "Vent", "Hazard", "Cables", "Light tubes", "Pipes", "Clean rail", "Equipment", "Louvers" };
static const char* const PILLAR_DESIGN[] = { "Plate grid", "Light", "Slats", "Roll", "Pipes", "Lattice", "Clean", "Segments", "Equipment" };
static const char* const LAMP_DESIGN[] = { "Plate grid", "Three tubes", "Panel", "Dome", "One tube", "Cross", "Four squares", "Ring", "Behind bars" };
enum { NPIECE = 8, NFLOOR = 6, NPLAIN = 14 };
static int pieceOf(const Tex& t) { return t.role == 5 || (t.role != 6 && t.role != 7 && t.w >= t.h * 3) ? 1 : t.role == 6 || t.h >= t.w * 3 ? 2 : t.role == 7 ? 3 : 0; }
static const char* const* pieceDesigns(const Tex& t) { switch (pieceOf(t)) { case 1: return TRIM_DESIGN; case 2: return PILLAR_DESIGN; case 3: return LAMP_DESIGN; default: return nullptr; } }
enum { MX = 1, MY = 2, MB = 3 };

struct Hull {
    Tex& t; Rng& r; float sx = 1, sy = 1, s = 1; bool acid = false;   // acid: the one symbol a module gets has been placed
    Hull(Tex& t_, Rng& r_) : t(t_), r(r_) {}
    void unit(float w, float h) { sx = t.w / w; sy = t.h / h; s = std::min(sx, sy); }
    Elem put(Elem e, int mir) {
        bool turned = fabsf(wrapf(e.rot, 180) - 90) < 45; e.x *= sx; e.y *= sy; e.w *= turned ? sy : sx; e.h *= turned ? sx : sy; if (e.type == ET_SYMBOL || e.type == ET_TEXT) { float k = turned ? std::min(sx, sy) / sy : std::min(sx, sy) / sx, l = turned ? std::min(sx, sy) / sx : std::min(sx, sy) / sy; e.w *= k; e.h *= l; }
        e.corner *= s; e.depth *= s < .75f ? .75f : 1; e.mirror = mir; addEl(t, e); return e;
    }
    // a flat face at a height; color -1: raised parts are their own piece in the plate color, sunken ones keep what is there; -2 always keeps it
    Elem lv(int kind, float x, float y, float w, float h, float A, float B, float round, float level, float bevel, int edge, int mir, int color = -1, float seam = 0, float rot = 0, int n = 3) {
        Elem e = mk(ET_SHAPE, kind, x, y, w, h); if (color == -1 && level >= 5) color = C_PLATE; seam *= .6f; e.op = OP_LEVEL; e.weight = A; e.gap = B; e.corner = round; e.depth = level; e.bevel = bevel; e.edge = edge; e.bare = color < 0; e.color = color < 0 ? C_PLATE : color; e.rim = seam; e.rot = rot; e.count = n; return put(e, mir);
    }
    Elem rel(int kind, float x, float y, float w, float h, float A, float B, float round, float depth, float bevel, int edge, int mir, int color = -1, float rot = 0) { Elem e = mk(ET_SHAPE, kind, x, y, w, h); e.op = OP_RELIEF; e.weight = A; e.gap = B; e.corner = round; e.depth = depth; e.bevel = bevel; e.edge = edge; e.bare = color < 0; e.color = color < 0 ? C_PLATE : color; e.rim = 0; e.rot = rot; return put(e, mir); }
    void cut(int kind, float x, float y, float w, float h, float A, float B, float round, int mir, float rot = 0, float width = 2.5f, int n = 3) { Elem e = mk(ET_SHAPE, kind, x, y, w, h); e.op = OP_LINE; e.weight = A; e.gap = B; e.corner = round; e.rim = width; e.depth = 2.5f; e.color = C_RECESS; e.bare = false; e.rot = rot; e.count = n; put(e, mir); }
    void slot(float x, float y, float len, float th, float rot, int mir) { rel(SH_PILL, x, y, len, th, 0, 0, 0, -9, 3, EG_STEP, mir, C_DARK, rot); }
    void notch(float x, float y, float w, float h, int mir, float rot = 0) { rel(SH_BOX, x, y, w, h, .25f, 0, 0, -11, 2.5f, EG_STEP, mir, C_DARK, rot); }
    void screw(float x, float y, float rad, int mir, bool dimple = false) { if (dimple) rel(SH_PILL, x, y, rad * 5, rad * 5, 0, 0, 0, -6, rad * 1.6f, EG_SOFT, mir); Elem e = mk(ET_BOLTS, BK_ROW, x, y, rad * 2 + 6, rad * 2 + 6); e.count = 1; e.rim = rad * s; put(e, mir); }
    void screws(float x, float y, float w, float h, float rad, int mir) { Elem e = mk(ET_BOLTS, BK_CORNERS, x, y, w, h); e.rim = std::max(3.f, rad * s); put(e, mir); }
    Elem ins(int kind, float x, float y, float w, float h, int n, float corner, float rim, float depth, int mir, float rot = 0, int color = -1, float wt = .5f) { Elem e = mk(ET_INSET, kind, x, y, w, h); e.count = n; e.corner = corner; e.rim = rim; e.depth = depth; e.rot = rot; e.weight = wt; e.style = corner >= std::min(w, h) * .45f ? CS_ROUND : CS_CHAMFER; if (color >= 0) e.color = color; return put(e, mir); }
    void block(float x, float y, float w, float h, int color, int mir, float corner = 0, int fin = FI_PAINT) { Elem e = mk(ET_LINE, LK_BLOCK, x, y, w, h); e.color = color; e.corner = corner; e.finish = fin; e.depth = 3; put(e, mir); }
    void hazard(float x, float y, float w, float h, int color, int mir, float rot = 0) { Elem e = mk(ET_SYMBOL, SY_HAZARD, x, y, w, h); e.count = std::max(2, (int)(w / h * 1.7f + .5f)); if (e.count > 40) e.count = 40; e.color = color; e.rot = rot; put(e, mir); }
    void hatch(float x, float y, float w, float h, int n, int mir) { Elem e = mk(ET_SYMBOL, SY_HAZARD, x, y, w, h); e.count = n; e.color = C_RECESS; e.finish = FI_ENGRAVE; e.weight = .45f; e.depth = 5; e.bevel = 2; put(e, mir); }
    void text(const char* str, float x, float y, float w, float h, int color, int face, float wt, int mir = 0, float rot = 0) { Elem e = mk(ET_TEXT, 0, x, y, w, h); snprintf(e.text, sizeof e.text, "%s", str); e.face = face; e.weight = wt; float a = textAspect(str, face, wt, 0) * 1.12f; e.w = a * h; e.h = h; if (e.w > w) { e.w = w; e.h = w / a; } e.color = color; e.rot = rot; put(e, mir); }
    void textL(const char* str, float x, float y, float w, float h, int color, int face, float wt) { float a = textAspect(str, face, wt, 0) * 1.12f, tw = std::min(w, a * h); text(str, x + tw / 2, y, w, h, color, face, wt); }
    void groove(bool vert, float at, float th = 5) { Elem e = mk(ET_TRIM, TK_GROOVE, vert ? at * sx : 0, vert ? 0 : at * sy, 64, std::max(4.f, th * s)); e.vert = vert; e.depth = 9; e.bevel = 2; addEl(t, e); }
    bool on(float p) { return r.chance(p * lerpf(.25f, 1.35f, t.density)); }
    int face() { return pickOf(r, { FA_ORBIT, FA_CHAMFER, FA_STENCIL }); }

    // ---- small decals, composed from ordinary elements
    void danger(float x, float y, float w, int mir = 0) { static const char* A[] = { "DANGER", "WARNING", "CAUTION", "HAZARD" }; static const char* B[] = { "AUTHORIZED PERSONNEL ONLY", "HIGH PRESSURE LINE", "KEEP CLEAR OF DOORS", "NO OPEN FLAME" }; float h = w * .5f; block(x, y, w + 5, h + 5, C_GLOW, mir, 3); block(x, y, w, h, C_RECESS, mir, 2); block(x, y - h * .22f, w, h * .56f, C_ACCENT, mir, 2); text(A[r.i(4)], x, y - h * .22f, w * .84f, h * .36f, C_GLOW, FA_CHAMFER, .75f, mir); text(B[r.i(4)], x, y + h * .27f, w * .88f, h * .16f, C_GLOW, FA_ORBIT, .5f, mir); }
    void caution(float x, float y, float w, int mir = 0) { float h = w * .42f; block(x, y, w, h, C_ACCENT2, mir, 3); text("CAUTION", x, y - h * .14f, w * .8f, h * .4f, C_RECESS, FA_CHAMFER, .7f, mir); text("DO NOT OPEN", x, y + h * .27f, w * .7f, h * .16f, C_RECESS, FA_ORBIT, .5f, mir); }
    void micro(float x, float y, float w, int color) {   // a boxed serial with small print after it
        for (int i = 0; i < 2; i++) { std::string a = sfSerial(r) + sfSerial(r), b = sfSerial(r) + "-" + sfSerial(r); float Y = y + i * 21; Elem e = mk(ET_LINE, LK_FRAME, x + w * .2f, Y, w * .4f, 17); e.rim = 1.6f; e.corner = 4; e.color = color; put(e, 0); text(a.c_str(), x + w * .2f, Y, w * .34f, 9, color, FA_ORBIT, .45f); textL(b.c_str(), x + w * .42f, Y, w * .55f, 9, color, FA_ORBIT, .45f); }
    }
    std::string code() { char b[24]; snprintf(b, sizeof b, "%s%02d-%c%d", pickOf(r, { 0, 1 }) ? "RX" : "N", r.i(100), "ACEFHK"[r.i(6)], 1 + r.i(9)); return b; }
    void symbol(float x, float y, float m, int finish, int color, bool big = false) {   // the acid side of the theme: one per module
        if (acid) return; acid = true; int k = big ? sfHeroSym(r) : pickOf(r, { SY_SIGIL, SY_SIGIL, SY_WINGS, SY_SPARK, SY_TWINSPARK, SY_GLOBE, SY_ORBITS, SY_THORNBALL, SY_TREFOIL, SY_TRIRING, SY_SMILEY, SY_EYE, SY_STARBURST, SY_SPIN });
        Elem e = sfSymbol(r, k, x, y, m, m); e.finish = finish; e.color = color; e.depth = finish == FI_CHROME ? 8.f : 4.f; e.bevel = finish == FI_CHROME ? 8.f : 3.f; if (k == SY_TREFOIL) e.rot = 330; put(e, 0);
    }

    // ---- shared structure
    void joints(float f) {   // corner blocks where four tiles meet
        lv(SH_BOX, 0, 0, f * 2.5f, f * 2.5f, .55f, 0, 4, 13, 8, EG_CHAMFER, 0, r.chance(.4f) ? C_ALT : -1, 3); int k = r.i(3);
        if (k == 0) { lv(SH_PILL, 0, 0, f * .95f, f * .95f, 0, 0, 0, 3, 9, EG_COVE, 0); lv(SH_PILL, 0, 0, f * .62f, f * .62f, 0, 0, 0, -30, 8, EG_STEP, 0, C_DARK); }
        else if (k == 1) { lv(SH_BOX, 0, 0, f * 1.35f, f * 1.35f, .5f, 0, 3, 5, 6, EG_CHAMFER, 0); lv(SH_PILL, 0, 0, f * .7f, f * .7f, 0, 0, 0, 14, 7, EG_ROUND, 0, C_ALT); }
        else { cut(SH_BOX, 0, 0, f * 1.8f, f * 1.8f, .5f, 0, 0, 0); screw(f * .45f, f * .45f, 7, MB, true); }
    }
    void tabs(float f) {   // raised clips in the middle of each edge
        lv(SH_SHOULDER, 512, 0, r.range(380, 500), f * 1.05f, .6f, .55f, 3, 11, 6, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 512, 0, 190, f * .5f, .3f, 0, 0, 4, 5, EG_CHAMFER, 0, r.chance(.5f) ? C_DARK : -1); slot(512 - 150, f * .22f, 46, 11, 0, MB);
    }

    void cross() {
        const float f = r.range(84, 108), a = r.range(40, 58), I = 1024 - 2 * f, ht = I / 2 - a * 1.414f; bool four = r.chance(.6f); int col = r.chance(.5f) ? C_ALT : -1; const float round = r.range(26, 44), dp = -r.range(16, 24);
        rel(SH_BOX, 512, 512, I + f * .7f, I + f * .7f, .1f, 0, 0, 4, 5, EG_CHAMFER, 0); tabs(f); joints(f);
        auto tri = [&](int kind, float x, float y, float w, float h, float rot, int m) {
            lv(kind, x, y, w + 14, h + 10, 0, 0, round + 4, -4, 4, EG_CHAMFER, m, -1, 0, rot); lv(kind, x, y, w - 18, h - 10, 0, 0, round, dp, 13, EG_SOFT, m, col, 0, rot); };
        if (four) {
            tri(SH_WEDGE, 512, f + ht / 2, 2 * ht, ht, 180, MY); tri(SH_WEDGE, f + ht / 2, 512, 2 * ht, ht, 90, MX);
            for (int i = 0; i < 2; i++) { float x = 512 - ht + 74, y = f + 30; if (i) std::swap(x, y); screw(x, y, 7, MB, true); } screw(512, f + ht - 58, 7, MY, true); screw(f + ht - 58, 512, 7, MX, true);
        } else {
            float w = ht - 8, h = ht - 20; tri(SH_TRI, f + ht / 2, 512 - 14 - h / 2, w, h, 0, MB); screw(f + 34, 512 - 48, 7, MB, true); screw(f + 34, 512 - ht + 86, 7, MB, true); screw(f + ht - 100, 512 - 48, 7, MB, true);
            cut(SH_WEDGE, 512, f + ht / 2 - 6, 2 * ht - 60, ht - 40, .06f, 0, 4, MY, 180); lv(SH_WAIST, 512, f + 14, 420, 34, .8f, .45f, 2, 9, 5, EG_CHAMFER, MY, -1, 2);
        }
        for (float q : { .44f, .72f }) slot(512 - I / 2 * q, 512 - I / 2 * q, q < .5f ? 90.f : 60.f, 11, 45, MB);
        lv(SH_BOX, 512, 512, a * 2.5f, a * 2.5f, .58f, 0, 3, 7, 6, EG_CHAMFER, 0, r.chance(.5f) ? C_DARK : -1, 2); screw(512 - a * 1.5f, 512, 5, MX); screw(512, 512 - a * 1.5f, 5, MY);
        int fins = r.i(3); if (fins == 0) ins(IK_FINS, 0, 512, 400, f * .62f, 26, 3, 4, 9, 0, 90); else if (fins == 1) { lv(SH_BOX, 0, 512, f * .8f, 430, .3f, 0, 2, -14, 6, EG_CHAMFER, 0, C_DARK, 2); lv(SH_PILL, 0, 512, f * .4f, 330, 0, 0, 0, 5, f * .2f, EG_ROUND, 0, C_ALT); } else { lv(SH_SHOULDER, 0, 512, 440, f, .6f, .55f, 3, 11, 6, EG_CHAMFER, 0, -1, 3, 90); slot(0, 512, 200, 14, 90, 0); }
        if (four) { if (on(.8f)) danger(512, 1024 - f - ht * .27f, 158); if (on(.7f)) symbol(512, f + ht * .32f, ht * .4f, pickOf(r, { FI_PAINT, FI_PAINT, FI_ENGRAVE }), r.chance(.5f) ? C_INK : C_ACCENT);
            if (on(.6f)) { notch(f + 52, 512, 16, 120, 0); block(f + 104, 512, 34, 96, C_RECESS, 0, 2); text("PUSH", f + 104, 512, 78, 20, C_GLOW, FA_CHAMFER, .7f, 0, 270); } if (on(.5f)) { block(512 - 130, f - 24, 96, 20, C_ACCENT, 0, 3); textL("LOCK", 512 - 172, f - 24, 50, 11, C_GLOW, FA_ORBIT, .6f); } if (on(.6f)) text(code().c_str(), 1024 - f - 66, 512, 120, 20, C_INK, FA_CHAMFER, .6f, 0, 90); }
        else { if (on(.8f)) symbol(512, 512 + I * .3f, 150, pickOf(r, { FI_PAINT, FI_ENGRAVE }), C_INK); if (on(.7f)) text(code().c_str(), 512, 512 - I * .32f, 210, 38, C_INK, FA_CHAMFER, .7f); if (on(.6f)) hazard(512, 512 - I * .23f, 130, 18, C_ACCENT, 0); }
    }

    void truss() {
        const float g = r.range(16, 26), dp = -r.range(14, 22); int col = r.chance(.5f) ? C_ALT : -1; const float mid = r.range(118, 140);
        lv(SH_BOX, 512, 0, 1024 - 120, 2 * (512 - mid - 22), .12f, 0, 6, 8, 6, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 512, 512 - mid - 26, 250, 26, .9f, 0, 0, 0, 5, EG_CHAMFER, MY);
        auto tri = [&](float x, float y, float w, float h, float rot) { lv(SH_TRI, x, y, w + 26, h + 26, 0, 0, 34, 4, 4, EG_CHAMFER, MB, -1, 0, rot); lv(SH_TRI, x, y, w, h, 0, 0, 26, dp, 15, EG_SOFT, MB, col, 0, rot); };
        float top = 34, hh = 512 - mid - 22 - 78 - top; tri(512 - g - 18 - hh * .5f, top + hh * .5f + 8, hh, hh, 270); tri(96 + (hh - 30) * .5f, top + (hh - 30) * .5f + 8, hh - 30, hh - 30, 90);
        screw(96 + 32, top + 40, 7, MB, true); screw(96 + hh - 90, top + 40, 7, MB, true); screw(96 + 32, top + hh - 90, 7, MB, true); slot(512 - hh * .95f - 40, top + hh * .55f + 26, 74, 12, 315, MB);
        lv(SH_BOX, 512, 512, 1024, 2 * mid - 28, 0, 0, 0, -6, 6, EG_CHAMFER, 0, r.chance(.5f) ? C_ALT : -1);
        float bw = 370; lv(SH_BOX, 512 - 230, 512, bw, 2 * mid - 60, 0, 0, 16, -26, 26, EG_SOFT, MX, r.chance(.6f) ? C_DARK : -1); for (float q : { -1.f, 1.f }) { float x = 512 - 230 + q * (bw / 2 - 70); lv(SH_BOX, x, 512 - mid + 58, 42, 58, .3f, 0, 8, -8, 5, EG_CHAMFER, MB, -1); screw(x, 512 - mid + 66, 8, MB); }
        lv(SH_SHOULDER, 0, 512, 130, 2 * mid - 70, .4f, .6f, 2, 8, 6, EG_CHAMFER, 0, -1, 2); if (r.chance(.5f)) ins(IK_FINS, 512 - 230, 512, bw - 150, 70, 14, 4, 4, 8, MX); else ins(IK_ROLL, 512 - 230, 512, 190, 66, 1, 20, 4, 16, MX);
        lv(SH_BOX, 0, 0, 150, 100, .5f, 0, 3, 15, 7, EG_CHAMFER, 0, -1, 3); slot(0, 0, 60, 14, 0, 0); if (on(.8f)) symbol(512 - g - 18 - hh * .31f, top + 8 + hh * .69f, hh * .28f, pickOf(r, { FI_PAINT, FI_ENGRAVE }), C_INK);
        if (on(.7f)) text(code().c_str(), 512 - 250, 1024 - (512 - mid - 22 - 38), 200, 30, C_INK, FA_CHAMFER, .7f); if (on(.6f)) hazard(512 + 250, 1024 - (512 - mid - 22 - 38), 150, 22, C_ACCENT, 0); if (on(.5f)) danger(512 + g + 18 + hh * .3f, 1024 - top - 8 - hh * .74f, hh * .36f);
    }

    // the middle of a banded module, between y0 and 1024 - y0
    void core(int kind, float y0) {
        const float H = 1024 - 2 * y0; int two = r.chance(.5f) ? C_ALT : -1;
        if (kind == 0) {   // pressed ribs
            lv(SH_BOX, 512, 512, 800, H - 20, .3f, 0, 4, 8, 9, EG_CHAMFER, 0, -1, 3); int n = H > 560 ? 3 : 2; float p = (H - 60) / (n + (n == 2 ? 0 : 0)), one = std::min(p - 34, 128.f); int hot = r.i(3);
            for (int i = 0; i < n; i++) { float y = 512 + (i - (n - 1) * .5f) * p; bool wide = n == 3 ? i == 1 : true; float w = wide ? 740.f : 560.f; if (wide && n == 3) lv(SH_BOX, 512, y, 840, one + 34, .7f, 0, 3, 13, 7, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 512, y, w, one, .62f, 0, 3, -4, 7, EG_CHAMFER, 0, two); lv(SH_BOX, 512, y, w - 50, one - 44, .62f, 0, 3, 7, 9, EG_CHAMFER, 0, wide && hot == 0 ? C_ACCENT : -1); }
            screws(512, 512, 740, H - 70, 6, 0); if (on(.7f)) text(code().c_str(), 512, 512, 240, std::min(34.f, one * .32f), hot == 0 ? C_GLOW : C_INK, FA_CHAMFER, .7f);
        } else if (kind == 1) {   // grille
            lv(SH_BOX, 512, 512, 700, std::min(H - 30, 460.f), .16f, 0, 4, 9, 8, EG_CHAMFER, 0, two, 3); float h = std::min(H - 110, 370.f); ins(IK_GRILLE, 512, 512, 560, h, 21, 0, 0, 30, 0); screws(512, 512, 670, h + 50, 7, 0); for (float x : { 250.f, 512.f }) lv(SH_BOX, x, 512 - std::min(H - 30, 460.f) / 2 - 4, 34, 72, .25f, 0, 0, 17, 6, EG_CHAMFER, MB, x < 400 ? C_DARK : -1, 2);
        } else if (kind == 2) {   // capped core in clamps
            lv(SH_SHOULDER, 512, 512, 880, H - 30, .62f, .48f, 5, 12, 14, EG_CHAMFER, 0, -1, 3); lv(SH_SHOULDER, 512, 512, 690, H - 150, .55f, .4f, 4, -14, 12, EG_CHAMFER, 0, C_DARK); lv(SH_WAIST, 512, 512, 520, H - 230, .5f, .5f, 4, 6, 8, EG_CHAMFER, 0, two, 2); lv(SH_BOX, 512 - 150, 512, 54, H - 190, .3f, 0, 2, 17, 7, EG_CHAMFER, MX, -1, 2); float c = std::min(230.f, H - 230); lv(SH_BOX, 512, 512, c, c, 0, 0, 22, 20, 9, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 512, 512, c - 40, c - 40, 0, 0, 14, 15, 6, EG_CHAMFER, 0, r.chance(.4f) ? C_ALT : -1); symbol(512, 512, c * .52f, pickOf(r, { FI_PAINT, FI_CHROME, FI_ENGRAVE }), pickOf(r, { C_INK, C_ACCENT }));
        } else if (kind == 3) {   // cartridge standing in an open bay
            float h = H - 20; lv(SH_BOX, 512, 512, 720, h, .14f, 0, 6, 8, 7, EG_CHAMFER, 0, -1, 3); lv(SH_CROSS, 512, 512, 600, h - 60, .78f, .5f, 10, -42, 8, EG_STEP, 0, C_RECESS); ins(IK_FINS, 512 - 190, 512 - (h - 60) * .375f, 80, (h - 60) * .2f, 5, 2, 0, 12, MB); lv(SH_BOX, 512, 512, 270, h - 90, .1f, 0, 14, -10, 9, EG_CHAMFER, 0, two); slot(512 - 98, 512 - (h - 90) / 2 + 40, 44, 17, 45, MB); lv(SH_WAIST, 512, 512, 640, (h - 60) * .46f, .5f, .5f, 4, 11, 9, EG_CHAMFER, 0, -1, 2); cut(SH_WAIST, 512, 512, 590, (h - 60) * .46f - 40, .5f, .42f, 3, 0); screws(512, 512, 600, (h - 60) * .46f - 20, 6, 0); if (on(.8f)) symbol(512, 512, (h - 60) * .17f, FI_PAINT, C_INK); if (on(.6f)) hazard(512, 512 - (h - 90) / 2 + 62, 110, 20, C_ACCENT, MY);
        } else {   // clean plaque for a symbol
            lv(SH_BOX, 512, 512, 760, H - 24, .3f, 0, 5, -8, 10, EG_CHAMFER, 0, C_DARK); lv(SH_BOX, 512, 512, 700, H - 84, .28f, 0, 5, 8, 9, EG_CHAMFER, 0, two, 2); cut(SH_BOX, 512, 512, 650, H - 134, .27f, 0, 3, 0); screws(512, 512, 610, H - 170, 7, 0); symbol(512, 512 - 18, H * .52f, pickOf(r, { FI_CHROME, FI_PAINT, FI_PAINT, FI_ENGRAVE }), pickOf(r, { C_INK, C_ACCENT }), true); text(SF_WORDS[r.i((int)(sizeof SF_WORDS / sizeof *SF_WORDS))], 512, 512 + H * .5f - 98, 320, 34, C_INK, FA_CHAMFER, .6f);
        }
    }
    void bands(int inner) {
        const float hb = r.range(128, 158), A = r.range(.56f, .7f), B = r.range(.52f, .7f); int band = r.chance(.35f) ? C_ALT : -1;
        lv(SH_SHOULDER, 512, 0, 1024, 2 * hb + 84, A + .03f, B * .92f + .06f, 5, 8, 11, EG_CHAMFER, 0); lv(SH_SHOULDER, 512, 0, 1024, 2 * hb, A, B, 5, 20, 13, EG_CHAMFER, 0, band, 3); cut(SH_SHOULDER, 512, 0, 1024, 2 * hb - 52, A - .02f, B, 3, 0); lv(SH_BOX, 512, 0, 560, 46, .5f, 0, 0, 8, 8, EG_CHAMFER, 0, r.chance(.5f) ? C_DARK : -2);
        float ex = 512 * (1 - A) - hb * (1 - B) * .5f, ey = hb * (1 + B) * .5f; slot(ex + 26, ey - 40, 40, 13, 315, MB); for (float x : { 300.f, 420.f }) notch(x, hb - 40, 15, 20, MB);
        lv(SH_BOX, 0, 512, 190, 250, .35f, 0, 4, -10, 10, EG_CHAMFER, 0); lv(SH_BOX, 0, 512, 116, 176, .3f, 0, 3, -36, 5, EG_STEP, 0, C_RECESS); lv(SH_SHOULDER, 0, 512, 150, 90, .45f, .5f, 3, 2, 7, EG_CHAMFER, 0, r.chance(.5f) ? C_ALT : -1, 2); screw(0, 512, 9, 0);
        core(inner, hb + 62); if (on(.6f)) textL(sfSerial(r).c_str(), 330, hb * .45f, 130, 20, C_INK, FA_CHAMFER, .6f); if (on(.6f)) hazard(680, hb * .45f, 120, 18, C_ACCENT, 0); if (on(.5f)) caution(330, 1024 - hb * .45f, 88);
    }
    void corners(int inner) {   // blocks across the tile corners, plates between them
        const float c = r.range(190, 220); groove(true, 512, 5); lv(SH_SHOULDER, 512, 0, 500, 170, .74f, .5f, 4, 10, 9, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 512, 0, 300, 60, .7f, 0, 2, -5, 7, EG_CHAMFER, 0, r.chance(.5f) ? C_DARK : -1); slot(512 - 200, 38, 44, 18, 0, MB);
        lv(SH_BOX, 0, 0, 2 * c + 60, 2 * c + 60, .5f, 0, 6, 9, 11, EG_CHAMFER, 0); lv(SH_BOX, 0, 0, 2 * c, 2 * c, .5f, 0, 5, 21, 11, EG_CHAMFER, 0, r.chance(.4f) ? C_ALT : -1, 3); cut(SH_BOX, 0, 0, 2 * c - 60, 2 * c - 60, .48f, 0, 3, 0); lv(SH_BOX, 0, 0, c * 1.05f, c * 1.05f, .5f, 0, 4, -26, 8, EG_CHAMFER, 0, C_DARK); lv(SH_PILL, 0, 0, 84, 84, 0, 0, 0, 12, 16, EG_ROUND, 0, C_ALT); screw(0, 0, 12, 0); slot(c * .62f, c * .62f, 60, 14, 315, MB);
        lv(SH_BOX, 0, 512, 150, 1024 - 2 * c - 110, .3f, 0, 4, 7, 8, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 0, 512, 76, 1024 - 2 * c - 210, .4f, 0, 3, -30, 5, EG_STEP, 0, C_RECESS); ins(IK_ROLL, 0, 512, 260, 60, 1, 10, 0, 24, 0, 90); core(inner, 150);
        if (on(.6f)) text(sfSerial(r).c_str(), 512 - 110, 1024 - 116, 100, 18, C_INK, FA_CHAMFER, .6f); if (on(.5f)) caution(620, 1024 - 116, 78);
    }
    void columns() {
        const float w = r.range(560, 640), h = r.range(760, 840); bool open = r.chance(.6f); int pod = r.chance(.4f) ? C_ALT : -1;
        lv(SH_BOX, 0, 512, w, h, 0, 0, 120, -17, 40, EG_SOFT, 0); if (open) { lv(SH_BOX, 0, 512, w - 90, h - 90, 0, 0, 78, -46, 8, EG_STEP, 0, C_RECESS); float an = atan2f(h - 150, w - 150) * 180 / PI; lv(SH_BOX, 0, 512, len2(w - 130, h - 130), 46, 0, 0, 0, -20, 8, EG_CHAMFER, MY, C_ALT, 0, an); lv(SH_BOX, 0, 512, w - 96, 60, 0, 0, 0, -24, 8, EG_CHAMFER, 0, C_ALT); }
        else { ins(IK_SLATS, 0, 512 - h * .33f, w - 190, h * .19f, 6, 14, 5, 14, MY); }
        float ph = r.range(330, 400), pw = w - 160; lv(SH_BOX, 0, 512, pw, ph, 0, 0, 96, 9, 30, EG_ROUND, 0, pod, 3); cut(SH_BOX, 0, 512, pw - 90, ph - 90, 0, 0, 56, 0); slot(pw / 2 - 74, 512 - ph / 2 + 74, 44, 13, 45, MB);
        float cw = 1024 - w; cut(SH_WAIST, 512, 512, 1024, cw - 26, .66f, .72f, 6, 0, 90); for (int i = 0; i < 2; i++) notch(w / 2 + 14, 512 - (i ? h * .27f : h * .4f), i ? 44.f : 34.f, 13, MB, i ? 0.f : 315.f);
        lv(SH_BOX, 512, 0, cw * .9f, 78, .5f, 0, 3, 12, 8, EG_CHAMFER, 0, -1, 3); slot(512, 0, 130, 18, 0, 0); lv(SH_BOX, 0, 0, 170, 84, .5f, 0, 3, 12, 8, EG_CHAMFER, 0, -1, 3); int k = r.i(3);
        if (k == 0) { lv(SH_BOX, 512, 512, cw * .56f, 520, .3f, 0, 4, 8, 8, EG_CHAMFER, 0, r.chance(.5f) ? C_DARK : -1, 3); ins(IK_LIGHT, 512, 512, cw * .2f, 400, 1, 40, 8, 10, 0); screws(512, 512, cw * .5f, 480, 6, 0); }
        else if (k == 1) { lv(SH_BOX, 512, 512 - 210, cw * .56f, 250, 0, 0, 14, -9, 8, EG_CHAMFER, MY, C_ALT, 2); ins(IK_HOLES, 512, 512 - 210, cw * .4f, 170, 9, 0, 0, 12, MY); if (on(.9f)) symbol(512, 512, cw * .3f, FI_PAINT, C_INK); }
        else { lv(SH_ARCH, 512, 512, 560, 280, .95f, 0, 14, 10, 6, EG_CHAMFER, 0, r.chance(.5f) ? C_ALT : -1, 3); lv(SH_BOX, 512 - 252, 512, 22, 180, .5f, 0, 2, -20, 4, EG_STEP, 0, C_RECESS); notch(512 - 190, 512, 14, 60, 0); if (on(.9f)) symbol(560, 512, 150, pickOf(r, { FI_PAINT, FI_ENGRAVE, FI_CHROME }), pickOf(r, { C_INK, C_ACCENT })); hazard(512, 512 - 230, 170, 26, C_ACCENT, MY); }
        if (on(.6f)) text(code().c_str(), 512, 108, 150, 28, C_INK, FA_CHAMFER, .7f); if (on(.6f)) text(sfSerial(r).c_str(), 78, 512 + ph * .5f - 78, 100, 16, C_INK, FA_CHAMFER, .6f);
    }
    void spine() {
        const float sw = r.range(180, 224), B = r.range(.6f, .72f); int dark = C_DARK; lv(SH_SHOULDER, 512, 512, 1024, sw + 44, .52f, B + .05f, 3, 6, 6, EG_CHAMFER, 0, -1, 2, 90); lv(SH_SHOULDER, 512, 512, 1024, sw, .5f, B, 3, 14, 8, EG_CHAMFER, 0, dark, 3, 90); cut(SH_SHOULDER, 512, 512, 1024, sw - 34, .49f, B - .04f, 2, 0, 90);
        lv(SH_BOX, 512, 512 - 92, sw * .5f, 112, 0, 0, 12, 9, 5, EG_CHAMFER, MY, C_PLATE, 2); screws(512, 512 - 92, sw * .5f - 8, 102, 4, MY); lv(SH_BOX, 512, 512, sw * .56f, 24, .5f, 0, 0, 6, 5, EG_CHAMFER, 0, C_RECESS); lv(SH_BOX, 512, 180, sw * .42f, 180, .2f, 0, 4, 10, 4, EG_CHAMFER, MY, -2); lv(SH_BOX, 512, 0, sw * .5f, 36, .6f, 0, 2, 4, 5, EG_CHAMFER, 0, C_RECESS); ins(IK_FINS, 512, 0, sw * .36f, 20, 9, 2, 0, 8, 0); slot(512 - sw * .3f, 34, 34, 9, 45, MB);
        lv(SH_BOX, 0, 512, 46, 1024, 0, 0, 0, 13, 15, EG_ROUND, 0, -1, 3); const float L = 30, R = 512 - (sw + 44) / 2 - 16, cx = (L + R) / 2, w = R - L; int n = 2 + r.i(2);
        lv(SH_KEYED, cx, 512, w, 976, r.range(.2f, .32f), r.range(.4f, .8f), 7, 10, 6, EG_CHAMFER, MX, -1, 3, 0, n * 2); for (int i = 0; i < n; i++) notch(R - 10, 24 + 976 * (i * 2 + .5f) / (2 * n), 12, 40, MB);
        bool swap = r.chance(.5f); float yp = swap ? 262.f : 762.f, yt = 1024 - yp; int pc = pickOf(r, { C_ALT, C_ALT, C_DARK }); float ph = r.range(280, 340), pw = w * .62f;
        lv(SH_BOX, cx, yp, pw + 16, ph + 16, 0, 0, 18, 6, 4, EG_CHAMFER, MX); lv(SH_BOX, cx, yp, pw, ph, 0, 0, 14, 12, 5, EG_CHAMFER, MX, pc, 2); screws(cx, yp, pw - 10, ph - 10, 5, MX); if (on(.9f)) caution(cx, yp - ph * .32f, 74, MX);
        lv(SH_PILL, cx, yt, 116, 116, 0, 0, 0, 15, 8, EG_CHAMFER, MX, -1, 2); ins(IK_FAN, cx, yt, 92, 92, 6, 46, 5, 22, MX); ins(IK_HOLES, cx, yt - 104, 120, 48, 9, 0, 0, 9, MX, 0, -1, .3f); ins(IK_HOLES, cx, yt + 104, 120, 48, 9, 0, 0, 9, MX, 0, -1, .3f); for (float q : { -.34f, .34f }) block(cx + q * w, yt, 2, 210, C_ALT, MX);
        lv(SH_BOX, cx, 512, w * .72f, 30, .5f, 0, 2, 0, 6, EG_CHAMFER, MX, C_DARK); lv(SH_WAIST, cx, 512, w * .68f, 24, .7f, .5f, 2, 16, 7, EG_ROUND, MX, C_ALT); hazard(cx, 512 - 40, w * .58f, 26, C_ACCENT2, MX); hazard(cx, 512 + 40, w * .58f, 26, C_ACCENT2, MX);
        slot(R + 2 - w * .09f, 512, 130, 10, 90, MX); if (on(.7f)) symbol(cx, yp + ph * .1f, pw * .55f, pickOf(r, { FI_ENGRAVE, FI_PAINT }), pc == C_DARK ? C_GLOW : C_INK); if (on(.6f)) text(code().c_str(), 512, 512 + 92, sw * .38f, 22, C_INK, FA_CHAMFER, .7f); if (on(.6f)) text(code().c_str(), 1024 - cx, yt + 172, 130, 22, C_INK, FA_CHAMFER, .7f);
    }
    void channel() {
        const float bw = r.range(560, 620), B = r.range(.42f, .5f), A = r.range(.32f, .4f), g = r.range(40, 54); int body = r.chance(.4f) ? C_ALT : C_PLATE; auto under = [&](float e) { float H = bw / 2 + e; return (bw / 2 * B + e) / H; };
        lv(SH_SHOULDER, 512, 512, 1024, bw + 2 * g + 18, A + (g + 9) * .414f / 512, under(g + 9), 12, 5, 5, EG_CHAMFER, 0, -1, 0, 90); lv(SH_SHOULDER, 512, 512, 1024, bw + 2 * g, A + g * .414f / 512, under(g), 10, -34, 6, EG_STEP, 0, C_DARK, 0, 90);
        float dx = bw / 2 * (1 - B), my = 512 - 512 * A - dx / 2, mx = 512 - (bw / 2 * (1 + B)) / 2; for (float q : { -.28f, .28f }) lv(SH_BOX, mx - g * .354f - q * dx, my - g * .354f + q * dx, g * 1.5f, 24, .3f, 0, 2, -8, 5, EG_CHAMFER, MB, C_ALT, 0, 45);
        lv(SH_SHOULDER, 512, 512, 1024, bw, A, B, 12, 6, 6, EG_CHAMFER, 0, body, 0, 90); cut(SH_SHOULDER, 512, 512, 1024, bw - 44, A - .015f, B - .02f, 8, 0, 90, 1.6f);
        text(pickOf(r, { 0, 1 }) ? "DANGER" : "NO STEP", 512 - bw / 2 - g / 2, 512, 170, g * .42f, C_GLOW, FA_CHAMFER, .6f, MX, 270); Elem fr = mk(ET_LINE, LK_FRAME, 512 - bw / 2 - g / 2, 512, 190, g * .66f); fr.rim = 2; fr.corner = 3; fr.color = C_GLOW; fr.rot = 90; put(fr, MX);
        if (r.chance(.6f)) hazard(512, 512, 110, 216, C_INK, 0); else { lv(SH_BOX, 512, 512, 190, 230, .2f, 0, 4, 11, 6, EG_CHAMFER, 0, C_DARK, 2); symbol(512, 512, 140, pickOf(r, { FI_CHROME, FI_PAINT }), C_GLOW); } ins(IK_HEX, 512 - bw * .32f, 512, 88, 88, 4, 44, 0, 18, MX, 0, -1, .3f); for (float q : { -1.f, 1.f }) block(512 - bw * .42f, 512 + q * 512 * A * .82f, 22, 26, C_INK, MX);
        float ww = bw * B; lv(SH_BOX, 512, 64, ww * .62f, 64, 0, 0, 12, 0, 6, EG_CHAMFER, MY, C_DARK, 2); rel(SH_PILL, 512, 64, ww * .46f, 7, 0, 0, 0, -5, 2, EG_STEP, MY); for (float q : { .36f }) { block(512 - ww * q, 118, 18, 18, C_GLOW, MB); screw(512 - ww * .4f, 24, 5, MB); }
        // the plates beside the channel
        float sw = 512 - ww / 2 - g; lv(SH_SHOULDER, 0, 0, 2 * sw - 90, 230, .46f, .5f, 8, -16, 6, EG_STEP, 0, C_DARK, 2); lv(SH_BOX, 0, 0, 2 * sw - 30, 62, .4f, 0, 3, 4, 6, EG_CHAMFER, 0, C_ALT, 2); ins(IK_FINS, sw * .56f, 0, sw * .52f, 40, 14, 2, 0, 10, MX); screws(0, 0, 2 * sw - 50, 50, 4, 0); block(0, 72, 70, 5, C_ACCENT, MY); { Elem ar = mk(ET_SYMBOL, SY_ARROW, 0, 72, 34, 26); ar.color = C_ACCENT; put(ar, MY); }
        groove(true, 0, 5); lv(SH_BOX, 0, 330, 26, 190, .6f, 0, 0, -26, 5, EG_STEP, MY, C_RECESS); lv(SH_BOX, 0, 512, 60, 76, .2f, 0, 2, -14, 5, EG_CHAMFER, 0, C_DARK, 2); screws(0, 512, 90, 106, 4, 0); ins(IK_HOLES, 92, 190, 90, 34, 9, 0, 0, 8, MB, 0, -1, .3f);
        if (on(.6f)) textL(sfSerial(r).c_str(), 46, 470, 90, 14, C_INK, FA_CHAMFER, .6f); if (on(.6f)) symbol(1024 - 110, 512, 70, FI_PAINT, C_INK); if (on(.5f)) caution(512 + bw * .27f, 512 + 512 * A * .72f, 84);
    }

    // ---- racks: rows of equipment
    enum RowKind { RW_PLATE, RW_HAZARD, RW_GLOW, RW_VENT, RW_CABLES, RW_LEDGE, RW_LABEL, RW_COUNT };
    void row(int k, float y0, float h) {
        const float c = y0 + h / 2; if (y0 > 1) groove(false, y0, 6);
        switch (k) {
        case RW_PLATE: {
            float ph = h * .74f; lv(SH_BOX, 490, c, 676, ph + 14, .06f, 0, 5, -5, 5, EG_CHAMFER, 0, C_DARK); lv(SH_BOX, 490, c, 660, ph, .06f, 0, 5, 7, 5, EG_CHAMFER, 0, C_ALT, 0); screws(490, c, 648, ph - 12, 5, 0); for (float q : { -.34f, .34f }) for (float p : { -.27f, .27f }) hatch(490 + q * 660, c + p * ph, 62, 24, 5, 0);
            cut(SH_SHOULDER, 490, c, 610, ph * .74f, .4f, .4f, 3, 0, 0, 1.6f); cut(SH_WAIST, 490, c, 300, ph * .4f, .5f, .4f, 2, 0, 0, 1.4f); block(330, c - ph * .5f + 9, 100, 8, C_GLOW, 0, 1); block(690, c - ph * .5f + 9, 80, 8, C_GLOW, 0, 1);
            lv(SH_BOX, 86, c, 66, ph * .8f, .1f, 0, 4, -7, 5, EG_CHAMFER, 0, -1, 2); lv(SH_BOX, 86, c, 40, ph * .55f, .1f, 0, 3, 3, 5, EG_CHAMFER, 0); if (on(.9f)) caution(904, c - ph * .16f, 92); symbol(904, c + ph * .22f, 62, FI_PAINT, C_ACCENT); notch(866, c + ph * .47f, 60, 10, 0); break; }
        case RW_HAZARD: {
            bool roll = r.chance(.55f); lv(SH_BOX, 0, c, 90, h * .9f, .2f, 0, 3, 8, 6, EG_CHAMFER, 0, -1, 2); int col = pickOf(r, { C_INK, C_INK, C_ACCENT2 }); if (roll) { hazard(240, c, 300, h * .42f, col, 0); hazard(784, c, 300, h * .42f, col, 0); lv(SH_BOX, 512, c, 230, h * .9f, .3f, 0, 4, -10, 6, EG_CHAMFER, 0, C_DARK, 2); ins(IK_ROLL, 512, c, 214, h * .74f, 1, 12, 0, 20, 0); }
            else { lv(SH_BOX, 460, c, 760, h * .8f, .2f, 0, 3, -6, 6, EG_CHAMFER, 0, C_DARK, 0); hazard(460, c, 700, h * .4f, C_GLOW, 0); lv(SH_BOX, 914, c, 60, h * .7f, .3f, 0, 2, -16, 5, EG_STEP, 0, C_RECESS); screw(914, c, 6, 0); } break; }
        case RW_GLOW: {
            lv(SH_BOX, 512, c, 960, h * .92f, .22f, 0, 4, 8, 7, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 512, c, 850, h * .78f, .1f, 0, 3, -18, 7, EG_CHAMFER, 0, C_DARK); block(512, c - h * .3f, 800, 9, C_GLOW, 0, 4, FI_GLOW); block(512, c + h * .3f, 800, 9, C_GLOW, 0, 4, FI_GLOW); for (float q : { -130.f, 130.f }) ins(IK_ROLL, 512 + q, c, 210, h * .4f, 1, 10, 0, 16, 0); for (float q : { -330.f, 330.f }) { ins(IK_HOLES, 512 + q, c, 90, h * .4f, 7, 0, 0, 10, 0); lv(SH_BOX, 512 + q * .82f, c, 12, h * .5f, .5f, 0, 0, -8, 4, EG_CHAMFER, 0); } lv(SH_BOX, 512, c - h * .16f, 26, 10, .4f, 0, 0, -8, 3, EG_CHAMFER, 0, C_ACCENT); slot(56, c, h * .5f, 16, 90, MX); break; }
        case RW_VENT: {
            lv(SH_BOX, 512, c, 980, h * .9f, .2f, 0, 4, 7, 7, EG_CHAMFER, 0, C_ALT, 3); lv(SH_BOX, 512, c, 660, h * .72f, .4f, 0, 3, 14, 7, EG_CHAMFER, 0, C_ALT, 2); bool hex = r.chance(.6f); ins(hex ? IK_HEX : IK_HOLES, 512, c, 580, h * .4f, hex ? 30 : 40, hex ? h * .1f : 0, hex ? 4.f : 0, 14, 0, 0, -1, .3f); for (float q : { 92.f }) { lv(SH_PILL, q, c, h * .6f, h * .6f, 0, 0, 0, 14, 6, EG_CHAMFER, MX, C_ALT, 2); lv(SH_PILL, q, c, h * .42f, h * .42f, 0, 0, 0, 5, 5, EG_CHAMFER, MX); lv(SH_PILL, q, c, h * .34f, h * .34f, 0, 0, 0, 13, 8, EG_ROUND, MX); } hatch(160, c - h * .3f, 34, 14, 4, MX); break; }
        case RW_CABLES: {
            ins(IK_CABLES, 512, c, 1024, h * .92f, 5 + r.i(3), 0, 0, 30, 0); lv(SH_BOX, 0, c - h * .26f, 700, h * .4f, .85f, 0, 4, 8, 6, EG_CHAMFER, 0, -1, 0); lv(SH_BOX, 0, c + h * .26f, 700, h * .4f, .85f, 0, 4, 8, 6, EG_CHAMFER, 0, -1, 0); lv(SH_BOX, 0, c, 150, h, .1f, 0, 4, 13, 6, EG_CHAMFER, 0, C_DARK, 2); slot(0, c, 34, 22, 0, 0); block(250, c - h * .26f, 70, 14, C_GLOW, 0, 1); Elem e = mk(ET_LINE, LK_BLOCK, 780, c + h * .26f, 86, std::min(34.f, h * .24f)); e.corner = e.h / 2; e.style = CS_ROUND; e.color = C_ACCENT; put(e, 0); text("DANGER", 780, c + h * .26f, 62, 13, C_GLOW, FA_CHAMFER, .7f); break; }
        case RW_LEDGE: { Elem e = mk(ET_TRIM, TK_RIDGE, 0, c * sy, 64, h * .8f * sy); e.depth = 15; e.bevel = std::min(30.f, h * .34f) * sy; e.color = r.chance(.5f) ? C_ALT : C_PLATE; addEl(t, e); for (int i = 0; i < 2; i++) notch(200 + i * 160.f, c, 52, std::max(8.f, h * .16f), MX); lv(SH_BOX, 0, c, 74, h * .96f, .2f, 0, 2, 18, 6, EG_CHAMFER, 0, C_DARK, 2); break; }
        default: {
            text(code().c_str(), 170, c - h * .3f, 240, std::min(50.f, h * .2f), C_INK, FA_CHAMFER, .85f); micro(620, c - h * .33f, 330, C_INK); lv(SH_BOX, 470, c - h * .02f, 330, h * .22f, .6f, 0, 3, -20, 5, EG_STEP, 0, C_RECESS); lv(SH_BOX, 420, c - h * .02f, 200, h * .15f, .3f, 0, 2, -8, 5, EG_CHAMFER, 0, C_ALT); ins(IK_HOLES, 566, c - h * .02f, 70, h * .14f, 7, 0, 0, 10, 0);
            lv(SH_WEDGE, 130, c - h * .06f, 70, 26, .4f, 0, 2, -14, 4, EG_STEP, 0, C_RECESS, 0, 180); lv(SH_WEDGE, 214, c - h * .06f, 70, 26, .4f, 0, 2, -14, 4, EG_STEP, 0, C_RECESS, 0, 180); lv(SH_BOX, 512, c + h * .28f, 900, h * .24f, .3f, 0, 6, -4, 5, EG_CHAMFER, 0, C_DARK, 2); cut(SH_BOX, 512, c + h * .28f, 850, h * .15f, .4f, 0, 3, 0, 0, 1.6f); screws(512, c + h * .28f, 880, h * .22f, 4, 0); for (float q : { 230.f, 470.f, 690.f }) block(q, c + h * .235f, 90, 2, C_INK, 0); symbol(872, c + h * .01f, h * .2f, FI_PAINT, C_INK); notch(700, c + h * .02f, 46, 16, 0); break; }
        }
    }
    void rack() {
        static const float RH[RW_COUNT] = { 250, 110, 190, 150, 180, 84, 300 }; std::vector<int> k; float sum = 0; int last = -1, used[RW_COUNT] = {};
        k.push_back(r.chance(.5f) ? RW_PLATE : RW_LABEL); while (true) { int c = r.i(RW_COUNT); sum = 0; for (int q : k) sum += RH[q]; if (sum > 860) break; last = k.back(); if (c == last || used[c] > 1 || (c == RW_GLOW && used[c])) continue; used[c]++; k.push_back(c); } if (k.size() > 2 && k.back() == k[0]) k.pop_back(); sum = 0; for (int q : k) sum += RH[q];
        float y = 0; for (int q : k) { float h = RH[q] * 1024 / sum; row(q, y, h); y += h; } groove(false, 0, 6); groove(true, 0, 5);
    }

    void grating() {
        const int n = pickOf(r, { 3, 4, 4 }); const float band = 132, x0 = band / 2 + 6, w = (1024 - 2 * x0) / n, vent = r.chance(.6f) ? 150.f : 0.f, y0 = vent / 2, h = (1024 - vent) / n; int alt = r.chance(.5f);
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { bool slots = ((i + j) & 1) == alt; float x = x0 + (i + .5f) * w, y = y0 + (j + .5f) * h; ins(slots ? IK_GRATE : IK_HOLES, x, y, w - 44, h - 44, slots ? (int)(w / 19) : (int)(w / 17), 0, 0, 14, 0, 0, -1, slots ? .5f : .35f); }
        for (int i = 1; i < n; i++) groove(true, x0 + i * w, 6); for (int j = vent > 0 ? 0 : 1; j <= n; j++) if (j < n || vent > 0) groove(false, y0 + j * h, 6); if (vent == 0) groove(false, 0, 6);
        if (vent > 0) { Elem e = mk(ET_TRIM, TK_RIDGE, 0, 0, 64, (vent - 10) * sy); e.depth = 6; e.bevel = 6; e.color = C_ALT; addEl(t, e); for (int i = 0; i < 4; i++) { float cw = (1024 - 2 * x0) / 4, x = x0 + (i + .5f) * cw; ins(IK_RIBS, x, 0, vent - 60, cw - 56, 7, 4, 5, 14, 0, 90); screw(x0 + i * cw, 24, 5, MY); } }
        lv(SH_BOX, 0, 512, band, 1024, 0, 0, 0, 8, 6, EG_CHAMFER, 0, C_DARK, 3); { Elem e = mk(ET_TRIM, TK_HAZARD, 0, 0, 64, (band - 26) * sx); e.vert = true; e.count = std::max(4, (int)(15 * sy + .5f)); e.color = C_ACCENT; addEl(t, e); } groove(true, 0, 4); lv(SH_BOX, 0, 512, band, 170, 0, 0, 0, 8, 5, EG_CHAMFER, 0, C_DARK, 2); screws(0, 512, 90, 130, 9, 0); slot(30, 512 - 190, 50, 20, 90, MB);
    }

    // ---- strapped hull: heavy ribs over a sunken floor, dark straps across them, hazard strips and corner latches
    void strip(float x, float y, float w, float h, float rot, int mir, int color = C_ACCENT2) { Elem b = mk(ET_LINE, LK_BLOCK, x, y, w, h); b.corner = 1; b.color = C_RECESS; b.rot = rot; put(b, mir); b.kind = LK_HAZARD; b.count = std::max(2, (int)(w / (h * .95f) + .5f)); b.color = color; put(b, mir); }
    void beam(float x, float y, float len, float wd, float rot, int mir) { lv(SH_BOX, x, y, len, wd, 0, 0, 3, 18, wd * .24f, EG_CHAMFER, mir, C_PLATE, 1.5f, rot); }
    void strap(float x, float y, float wd, float rot, int mir, float along = 78) { lv(SH_BOX, x, y, along, wd + 34, .16f, 0, 5, 26, 11, EG_CHAMFER, mir, C_DARK, 3, rot); rel(SH_BOX, x, y, along - 34, wd * .56f, .2f, 0, 3, -2.5f, 3, EG_CHAMFER, mir, -1, rot); }
    void bump(float x, float y, float len, float rot, int mir) { rel(SH_PILL, x, y, len, 24, 0, 0, 0, 8, 11, EG_ROUND, mir, -1, rot); }
    void louver(float x, float y, float w, float h, float rot, int mir) { lv(SH_BOX, x, y, w, h, .35f, 0, 3, -20, 5, EG_CHAMFER, mir, C_DARK, 3, rot); ins(IK_GRATE, x, y, w - 18, h - 8, (int)(w / 15), 0, 0, 14, mir, rot, C_RECESS, .75f); }
    void patch(float x, float y, float w, float h) { cut(SH_CYBER, x, y, w, h, .5f, .5f, 3, 0, 0, 3, 1 + r.i(100)); }
    void latch(float f) {
        int k = r.i(3); if (k == 0) { lv(SH_BOX, f, f, 100, 100, .16f, 0, 6, 22, 9, EG_CHAMFER, MB, C_ALT, 3); lv(SH_BOX, f, f, 66, 66, .12f, 0, 4, 2, 4, EG_STEP, MB, C_RECESS); lv(SH_WEDGE, f, f + 4, 48, 50, .5f, .4f, 2, 18, 6, EG_CHAMFER, MB, C_ALT); }
        else if (k == 1) { lv(SH_PILL, f, f, 98, 98, 0, 0, 0, 22, 9, EG_ROUND, MB, C_ALT, 3); lv(SH_PILL, f, f, 72, 72, 0, 0, 0, 4, 4, EG_STEP, MB, C_RECESS); lv(SH_CROSS, f, f, 64, 64, .28f, .28f, 4, 17, 6, EG_CHAMFER, MB, C_ALT, 0, 45); screw(f, f, 9, MB); }
        else { lv(SH_BOX, f, f, 102, 102, .1f, 0, 14, 24, 14, EG_ROUND, MB, C_DARK, 3); rel(SH_BOX, f - 24, f, 7, 84, 0, 0, 0, -6, 2, EG_STEP, MB, C_RECESS); rel(SH_BOX, f + 24, f, 7, 84, 0, 0, 0, -6, 2, EG_STEP, MB, C_RECESS); }
    }
    void straps() {
        const float f = 72, wd = r.range(112, 148), hz = wd * .36f; int k = r.i(6); groove(true, 0, 5); groove(false, 0, 5); lv(SH_BOX, 512, 512, 904, 904, .3f, 0, 6, -16, 24, EG_CHAMFER, 0, C_PLATE); float sx1 = 0, sy1 = 0, sx2 = 0, sy2 = 0;
        if (k == 0) {   // X with a hub
            beam(290, 290, 640, wd, 45, MB); strip(276, 276, 210, hz, 45, MB); lv(SH_BOX, 512, 512, 270, 270, .4f, 0, 5, 26, 10, EG_CHAMFER, 0, C_PLATE, 3); lv(SH_BOX, 512, 512, 196, 196, 0, 0, 44, 0, 8, EG_CHAMFER, 0, C_DARK, 2); ins(IK_FAN, 512, 512, 156, 156, 7, 78, 8, 26, 0); louver(512, 150, 220, 50, 0, MY); bump(430, 262, 110, 45, MB); louver(146, 512, 240, 50, 90, MX); bump(262, 420, 110, 45, MB); sx1 = 512; sy1 = 262; sx2 = 262; sy2 = 512;
        } else if (k == 1) {   // eight-sided ring
            beam(512, 158, 320, wd, 0, MY); beam(158, 512, 320, wd, 90, MX); beam(262, 262, 430, wd, 135, MB); strap(262, 262, wd, 135, MB); strip(512, 158, 250, hz, 0, MY); slot(158, 512, 180, 22, 90, MX); louver(282, 512, 210, 52, 90, MX); patch(540, 512, 250, 210); bump(512, 330, 150, 0, MY); sx1 = 512; sy1 = 512; sx2 = 620; sy2 = 660;
        } else if (k == 2) {   // one diagonal
            beam(290, 290, 640, wd, 45, 0); beam(734, 734, 640, wd, 45, 0); strap(512, 512, wd, 45, 0, 120); slot(360, 360, 120, 26, 45, 0); slot(664, 664, 120, 26, 45, 0); strip(590, 150, 430, 46, 0, 0); strip(434, 874, 430, 46, 0, 0); louver(836, 440, 300, 92, 90, 0); louver(188, 584, 300, 92, 90, 0); patch(640, 330, 190, 170); patch(384, 694, 190, 170); bump(560, 236, 120, 0, 0); bump(464, 788, 120, 0, 0); sx1 = 640; sy1 = 330; sx2 = 384; sy2 = 694;
        } else if (k == 3) {   // Y
            beam(290, 290, 640, wd, 45, MX); beam(512, 740, 470, wd, 90, 0); strip(512, 146, 420, 46, 0, 0); louver(400, 246, 180, 46, 45, MX); strap(512, 730, wd, 90, 0, 90); strap(250, 250, wd, 45, MX); lv(SH_BOX, 512, 520, wd * 1.5f, wd * 1.5f, .58f, 0, 4, 27, 9, EG_CHAMFER, 0, C_PLATE, 3); screws(512, 520, wd * 1.05f, wd * 1.05f, 6, 0); strip(290, 880, 250, 46, 0, MX); patch(250, 640, 210, 190); patch(774, 640, 210, 190); bump(130, 560, 160, 90, MX); sx1 = 250; sy1 = 640; sx2 = 774; sy2 = 640;
        } else if (k == 4) {   // K
            beam(290, 290, 640, wd, 45, MY); beam(740, 512, 470, wd, 0, 0); strap(700, 512, wd, 0, 0, 96); strap(262, 262, wd, 45, MY); lv(SH_BOX, 512, 512, wd * 1.5f, wd * 1.5f, .58f, 0, 4, 27, 9, EG_CHAMFER, 0, C_PLATE, 3); screws(512, 512, wd * 1.05f, wd * 1.05f, 6, 0); strip(650, 146, 380, 46, 0, MY); louver(720, 664, 360, 64, 0, 0); patch(700, 300, 240, 170); louver(136, 512, 230, 56, 90, 0); bump(262, 512, 150, 90, 0); bump(700, 790, 200, 0, 0); sx1 = 700; sy1 = 279; sx2 = 700; sy2 = 350;
        } else {   // H
            beam(250, 512, 860, wd, 90, MX); beam(512, 512, 420, wd, 0, 0); strap(512, 512, wd, 0, 0, 110); strap(250, 290, wd, 90, MB); strip(250, 512, 210, hz, 90, MX); strip(512, 146, 330, 46, 0, MY); louver(512, 250, 260, 64, 0, MY); patch(512, 360, 270, 120); patch(512, 668, 270, 120); bump(126, 512, 220, 90, MX); sx1 = 512; sy1 = 668; sx2 = 512; sy2 = 360;
        }
        latch(f); bump(512, 29, 150, 0, MY); bump(300, 29, 80, 0, MB); bump(29, 512, 150, 90, MX); if (k >= 4 || on(.75f)) symbol(sx1, sy1, k == 0 ? 100 : k == 4 ? 104 : k == 5 ? 78 : 118, pickOf(r, { FI_PAINT, FI_PAINT, FI_ENGRAVE }), C_INK); if (k != 0 && on(.7f)) text(code().c_str(), sx2, sy2, 130, 26, C_INK, FA_CHAMFER, .5f);
    }

    // ---- equipment that fills any rectangle, for the panel walls
    struct Cell { float x, y, w, h; }; int ink = C_INK, lastScreen = -1; bool con = false;
    void split(std::vector<Cell>& o, Cell c, float most, float least) {
        float area = c.w * c.h; bool v = c.w > c.h * 1.3f ? true : c.h > c.w * 1.3f ? false : r.chance(.5f); float L = v ? c.w : c.h; if (L < 256 || area <= least || (area <= most && r.chance(.5f))) { o.push_back(c); return; }
        float q = clampf(roundf(L * pickOf(r, { 34, 42, 50, 62 }) / 6400) * 64, 128, L - 128); Cell a = c, b = c; if (v) { a.w = q; b.x += q; b.w -= q; } else { a.h = q; b.y += q; b.h -= q; } split(o, a, most, least); split(o, b, most, least);
    }
    void screen(float x, float y, float w, float h) {
        lv(SH_BOX, x, y, w, h, .22f, 0, 5, 13, 9, EG_CHAMFER, 0, C_DARK, 3); float iw = w - 34, ih = h - 34; bool wave = r.chance(.4f); Elem s = mk(ET_INSET, wave ? IK_SCREEN : IK_FLAT, x, y, iw, ih); s.count = std::max(4, (int)(iw / 34)); s.corner = 14; s.rim = 4; s.depth = 7; s.color = wave ? C_GLOW : C_RECESS; put(s, 0); int hot = r.chance(.25f) ? C_ACCENT : C_GLOW;
        auto g = [&](int kind, float gx, float gy, float gw, float gh, int n = 0) { Elem e = mk(ET_SYMBOL, kind, gx, gy, gw, gh); if (n) e.count = n; e.finish = FI_GLOW; e.depth = 0; e.color = hot; e.weight = .25f; put(e, 0); };
        if (!wave) { float m = std::min(iw * .5f, ih * .62f); int k = r.i(5); if (k == lastScreen) k = (k + 1) % 5; lastScreen = k; g(k == 0 ? SY_GLOBE : k == 1 ? SY_WARPGRID : k == 2 ? SY_CELLS : k == 3 ? SY_ORBITS : SY_FUNNEL, x - iw * .19f, y, m, m); if (iw > 130) { g(SY_LOADBAR, x + iw * .26f, y - ih * .16f, iw * .3f, 12); g(SY_WAVES, x + iw * .26f, y + ih * .06f, iw * .3f, ih * .16f, 3); g(SY_BARCODE, x + iw * .26f, y + ih * .27f, iw * .3f, ih * .1f, 12); } }
        if (iw > 110) { Elem e = mk(ET_TEXT, 0, x + iw * .26f, wave ? y + ih * .37f : y - ih * .33f, 9, 9); snprintf(e.text, sizeof e.text, "%s", sfSerial(r).c_str()); e.face = FA_ORBIT; e.weight = .35f; e.h = std::min(16.f, ih * .12f); e.w = e.h * textAspect(e.text, e.face, e.weight, 0) * 1.1f; e.finish = FI_GLOW; e.depth = 0; e.color = hot; put(e, 0); }
    }
    void part(float x, float y, float w, float h) {
        const float m = std::min(w, h); int k = con ? pickOf(r, { 2, 3, 3, 4, 5, 7, 8, 8, 9, 9 }) : pickOf(r, { 0, 0, 1, 2, 2, 3, 4, 5, 5, 6, 7, 9, 10, 10 }); if (k == 8 && (w < 120 || h < 84)) k = 9; if (k == 6 && m < 84) k = 1; if (k == 9 && h > 170) k = con ? 3 : 2; int tone = r.chance(.3f) ? C_ALT : r.chance(.2f) ? C_DARK : -1;
        switch (k) {
        case 0: { bool v = r.chance(.5f); lv(SH_BOX, x, y, w, h, .1f, 0, 3, 13, 5, EG_CHAMFER, 0, tone, 2); ins(v ? IK_RIBS : IK_SLATS, x, y, w - 28, h - 28, std::max(4, (int)((v ? w : h) / 15)), 4, 4, 16, 0); screws(x, y, w - 6, h - 6, 3.5f, 0); break; }
        case 1: ins(r.chance(.5f) ? IK_HOLES : IK_GRATE, x, y, w * .86f, h * .8f, std::max(4, (int)(w / 15)), 0, 0, 12, 0, 0, -1, .4f); break;
        case 2: { int n = std::max(2, std::min(5, (int)(h / 46))); float p = h / n; for (int i = 0; i < n; i++) { float yy = y + (i - (n - 1) * .5f) * p; lv(SH_BOX, x, yy, w, p - 9, .2f, 0, 3, 14, 5, EG_CHAMFER, 0, tone, 2.5f); if (i % 2 == 0 || w < 150) slot(x, yy, w * .3f, 8, 0, 0); else { slot(x - w * .3f, yy, w * .16f, 8, 0, 0); block(x + w * .34f, yy, 12, 12, C_ACCENT, 0, 2); } } break; }
        case 3: { int cx = std::max(2, std::min(5, (int)(w / 40))), cy = std::max(1, std::min(4, (int)(h / 40))); lv(SH_BOX, x, y, w, h, .1f, 0, 4, 2, 4, EG_STEP, 0, C_DARK, 0); float pw = (w - 12) / cx, ph = (h - 12) / cy; int hot = r.i(cx * cy * 2); for (int j = 0; j < cy; j++) for (int i = 0; i < cx; i++) lv(SH_BOX, x + (i - (cx - 1) * .5f) * pw, y + (j - (cy - 1) * .5f) * ph, pw - 9, ph - 9, .2f, 0, 3, 11, 5, EG_CHAMFER, 0, j * cx + i == hot ? C_ACCENT : con && r.chance(.12f) ? C_ACCENT2 : tone == C_DARK ? C_ALT : tone); break; }
        case 4: { lv(SH_BOX, x, y, w, h, .18f, 0, 4, -30, 7, EG_STEP, 0, C_RECESS, 3); if (w > h) { float d = std::min(64.f, h * .42f); ins(IK_ROLL, x, y - h * .22f, w * .84f, d, 1, 8, 0, 24, 0); ins(IK_ROLL, x, y + h * .22f, w * .84f, d, 1, 8, 0, 24, 0); } else { float d = std::min(64.f, w * .42f); ins(IK_ROLL, x - w * .22f, y, h * .84f, d, 1, 8, 0, 24, 0, 90); ins(IK_ROLL, x + w * .22f, y, h * .84f, d, 1, 8, 0, 24, 0, 90); } lv(SH_BOX, x, y, w > h ? 34.f : w, w > h ? h : 34.f, 0, 0, 2, 12, 5, EG_CHAMFER, 0, -1, 2); break; }
        case 5: { lv(SH_BOX, x, y, w, h, .14f, 0, 4, 14, 6, EG_CHAMFER, 0, tone, 2.5f); cut(SH_BOX, x, y, w - 26, h - 26, .12f, 0, 3, 0, 0, 2); screws(x, y, w - 8, h - 8, 4, 0); int in = tone == C_DARK ? C_GLOW : ink; if (m > 80 && !acid && on(.7f)) symbol(x, y, m * .5f, pickOf(r, { FI_PAINT, FI_ENGRAVE }), in); else if (m > 70 && on(.6f)) caution(x, y, std::min(w * .6f, 84.f)); else if (on(.7f)) text(code().c_str(), x, y, w * .6f, std::min(24.f, h * .3f), in, FA_CHAMFER, .6f); break; }
        case 6: lv(SH_PILL, x, y, m, m, 0, 0, 0, 15, 8, EG_ROUND, 0, tone, 3); ins(IK_FAN, x, y, m * .8f, m * .8f, 7, m * .4f, 4, 24, 0); break;
        case 7: { bool v = h > w; float l = v ? h : w, d = v ? w : h; lv(SH_BOX, x, y, l * .94f, std::min(d * .7f, 74.f), .4f, 0, 4, -14, 7, EG_CHAMFER, 0, C_DARK, 2.5f, v ? 90.f : 0.f); lv(SH_WAIST, x, y, l * .8f, std::min(d * .42f, 40.f), .7f, .5f, 3, 14, 7, EG_ROUND, 0, C_ALT, 2, v ? 90.f : 0.f); break; }
        case 8: screen(x, y, w, h); break;
        case 9: { int n = std::max(1, std::min(4, (int)(w / 58))); float p = w / n, q = std::min(p, h) * .66f; for (int i = 0; i < n; i++) { float xx = x + (i - (n - 1) * .5f) * p; lv(SH_PILL, xx, y, q, q, 0, 0, 0, 2, 4, EG_STEP, 0, C_DARK, 2); lv(SH_PILL, xx, y, q * .74f, q * .74f, 0, 0, 0, 19, 6, EG_ROUND, 0, i == 1 && con ? C_ACCENT : C_ALT); rel(SH_BOX, xx, y - q * .2f, 4, q * .28f, 0, 0, 0, -4, 2, EG_STEP, 0, C_RECESS); if (h > q + 34) block(xx, y + q * .5f + 12, q * .5f, 4, ink, 0, 1); } break; }
        default: { lv(SH_CYBER, x, y, w, h, .5f, .7f, 3, 15, 6, EG_CHAMFER, 0, tone, 3, 0, 1 + r.i(100)); hatch(x - w * .16f, y - h * .2f, w * .3f, std::min(24.f, h * .16f), 5, 0); slot(x + w * .24f, y, h * .4f, 9, 90, 0); lv(SH_BOX, x - w * .1f, y + h * .18f, w * .42f, h * .28f, .2f, 0, 3, 7, 4, EG_CHAMFER, 0, C_ALT, 2); break; }
        }
    }
    void equip(float x, float y, float w, float h) {
        if (w < 44 || h < 40) return; float a = w / h; if (a < 1.75f && a > .6f && std::max(w, h) < 330) { part(x, y, w, h); return; } bool v = a > 1; float L = v ? w : h; int n = L > 420 && r.chance(.5f) ? 3 : 2; float at = -L / 2, left = L;
        for (int i = 0; i < n; i++) { float s = i == n - 1 ? left : left / (n - i) * r.range(.75f, 1.25f), c = at + s / 2; if (v) equip(x + c, y, s - 12, h); else equip(x, y + c, w, s - 12); at += s; left -= s; }
    }
    void cabinet(const Cell& c) {
        float x = c.x + c.w / 2, y = c.y + c.h / 2, m = std::min(c.w, c.h); int tone = r.chance(.72f) ? C_PLATE : r.chance(.6f) ? C_ALT : C_DARK; ink = tone == C_DARK ? C_GLOW : C_INK;
        lv(SH_BOX, x, y, c.w - 8, c.h - 8, 16 / m, 0, 3, 2, 6, EG_CHAMFER, 0, C_PLATE, 0); lv(SH_BOX, x, y, c.w - 38, c.h - 34, 18 / m, 0, 4, 8, 4, EG_CHAMFER, 0, tone, 3);
        for (float q : { -.27f, .27f }) { notch(x + q * c.w, c.y + 12, 34, 8, 0); notch(x + q * c.w, c.y + c.h - 12, 34, 8, 0); if (c.h > 190) { lv(SH_BOX, c.x + 19, y + q * c.h, 22, 34, .2f, 0, 2, 13, 4, EG_CHAMFER, 0, C_DARK, 1.5f); lv(SH_BOX, c.x + c.w - 19, y + q * c.h, 22, 34, .2f, 0, 2, 13, 4, EG_CHAMFER, 0, C_DARK, 1.5f); } }
        equip(x, y, c.w - 70, c.h - 64);
    }
    void lockers() { lv(SH_BOX, 512, 512, 1024, 1024, 0, 0, 0, -14, 1, EG_CHAMFER, 0, C_RECESS); std::vector<Cell> o; split(o, { 0, 0, 1024, 1024 }, 170000, 50000); float ox = t.tileX ? 64.f * r.i(16) : 0, oy = t.tileY ? 64.f * r.i(16) : 0; for (auto& c : o) { c.x += ox; c.y += oy; cabinet(c); } }
    void console() {
        con = true; lv(SH_BOX, 512, 512, 1024, 1024, 0, 0, 0, -14, 1, EG_CHAMFER, 0, C_RECESS); int n = pickOf(r, { 2, 2, 3 }); float cw = 1024.f / n, y = 0; for (int i = 0; i < n; i++) { Cell c = { i * cw, y, cw, 400 }; float x = c.x + cw / 2; ink = C_INK; lv(SH_BOX, x, 200, cw - 8, 392, .06f, 0, 3, 4, 7, EG_CHAMFER, 0, C_PLATE); lv(SH_SHOULDER, x, 200, cw - 40, 360, .6f, .84f, 4, 10, 7, EG_CHAMFER, 0, i & 1 ? C_ALT : C_PLATE, 3); screen(x, 178, cw - 96, 236); for (int j = 0; j < 5; j++) lv(SH_BOX, x + (j - 2) * 44.f, 336, 32, 22, .2f, 0, 3, 17, 5, EG_CHAMFER, 0, j == 3 ? C_ACCENT : j == 0 ? C_ACCENT2 : C_DARK, 2); screws(x, 200, cw - 66, 300, 5, 0); }
        y = 400; { lv(SH_BOX, 512, y + 26, 1024, 48, 0, 0, 0, 17, 12, EG_ROUND, 0, C_ALT, 3); for (int i = 0; i < 4; i++) block(128 + i * 256.f, y + 26, 120, 16, i & 1 ? C_GLOW : C_ACCENT, 0, 3, FI_GLOW); y += 52; } n = 3 + r.i(2); cw = 1024.f / n; for (int i = 0; i < n; i++) cabinet({ i * cw, y, cw, 220 }); y += 220; con = r.chance(.4f); n = 2 + r.i(2); cw = 1024.f / n; for (int i = 0; i < n; i++) cabinet({ i * cw, y, cw, 1024 - y });
    }

    // ---- exposed: posts and beams with pipes, braces and machines in the bays behind them
    void pipe(float x, float y, float len, float off, float rad, float rot, float level, int color, int route = 1, float at = .5f, bool flip = false) { float hh = off + 2 * rad; lv(SH_PIPE, x, y, len, hh, 2 * rad / std::min(len, hh), at, rad * 2.2f, level, rad, EG_ROUND, 0, color, 2, rot, route); t.el.back().flip = flip; }
    void collar(float x, float y, float rad, float rot, float level) { lv(SH_BOX, x, y, 26, 2 * rad + 14, .3f, 0, 3, level + 4, rad * .5f, EG_ROUND, 0, C_DARK, 2, rot); }
    void bay(float x, float y, float w, float h) {
        const float F = -44; int k = r.i(6), pc = pickOf(r, { C_PLATE, C_ALT }); bool tall = h > w; if (r.chance(.5f)) { lv(SH_BOX, x, y, w - 30, h - 30, .1f, 0, 6, F + 10, 7, EG_CHAMFER, 0, C_DARK, 2); ins(IK_GRATE, x, y, w - 70, h - 70, std::max(4, (int)(w / 34)), 0, 0, 8, 0, 0, -1, .4f); }
        auto top = [&](float rad) { return std::min(4.f, F + rad * 2); };
        if (k <= 1) {   // a bundle, some with a jog in the middle
            float L = (tall ? h : w) + 24, B = (tall ? w : h) - 24, at = 0, rot = tall ? 90.f : 0.f, off = r.chance(.55f) ? std::min(B * .25f, 70.f) : 0, room = B - off; float bend = r.range(.35f, .65f); bool flip = r.chance(.5f); while (at < room - 26) { float rad = std::min(pickOf(r, { 9, 12, 17, 24, 32 }) * 1.f, (room - at) / 2); float c = -B / 2 + at + rad + off / 2, X = tall ? x + c : x + 0, Y = tall ? y : y + c; pipe(X, Y, L, off, rad, rot, top(rad), rad > 20 ? pc : pickOf(r, { C_ALT, C_DARK, C_PLATE }), 1, bend, flip); if (rad > 14) for (float q : { -.36f, .36f }) { float side = (q < 0) != (flip != tall) ? -off / 2 : off / 2; if (tall) collar(X + side, y + q * L, rad, rot, top(rad)); else collar(x + q * L, Y + side, rad, rot, top(rad)); } at += rad * 2 + r.range(5, 16); }
        } else if (k == 2) {   // braces in front of a pipe
            float rad = 26; pipe(x + w * .2f, y, h + 24, 0, rad, 90, top(rad), pc); pipe(x - w * .1f, y, h + 24, 0, 12, 90, top(12), C_DARK); float a = atan2f(h, w) * 180 / PI, L = std::min(1000.f, len2(w, h)); if (tall && h > w * 1.6f) { a = atan2f(h / 2, w) * 180 / PI; L = len2(w, h / 2); for (float q : { -.25f, .25f }) lv(SH_BOX, x, y + q * h, L, 34, 0, 0, 2, 2, 7, EG_CHAMFER, 0, C_PLATE, 2, q < 0 ? a : 360 - a); lv(SH_BOX, x, y, w + 10, 30, 0, 0, 0, 2, 6, EG_CHAMFER, 0, C_PLATE, 2); lv(SH_BOX, x + w / 2 - 26, y, 76, 92, .4f, 0, 3, 6, 6, EG_CHAMFER, 0, C_ALT, 2); screw(x + w / 2 - 32, y - 22, 6, 0); screw(x + w / 2 - 32, y + 22, 6, 0); } else { lv(SH_BOX, x, y, L, 34, 0, 0, 2, 0, 7, EG_CHAMFER, 0, C_PLATE, 2, a); lv(SH_BOX, x, y, L, 34, 0, 0, 2, 2, 7, EG_CHAMFER, 0, C_PLATE, 2, -a); lv(SH_BOX, x, y, 86, 86, .5f, 0, 3, 7, 6, EG_CHAMFER, 0, C_ALT, 2); screw(x, y, 9, 0); }
        } else if (k == 3) {   // a machine fed by an elbow
            float m = std::min(w, h), rad = std::min(30.f, m * .11f), cx = x + w * .2f, cy = y + h * .2f, bw = std::min(w * .5f, 240.f), bh = std::min(h * .5f, 220.f); float x0 = x - w / 2 - 12, y0 = y - h * .28f, ew = cx - x0 + rad, eh = cy - y0; pipe(x0 + ew / 2, y0 + eh / 2 - rad / 2, ew, std::max(1.f, eh - rad), rad, 0, top(rad), pc, 3); collar(x0 + ew * .4f, y0, rad, 0, top(rad)); pipe(x - w * .3f, y, h + 24, 0, 14, 90, top(14), C_DARK); lv(SH_CYBER, cx, cy, bw, bh, .4f, .5f, 4, 2, 9, EG_CHAMFER, 0, C_ALT, 3, 0, 1 + r.i(100)); float q = std::min(bw, bh) * .56f; lv(SH_PILL, cx, cy, q, q, 0, 0, 0, 13, 8, EG_ROUND, 0, C_PLATE, 3); lv(SH_PILL, cx, cy, q * .5f, q * .5f, 0, 0, 0, 5, 5, EG_CHAMFER, 0, C_DARK); { Elem e = mk(ET_BOLTS, BK_RING, cx, cy, q * .84f, q * .84f); e.count = 8; e.rim = 4; put(e, 0); } screws(cx, cy, bw - 16, bh - 16, 5, 0);
        } else if (k == 4) { ink = C_INK; lv(SH_BOX, x, y, w - 8, h - 8, .12f, 0, 4, 0, 7, EG_CHAMFER, 0, C_PLATE, 3); equip(x, y, w - 46, h - 46); }   // closed off
        else { int n = std::max(2, (int)(w / 96)); for (int i = 1; i < n; i++) { float X = x - w / 2 + i * w / n; lv(SH_BOX, X, y, 26, h + 20, 0, 0, 0, -12, 6, EG_CHAMFER, 0, C_ALT, 2); notch(X, y - h * .3f, 9, 20, 0); notch(X, y + h * .3f, 9, 20, 0); } float rad = r.range(10, 18); pipe(x, y - h * .12f, w + 24, std::min(h * .3f, 90.f), rad, 0, 2, C_DARK, 1, r.range(.3f, .7f), r.chance(.5f)); pipe(x, y + h * .06f, w + 24, std::min(h * .3f, 90.f), rad * .7f, 0, 0, pc, 1, r.range(.3f, .7f)); }
    }
    void exposed() {
        lv(SH_BOX, 512, 512, 1024, 1024, 0, 0, 0, -44, 1, EG_CHAMFER, 0, C_RECESS); float px[4] = { 0, r.range(300, 390), r.range(640, 730), 1024 }, pw = r.range(58, 82); float by[3][3]; int bn[3];
        for (int i = 0; i < 3; i++) { bn[i] = 2 + r.i(2); float o = r.range(0, 300); for (int j = 0; j < bn[i]; j++) by[i][j] = o + 1024.f * j / bn[i] + r.range(-50, 50); float x = (px[i] + px[i + 1]) / 2, w = px[i + 1] - px[i] - pw; for (int j = 0; j < bn[i]; j++) { float a = by[i][j], b = j + 1 < bn[i] ? by[i][j + 1] : by[i][0] + 1024; bay(x, (a + b) / 2, w, b - a - 50); } }
        for (int i = 0; i < 3; i++) for (int j = 0; j < bn[i]; j++) { float x = (px[i] + px[i + 1]) / 2, w = px[i + 1] - px[i] - pw, y = by[i][j]; int c = r.chance(.3f) ? C_ALT : C_PLATE; lv(SH_BOX, x, y, w + 20, 58, 0, 0, 0, 9, 7, EG_CHAMFER, 0, c, 3); for (float q : { -.36f, .36f }) { notch(x + q * w, y, 34, 10, 0); screw(x + q * w * .7f, y, 5, 0); } int k = r.i(4); if (k == 0) strip(x, y, w * .36f, 22, 0, 0); else if (k == 1) ins(IK_HOLES, x, y, w * .4f, 26, 14, 0, 0, 9, 0, 0, -1, .3f); else if (k == 2 && on(.8f)) text(code().c_str(), x, y, w * .36f, 22, C_INK, FA_CHAMFER, .6f); }
        for (int i = 0; i < 3; i++) { float x = px[i]; int c = i == 1 && r.chance(.5f) ? C_ALT : C_PLATE; lv(SH_BOX, x, 512, pw, 1024, 0, 0, 0, 16, 8, EG_CHAMFER, 0, c, 3); if (i) rel(SH_BOX, x, 512, pw * .4f, 1024, 0, 0, 0, -5, 4, EG_CHAMFER, 0); else groove(true, 0, 4); int n = 3; for (int j = 0; j < n; j++) { float y = 170 + j * 342.f + i * 60.f; lv(SH_BOX, x, y, pw + 20, 74, .24f, 0, 3, 23, 6, EG_CHAMFER, 0, r.chance(.4f) ? C_DARK : C_ALT, 3); screw(x, y - 20, 5, 0); screw(x, y + 20, 5, 0); notch(x - pw * .3f, y + 120, 8, 40, 0); notch(x + pw * .3f, y + 120, 8, 40, 0); } } groove(false, 0, 4);
    }

    // ---- interface: flat vector plates with thin line work, one bit pictures and strips of holo foil
    void ol(int kind, float x, float y, float w, float h, float A, float B, float round, int color, float width, int n = 3) { Elem e = mk(ET_SHAPE, kind, x, y, w, h); e.op = OP_LINE; e.weight = A; e.gap = B; e.corner = round; e.rim = width; e.depth = .8f; e.color = color; e.count = n; put(e, 0); }
    Elem sym(int kind, float x, float y, float w, float h, int color, int n = 0, int fin = FI_PAINT) { Elem e = mk(ET_SYMBOL, kind, x, y, w, h); if (n) e.count = n; e.color = color; e.finish = fin; return put(e, 0); }
    void vec(float x, float y, float w, float h, int col, bool dark) {   // one vector motif in a rectangle
        if (w < 50 || h < 36) return; float a = w / h, m = std::min(w, h); static const char* W[] = { "VOID", "ACID", "NULL", "#07", "FLUX", "SYNTH", "XENO", "#13", "ZERO", "HYPER", "WARP" };
        if (a > 2.1f) switch (r.i(6)) {
            case 0: sym(SY_SEGBAR, x, y, w * .94f, std::min(h * .6f, w * .16f), col, (int)(w / 22)); return; case 1: { float hh = std::min(h * .8f, w / 3); sym(SY_PINS, x, y, w * .94f, hh, col, std::max(3, (int)(w / hh * 1.4f))); return; }
            case 2: { int n = std::max(1, std::min(3, (int)(h / 40))); for (int i = 0; i < n; i++) block(x, y + (i - (n - 1) * .5f) * h / n, w * .9f, std::min(26.f, h / n * .6f), col, 0, 2, FI_HOLO); return; }
            case 3: text(sfWord(r).c_str(), x, y, w * .94f, std::min(h * .62f, 70.f), col, FA_WIDE, .55f); return; case 4: { Elem e = mk(ET_LINE, LK_ELBOW, x, y, w * .94f, std::min(h * .7f, 70.f)); e.rim = 4; e.color = col; put(e, 0); return; }
            default: { lv(SH_BOX, x, y, w * .9f, std::min(h * .7f, 78.f), .95f, 0, 2, -9, 5, EG_STEP, 0, dark ? C_PLATE : C_RECESS); ol(SH_BOX, x, y, w * .9f - 22, std::min(h * .7f, 78.f) - 22, .95f, 0, 2, dark ? C_RECESS : C_PLATE, 2.5f); return; } }
        if (a < .55f) { if (r.chance(.5f)) { Elem e = mk(ET_SYMBOL, SY_SEGBAR, x, y, h * .94f, std::min(w * .5f, h * .15f)); e.count = (int)(h / 22); e.color = col; e.rot = 90; put(e, 0); } else text(W[r.i(11)], x, y, h * .9f, w * .7f, col, FA_WIDE, .6f, 0, 270); return; }
        switch (r.i(8)) {
        case 0: case 1: { float ww = w * .94f, hh = h * .92f; bool inv = r.chance(.7f); block(x, y, ww, hh, inv ? C_RECESS : C_ALT, 0, 0); ol(SH_BOX, x, y, ww, hh, 0, 0, 0, col, 3); block(x - ww * .5f + ww * .16f, y - hh * .5f - 4, ww * .32f, 9, col, 0, 0); int k = pickOf(r, { SY_ORB, SY_SMOKE, SY_SMOKE, SY_CELLS, SY_FUNNEL, SY_FUNNEL }); float q = k == SY_ORB ? std::min(ww, hh) * .84f : 0; sym(k, x, y, q > 0 ? q : ww - 14, q > 0 ? q : hh - 14, inv ? C_GLOW : C_INK, k == SY_CELLS ? std::max(4, (int)(ww / 34)) : k == SY_FUNNEL ? 26 : (int)((q > 0 ? q : ww) / 3)); return; }
        case 2: case 3: text(W[r.i(11)], x, y, w * .94f, h * .92f, col, FA_TALL, .48f); if (r.chance(.4f)) t.el.back().finish = FI_HOLO; return;
        case 4: sym(pickOf(r, { SY_RINGS, SY_RINGS, SY_TARGET, SY_DIAL, SY_GLOBE, SY_ORBITS }), x, y, m * .82f, m * .82f, col); for (float q : { -1.f, 1.f }) if (w > m * 1.2f) sym(SY_PLUSES, x + q * w * .45f, y, 18, 90, col, 1); return;
        case 5: sym(SY_CIRCUIT, x, y, w * .9f, h * .84f, col, 4 + r.i(5)); return;
        case 6: { float q = m * .9f; block(x, y, q, q, col, 0, q * .16f, FI_HOLO); ol(SH_BOX, x, y, q - 24, q - 24, .3f, 0, 2, C_RECESS, 3); int k = pickOf(r, { SY_GLOBE, SY_SMILEY, SY_SIGIL, SY_WINGS, SY_THORNBALL, SY_BUTTERFLY }); float as = SYM[k].aspect, sw = q * .56f; sym(k, x, y, as > 1 ? sw : sw * as, as > 1 ? sw / as : sw, C_RECESS, k == SY_SIGIL || k == SY_WINGS ? 3 + r.i(60) : 0); return; }
        default: sym(SY_DOTGRID, x, y - h * .2f, w * .86f, h * .4f, col, std::max(4, (int)(w / 17))); sym(SY_LADDER, x, y + h * .27f, w * .86f, std::min(h * .3f, w * .28f), col, std::max(5, (int)(w / 20))); return;
        }
    }
    void vecs(float x, float y, float w, float h, int col, bool dark) { float a = w / h; if (std::max(w, h) < 190 || (std::max(w, h) < 420 && r.chance(.4f))) { vec(x, y, w, h, col, dark); return; } bool v = a > 1; float L = v ? w : h, q = L * pickOf(r, { 30, 38, 55, 66 }) / 100, g = 14; if (v) { vecs(x - L / 2 + q / 2, y, q - g, h, col, dark); vecs(x + q / 2, y, L - q - g, h, col, dark); } else { vecs(x, y - L / 2 + q / 2, w, q - g, col, dark); vecs(x, y + q / 2, w, L - q - g, col, dark); } }
    void interface_() {
        std::vector<Cell> o; split(o, { 0, 0, 1024, 1024 }, 400000, 130000); float ox = t.tileX ? 64.f * r.i(16) : 0, oy = t.tileY ? 64.f * r.i(16) : 0; int i = r.i(3);
        for (auto& c : o) {
            float x = c.x + ox + c.w / 2, y = c.y + oy + c.h / 2, w = c.w - 34, h = c.h - 34; int k = i++ % 3, tone = k == 0 ? C_RECESS : k == 1 ? C_PLATE : r.chance(.5f) ? C_ALT : C_DARK, n = 1 + r.i(100); bool dark = tone == C_RECESS || tone == C_DARK; int col = dark ? C_GLOW : C_INK; float A = clampf(150 / std::min(w, h), .2f, .6f);
            lv(SH_CYBER, x, y, w, h, A, .55f, 2, 7, 3, EG_CHAMFER, 0, tone, 4, 0, n); ol(SH_CYBER, x, y, w - 26, h - 26, A * .94f, .55f, 2, col, 2.2f, n); float in = clampf(std::min(w, h) * .32f, 26, 74); vecs(x, y, w - in * 1.35f, h - in * 1.3f, col, dark);
            if (std::min(w, h) > 230) { sym(SY_DOTGRID, x, y - h * .5f + 41, 70, 8, col, 9); sym(SY_PLUSES, x, y + h * .5f - 41, 16, 16, col, 1); }
        }
    }

    void trimPiece() {   // 1024 x 256 strip: a rail, a row of equipment, a lower rail
        unit(1024, 256); const int k = t.var % NPIECE, low = k == 5 ? 3 : r.i(4); lv(SH_BOX, 512, 128, 1024, 256, 0, 0, 0, 0, 1, EG_CHAMFER, 0, r.chance(.3f) ? C_ALT : C_PLATE); { Elem e = mk(ET_TRIM, TK_RIDGE, 0, 24 * sy, 64, 44 * sy); e.depth = 14; e.bevel = 10; e.color = C_PLATE; addEl(t, e); e.y = 233 * sy; e.h = 40 * sy; e.color = C_DARK; addEl(t, e); }
        const float c = 130; if (k != 5) for (int i = 0; i < 8; i++) slot(64 + i * 128.f, 24, 46, 11, 0, 0);
        switch (k) {
        case 0: row(RW_VENT, 50, 160); break; case 1: row(RW_HAZARD, 50, 160); break; case 2: row(RW_CABLES, 50, 160); break; case 3: row(RW_GLOW, 50, 160); break;
        case 4: {   // pipes in an open duct, held by brackets
            lv(SH_BOX, 512, c, 1024, 150, 0, 0, 0, -40, 6, EG_STEP, 0, C_RECESS); float y = 62; int n = r.chance(.5f) ? 3 : 4; for (int i = 0; i < n; i++) { float rad = (n == 3 ? 21 : 15) * r.range(.75f, 1.1f), p = 136.f / n; lv(SH_BOX, 512, y + (i + .5f) * p, 1024, 2 * rad, 0, 0, 0, -36 + rad * 1.9f, rad, EG_ROUND, 0, pickOf(r, { C_PLATE, C_ALT, C_ALT, C_DARK })); }
            int b = pickOf(r, { 2, 3, 4 }); for (int i = 0; i < b; i++) { float x = (i + .5f) * 1024 / b; lv(SH_BOX, x, c, 52, 158, .2f, 0, 3, 11, 7, EG_CHAMFER, 0, r.chance(.5f) ? C_DARK : C_ALT, 2); for (float q : { -56.f, 56.f }) screw(x, c + q, 6, 0); } break; }
        case 5: { float h = r.range(70, 120); lv(SH_BOX, 512, c, 1024, h, 0, 0, 0, r.chance(.5f) ? -9.f : 8.f, 9, EG_CHAMFER, 0, r.chance(.5f) ? C_ALT : C_PLATE); break; }   // nothing but its profile
        case 6: { ink = C_INK; int n = pickOf(r, { 4, 5, 6 }); float w = 1024.f / n; for (int i = 0; i < n; i++) { lv(SH_BOX, (i + .5f) * w, c, w - 10, 150, .1f, 0, 3, 4, 6, EG_CHAMFER, 0, -1, 2); part((i + .5f) * w, c, w - 52, 112); } break; }
        default: { int n = pickOf(r, { 4, 5 }); float w = 1024.f / n; for (int i = 0; i < n; i++) { lv(SH_BOX, (i + .5f) * w, c, w - 34, 122, .22f, 0, 4, 8, 7, EG_CHAMFER, 0, r.chance(.3f) ? C_ALT : -1, 2); louver((i + .5f) * w, c, w - 74, 74, 0, 0); screw(i * w, c, 7, 0, true); } break; }
        }
        groove(false, 212, 5); if (low == 0) hazard(512, 233, 940, 16, pickOf(r, { C_ACCENT, C_GLOW }), 0); else if (low == 1) for (int i = 0; i < 8; i++) block(64 + i * 128.f, 233, 84, 10, C_GLOW, 0, 4, FI_GLOW); else if (low == 2) for (int i = 0; i < 16; i++) screw(32 + i * 64.f, 233, 5, 0); groove(true, 0, 5);
    }
    void pillarPiece() {   // 256 x 1024
        unit(256, 1024); { Elem e = mk(ET_TRIM, TK_RIDGE, 20 * sx, 0, 64, 36 * sx); e.vert = true; e.depth = 14; e.bevel = 10; e.color = C_PLATE; addEl(t, e); e.x = 236 * sx; addEl(t, e); } const int kind = t.var % NPIECE;
        if (kind == 3) {   // pipes running up an open shaft
            lv(SH_BOX, 128, 512, 172, 1024, 0, 0, 0, -40, 6, EG_STEP, 0, C_RECESS); int n = r.chance(.5f) ? 2 : 3; for (int i = 0; i < n; i++) { float rad = 80.f / n * r.range(.72f, .95f); lv(SH_BOX, 128 + (i - (n - 1) * .5f) * 164 / n, 512, 2 * rad, 1024, 0, 0, 0, std::min(12.f, -37 + rad * 1.7f), rad, EG_ROUND, 0, pickOf(r, { C_PLATE, C_ALT, C_ALT, C_DARK })); }
            int b = pickOf(r, { 2, 3, 4 }); for (int i = 0; i < b; i++) { float y = (i + .5f) * 1024 / b; lv(SH_BOX, 128, y, 186, 62, .24f, 0, 3, 22, 7, EG_CHAMFER, 0, C_DARK, 2); screw(128 - 66, y, 6, MX); } return;
        }
        if (kind == 4) {   // lattice mast
            lv(SH_BOX, 128, 512, 172, 1024, 0, 0, 0, -36, 6, EG_STEP, 0, C_RECESS); int n = pickOf(r, { 4, 5, 6 }); float h = 1024.f / n, a = atan2f(h - 20, 164) * 180 / PI, l = len2(h - 20, 164); bool x = r.chance(.5f);
            for (int i = 0; i < n; i++) { float y = (i + .5f) * h; lv(SH_BOX, 128, y, l, 26, 0, 0, 2, -4, 6, EG_CHAMFER, 0, C_ALT, 0, i & 1 && !x ? 180 - a : a); if (x) lv(SH_BOX, 128, y, l, 26, 0, 0, 2, -1, 6, EG_CHAMFER, 0, C_ALT, 0, 180 - a); } for (int i = 0; i < n; i++) { lv(SH_BOX, 128, i * h, 176, 34, .2f, 0, 2, 7, 6, EG_CHAMFER, 0, -1, 2); screw(128 - 66, i * h, 5, MX); } return;
        }
        if (kind == 5) { lv(SH_BOX, 128, 512, r.range(90, 140), 1024, 0, 0, 0, r.chance(.5f) ? 9.f : -10.f, 9, EG_CHAMFER, 0, r.chance(.6f) ? C_ALT : C_PLATE); groove(false, 0, 5); return; }   // clean
        if (kind == 6) {   // a stack of blocks
            int n = pickOf(r, { 3, 4, 5 }); float h = 1024.f / n; int hot = r.i(n); for (int i = 0; i < n; i++) { float y = (i + .5f) * h; lv(SH_BOX, 128, y, 184, h - 14, .24f, 0, 4, 12, 9, EG_CHAMFER, 0, i & 1 ? C_ALT : C_PLATE, 3); lv(SH_BOX, 128, y, 118, h - 84, .3f, 0, 4, -2, 6, EG_CHAMFER, 0, C_DARK); screws(128, y, 160, h - 38, 6, 0); if (i == hot) block(128, y, 14, h - 140, C_GLOW, 0, 6, FI_GLOW); else slot(128, y, h * .34f, 14, 90, 0); } return;
        }
        if (kind == 7) { ink = C_INK; int n = pickOf(r, { 4, 5 }); float h = 1024.f / n; lv(SH_BOX, 128, 512, 178, 1024, 0, 0, 0, 3, 5, EG_CHAMFER, 0, C_ALT); for (int i = 0; i < n; i++) { lv(SH_BOX, 128, (i + .5f) * h, 164, h - 12, .1f, 0, 3, 9, 5, EG_CHAMFER, 0, C_PLATE, 2); part(128, (i + .5f) * h, 126, h - 54); } return; }
        int dark = r.chance(.6f) ? C_DARK : C_ALT;
        lv(SH_SHOULDER, 128, 512, 1024, 168, .52f, .62f, 4, 12, 8, EG_CHAMFER, 0, dark, 3, 90); cut(SH_SHOULDER, 128, 512, 1024, 132, .5f, .54f, 3, 0, 90); lv(SH_BOX, 128, 512, 92, 330, .3f, 0, 4, 3, 7, EG_CHAMFER, 0, C_PLATE, 2); const int k = kind;
        if (k == 0) ins(IK_LIGHT, 128, 512, 34, 270, 1, 17, 6, 9, 0); else if (k == 1) ins(IK_SLATS, 128, 512, 66, 280, 14, 6, 4, 12, 0); else { ins(IK_ROLL, 128, 512, 260, 60, 1, 10, 0, 22, 0, 90); }
        lv(SH_BOX, 128, 0, 160, 90, .4f, 0, 4, 18, 8, EG_CHAMFER, 0, -1, 3); hazard(128, 0, 110, 22, C_ACCENT, 0); lv(SH_BOX, 128, 160, 60, 110, .3f, 0, 3, 4, 6, EG_CHAMFER, MY, C_RECESS); ins(IK_FINS, 128, 160, 50, 96, 5, 2, 0, 12, MY); screws(128, 160, 84, 150, 5, MY); slot(68, 330, 90, 12, 90, MB); if (on(.7f)) text(code().c_str(), 128, 512 + 206, 86, 18, C_INK, FA_CHAMFER, .7f);
    }
    void lightPiece() {   // 512 x 512
        unit(512, 512); lv(SH_BOX, 256, 256, 484, 484, .3f, 0, 4, 10, 8, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 0, 0, 120, 120, .5f, 0, 3, 16, 7, EG_CHAMFER, 0, C_ALT, 2); screw(0, 0, 9, 0); slot(74, 74, 40, 11, 315, MB); const int k = t.var % NPIECE; lv(SH_BOX, 256, 256, 404, 404, .26f, 0, 4, 0, 8, EG_CHAMFER, 0, C_DARK, 0);
        if (k == 0) for (int i = 0; i < 3; i++) ins(IK_LIGHT, 256, 256 + (i - 1) * 116.f, 340, 78, 1, 39, 8, 12, 0); else if (k == 1) { ins(IK_LIGHT, 256, 256, 356, 356, 4, 40, 10, 14, 0); lv(SH_BOX, 256, 256, 380, 30, .5f, 0, 2, 9, 6, EG_CHAMFER, 0, -1, 2); }
        else if (k == 3) { bool v = r.chance(.5f); ins(IK_LIGHT, 256, 256, 350, 96, 1, 48, 12, 14, 0, v ? 90.f : 0.f); for (float q : { 124.f }) for (int i = 0; i < 3; i++) slot(v ? 256 - q : 160 + i * 96.f, v ? 160 + i * 96.f : 256 - q, 60, 14, v ? 90.f : 0.f, v ? MX : MY); }
        else if (k == 4) { ins(IK_LIGHT, 256, 256, 360, 84, 1, 10, 9, 14, 0); ins(IK_LIGHT, 256, 256, 360, 84, 1, 10, 9, 14, 0, 90); lv(SH_BOX, 256, 256, 124, 124, .5f, 0, 3, 12, 8, EG_CHAMFER, 0, -1, 2); screw(256, 256, 12, 0); screw(116, 116, 7, MB); }
        else if (k == 5) { ins(IK_LIGHT, 164, 164, 150, 150, 1, r.chance(.5f) ? 24.f : 75.f, 9, 14, MB); lv(SH_BOX, 256, 256, 56, 56, 0, 0, 3, 10, 7, EG_CHAMFER, 0, C_ALT, 2, 45); }
        else if (k == 6) { ins(IK_LIGHT, 256, 256, 370, 370, 1, 185, 12, 14, 0); lv(SH_PILL, 256, 256, 236, 236, 0, 0, 0, 11, 12, EG_ROUND, 0, C_PLATE, 3); lv(SH_PILL, 256, 256, 150, 150, 0, 0, 0, 2, 8, EG_CHAMFER, 0, C_DARK); ins(IK_HOLES, 256, 256, 92, 92, 6, 0, 0, 10, 0); }
        else if (k == 7) { ins(IK_LIGHT, 256, 256, 360, 360, 1, 30, 10, 18, 0); bool v = r.chance(.5f); for (int i = 0; i < 5; i++) { float p = 256 + (i - 2) * 64.f; lv(SH_BOX, v ? p : 256, v ? 256 : p, 372, 20, 0, 0, 3, 9, 6, EG_CHAMFER, 0, C_ALT, 0, v ? 90.f : 0.f); } }
        else { ins(IK_LIGHT, 256, 256, 330, 330, 1, 165, 14, 14, 0); lv(SH_PILL, 256, 256, 130, 130, 0, 0, 0, 12, 14, EG_ROUND, 0, C_DARK, 2); }
        slot(256, 24, 90, 11, 0, MY); slot(24, 256, 90, 11, 90, MX);
    }

    // ---- walls to fill a level with. The plating comes from Tex::base alone, so all of a set's clean and almost clean walls are
    // the same along their edges and go next to each other in any order; whatever is added stays MARGIN away from the edge.
    enum { MARGIN = 98 };
    void seam(float x, float y, float len, bool vert) { rel(SH_BOX, x, y, len, 5, 0, 0, 0, -9, 2, EG_STEP, 0, C_RECESS, vert ? 90.f : 0.f); }
    std::vector<Cell> plating() {
        Rng b(t.base * 29u + 11); const int k = b.i(6), alt = b.i(3); const bool raised = b.chance(.6f); std::vector<Cell> o;
        switch (k) {
        case 0: o = { { 0, 0, 1024, 1024 } }; break;
        case 1: o = { { 0, 0, 1024, 512 }, { 0, 512, 1024, 512 } }; break;
        case 2: { float y = b.chance(.5f) ? 704.f : 640.f; o = { { 0, 0, 1024, y }, { 0, y, 1024, 1024 - y } }; break; }
        case 3: o = { { 0, 0, 512, 512 }, { 512, 0, 512, 512 }, { 0, 512, 512, 512 }, { 512, 512, 512, 512 } }; break;
        case 4: o = { { 0, 0, 1024, 512 }, { 512, 512, 1024, 512 } }; break;   // like bricks: the lower plate lies across the edge
        default: { float w = b.chance(.5f) ? 384.f : 320.f; o = { { 0, 0, w, 1024 }, { w, 0, 1024 - w, 1024 } }; break; }
        }
        for (size_t i = 0; i < o.size(); i++) { Cell& c = o[i]; bool second = alt == 0 && i == o.size() - 1 && o.size() > 1; if (raised || second) lv(SH_BOX, c.x + c.w / 2, c.y + c.h / 2, c.w - 16, c.h - 16, 40 / std::min(c.w, c.h), 0, 3, raised ? 3.f : 0.f, 5, EG_CHAMFER, 0, second ? C_ALT : -1); }
        groove(false, 0, 5); if (k == 1 || k == 3 || k == 4) groove(false, 512, 5); if (k == 2) groove(false, o[0].h, 5); if (k == 4) { seam(0, 256, 512, true); seam(512, 768, 512, true); } else groove(true, 0, 5); if (k == 3) groove(true, 512, 5); if (k == 5) groove(true, o[0].w, 5);
        if (k == 4) o.pop_back(); return o;
    }
    // a spot for something of at most w by h inside a plate; w and h become what fits there
    void place(const Cell& c, float& w, float& h, float& x, float& y) { float fw = c.w - 2 * MARGIN, fh = c.h - 2 * MARGIN; w = std::min(w, fw); h = std::min(h, fh); static const float P[4] = { 0, 0, -.42f, .42f }; x = c.x + c.w / 2 + P[r.i(4)] * (fw - w); y = c.y + c.h / 2 + P[r.i(4)] * (fh - h); }
    void detail(const Cell& c, int k) {
        float w = 300, h = 100, x, y; auto at = [&](float W, float H) { w = W; h = H; place(c, w, h, x, y); };
        switch (k) {
        case 0: at(r.range(200, 340), r.range(70, 110)); louver(x, y, w, h, 0, 0); break;
        case 1: at(170, 170); symbol(x, y, std::min(w, h), pickOf(r, { FI_PAINT, FI_PAINT, FI_ENGRAVE }), C_INK); break;
        case 2: at(r.range(190, 270), r.range(150, 210)); lv(SH_CYBER, x, y, w, h, .5f, .6f, 3, 9, 6, EG_CHAMFER, 0, r.chance(.4f) ? C_ALT : -1, 3, 0, 1 + r.i(100)); slot(x + w * .26f, y, h * .42f, 10, 90, 0); hatch(x - w * .14f, y, w * .3f, std::min(26.f, h * .2f), 5, 0); break;
        case 3: at(380, 110); text(code().c_str(), x, y - h * .14f, w, h * .62f, C_INK, pickOf(r, { FA_CHAMFER, FA_WIDE, FA_STENCIL }), .7f); text(sfSerial(r).c_str(), x, y + h * .36f, w * .5f, h * .18f, C_INK, FA_ORBIT, .5f); break;
        case 4: { bool v = c.h > c.w || (c.h > 560 && r.chance(.35f)); at(v ? 64.f : r.range(300, 460), v ? r.range(300, 460) : 64.f); lv(SH_PILL, x, y, v ? h : w, 64, 0, 0, 0, 8, 7, EG_CHAMFER, 0, C_DARK, 3, v ? 90.f : 0.f); ins(IK_LIGHT, x, y, (v ? h : w) - 28, 34, 1, 17, 4, 8, 0, v ? 90.f : 0.f); break; }
        case 5: { at(r.range(190, 300), r.range(120, 190)); int n = std::max(2, (int)(h / 44)); for (int i = 0; i < n; i++) bump(x, y + (i - (n - 1) * .5f) * h / n, w, 0, 0); break; }
        case 6: { float dx = c.w / 2 - MARGIN - 24, dy = c.h / 2 - MARGIN - 24, X = c.x + c.w / 2, Y = c.y + c.h / 2; for (float q : { -1.f, 1.f }) for (float p : { -1.f, 1.f }) if (dy > 20 && dx > 20) slot(X + q * dx, Y + p * dy, 58, 13, q == p ? 315.f : 45.f, 0); break; }
        case 7: at(r.range(300, 430), r.range(180, 280)); lv(SH_BOX, x, y, w, h, .22f, 0, 4, 10, 8, EG_CHAMFER, 0, r.chance(.5f) ? C_ALT : C_PLATE, 3); screws(x, y, w - 28, h - 28, 6, 0); break;
        case 8: at(r.range(340, 560), r.range(100, 170)); lv(SH_BOX, x, y, w, h, r.chance(.5f) ? .5f : .95f, 0, 6, -15, 16, EG_CHAMFER, 0, r.chance(.5f) ? C_ALT : -1); break;
        case 9: at(r.range(240, 360), 84); strip(x, y - h * .16f, w, h * .46f, 0, 0); if (on(.7f)) textL(sfSerial(r).c_str(), x - w / 2, y + h * .34f, w * .5f, h * .2f, C_INK, FA_CHAMFER, .6f); break;
        case 10: at(r.range(260, 380), 120); lv(SH_BOX, x, y, w, h, .3f, 0, 4, -30, 7, EG_STEP, 0, C_RECESS, 3); ins(IK_ROLL, x, y, w - 36, std::min(66.f, h * .56f), 1, 10, 0, 24, 0); break;
        case 11: at(210, 76); lv(SH_BOX, x, y, w, h, .4f, 0, 4, -14, 7, EG_CHAMFER, 0, C_DARK, 2.5f); lv(SH_WAIST, x, y, w * .84f, h * .56f, .7f, .5f, 3, 12, 7, EG_ROUND, 0, C_ALT, 2); break;
        case 12: at(150, 70); caution(x, y, w); if (w > 120) screw(x - w * .5f - 22, y, 6, 0); break;
        default: at(r.range(180, 300), r.range(80, 130)); ins(IK_HOLES, x, y, w, h, (int)(w / 17), 0, 0, 12, 0, 0, -1, .4f); break;
        }
    }
    void plain() {   // almost clean: one thing on it, now and then a second small one on another plate
        std::vector<Cell> o = plating(); int at = r.i((int)o.size()), k = t.var % NPLAIN; detail(o[at], k); if (o.size() > 1 && on(.4f)) { static const int SMALL[5] = { 3, 9, 11, 12, 1 }; int q = SMALL[r.i(5)]; if (q != k) detail(o[(at + 1 + r.i((int)o.size() - 1)) % o.size()], q); }
    }
    void emblem() {   // one huge symbol on a plate mounted on the same plating
        plating(); lv(SH_BOX, 512, 512, 836, 836, .14f, 0, 6, 10, 8, EG_CHAMFER, 0, C_PLATE, 4); if (r.chance(.6f)) screws(512, 512, 780, 780, 8, 0); const int k = sfHeroSym(r), f = pickOf(r, { FI_CHROME, FI_PAINT, FI_HOLO, FI_ENGRAVE, FI_RAISE }); const bool word = r.chance(.75f); Elem e = sfSymbol(r, k, 512, word ? 440.f : 512.f, 640, word ? 540.f : 660.f); e.finish = f; e.color = f == FI_RAISE ? C_DARK : r.chance(.6f) ? C_INK : C_ACCENT; e.depth = e.bevel = f == FI_CHROME ? 11.f : 6.f; put(e, 0);
        if (word) text(SF_WORDS[r.i((int)(sizeof SF_WORDS / sizeof *SF_WORDS))], 512, 812, 600, 92, C_INK, pickOf(r, { FA_TALL, FA_WIDE, FA_CHAMFER, FA_STENCIL }), .55f);
    }
    void deck() {   // floors to walk on: quieter than the gratings
        const int k = t.var % NFLOOR;
        auto tile = [&](float x, float y, float w, float h, float cut, int mir, int color) { lv(SH_BOX, x, y, w - 10, h - 10, cut, 0, 3, 4, 6, EG_CHAMFER, mir, color, 0); };
        if (k == 0) {   // tread plate
            const int n = 5; const float p = 512.f / n; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) rel(SH_PILL, (i + .5f) * p, (j + .5f) * p, p * .62f, 15, 0, 0, 0, 5, 6, EG_ROUND, MB, -1, (i + j) & 1 ? 45.f : 135.f); groove(true, 0, 6); groove(false, 0, 6); groove(true, 512, 6); groove(false, 512, 6);
        } else if (k == 1) {   // long planks with staggered joints
            int n = pickOf(r, { 4, 4, 5 }); float h = 1024.f / n; for (int i = 0; i < n; i++) { float x = (i & 1 ? 512.f : 0.f) + (i % 3) * 64, y = (i + .5f) * h; lv(SH_BOX, x + 512, y, 1012, h - 10, 20 / h, 0, 3, 4, 6, EG_CHAMFER, 0, i == 1 ? C_ALT : -1); for (float q : { -34.f, 34.f }) for (float v : { -.28f, .28f }) screw(x + q, y + v * h, 7, 0); notch(x + 512, y, 90, 14, 0); }
        } else if (k == 2) {   // a perforated walkway between solid plates
            for (int i = 0; i < 2; i++) { tile(130, 256 + i * 512.f, 260, 512, .14f, MX, i ? C_ALT : -1); lv(SH_BOX, 512, 256 + i * 512.f, 500, 500, .06f, 0, 3, -5, 5, EG_CHAMFER, 0, C_ALT, 0); ins(IK_HOLES, 512, 256 + i * 512.f, 440, 440, 24, 0, 0, 12, 0, 0, -1, .4f); screw(60, 60 + i * 512.f, 7, MX); screw(60, 452 + i * 512.f, 7, MX); } if (r.chance(.6f)) { Elem e = mk(ET_TRIM, TK_HAZARD, 262 * sx, 0, 64, 20 * sx); e.vert = true; e.count = 28; e.color = C_ACCENT2; for (float q : { 262.f, 762.f }) { e.x = q * sx; addEl(t, e); } }
        } else if (k == 3) {   // eight-sided tiles with small squares between them
            tile(256, 256, 508, 508, .5f, MB, -1); int c = r.chance(.5f) ? C_DARK : C_ALT; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { lv(SH_BOX, i * 512.f, j * 512.f, 156, 156, 0, 0, 3, 3, 6, EG_CHAMFER, 0, c, 0, 45); screw(i * 512.f, j * 512.f, 9, 0); } if (r.chance(.6f)) for (float q : { -110.f, 110.f }) for (float v : { -110.f, 110.f }) screw(256 + q, 256 + v, 6, MB, true);
        } else if (k == 4) {   // big plates with drains
            bool v = r.chance(.5f); float at = 512; for (int i = 0; i < 2; i++) { float a = 256 + i * 512.f; if (v) tile(a, 512, 440, 1024, .08f, 0, i ? C_ALT : -1); else tile(512, a, 1024, 440, .08f, 0, i ? C_ALT : -1); for (int j = 0; j < 4; j++) { float b = 128 + j * 256.f, c = i * at; ins(IK_GRATE, v ? c : b, v ? b : c, 226, 44, 14, 0, 0, 14, 0, v ? 90.f : 0.f); } screws(v ? a : 512, v ? 512 : a, v ? 380.f : 940.f, v ? 940.f : 380.f, 8, 0); }
        } else { int n = pickOf(r, { 2, 2, 3 }); float p = 1024.f / n; bool scr = r.chance(.5f); int odd = r.i(n * n + 3); for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { tile((i + .5f) * p, (j + .5f) * p, p, p, .06f, 0, j * n + i == odd ? C_ALT : -1); if (scr) screws((i + .5f) * p, (j + .5f) * p, p - 70, p - 70, 7, 0); } }   // clean
    }

    void run() {
        switch (pieceOf(t)) { case 1: trimPiece(); return; case 2: pillarPiece(); return; case 3: lightPiece(); return; } unit(1024, 1024);
        switch (t.layout) { case LY_FLOOR: deck(); return; case LY_PLAIN: plain(); return; case LY_CLEAN: plating(); return; case LY_EMBLEM: emblem(); return; }
        switch (t.layout) { case LY_CROSS: cross(); break; case LY_TRUSS: truss(); break; case LY_BANDS: bands(r.i(3)); break; case LY_CORE: corners(pickOf(r, { 2, 3, 3 })); break; case LY_COLUMNS: columns(); break; case LY_SPINE: spine(); break; case LY_CHANNEL: channel(); break; case LY_RACK: rack(); break; case LY_GRATING: grating(); break; case LY_STRAPS: straps(); break; case LY_LOCKERS: lockers(); break; case LY_EXPOSED: exposed(); break; case LY_CONSOLE: console(); break; case LY_INTERFACE: interface_(); break; default: bands(4); break; }
    }
};
// which design variant v of a role gets: every set shuffles the role's designs and deals them out, so none repeats before all were used
static int hullLayout(int role, u32 base, int v, int& var) {
    std::vector<int> d; auto all = [&](int ly, int n) { for (int i = 0; i < n; i++) d.push_back(ly | i << 8); };
    switch (role) {
    case 0: d = { LY_CROSS, LY_TRUSS, LY_BANDS, LY_CORE, LY_COLUMNS, LY_CHANNEL, LY_STRAPS }; break;
    case 1: d = { LY_RACK, LY_SPINE, LY_LOCKERS, LY_CONSOLE, LY_EXPOSED }; break;
    case 2: d = { LY_GRATING }; all(LY_FLOOR, NFLOOR); break;
    case 3: d = { LY_COLUMNS, LY_BANDS, LY_CORE, LY_TRUSS, LY_STRAPS, LY_EXPOSED }; break;
    case 4: d = { LY_SIGN, LY_INTERFACE, LY_EMBLEM }; break;
    case 8: all(LY_PLAIN, NPLAIN); break; case 9: d = { LY_CLEAN }; break;
    default: all(LY_BANDS, NPIECE); break;   // strips, pillars and lamps only look at var
    }
    Rng r(base * 7u + role * 131u + 5); for (int i = (int)d.size() - 1; i > 0; i--) std::swap(d[i], d[r.i(i + 1)]); int k = d[v % d.size()]; var = k >> 8; return k & 255;
}
