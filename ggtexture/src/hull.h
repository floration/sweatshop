// hull.h - module layouts for the sci-fi theme: one symmetrical, machined design per texture, stacked from shapes at different
// heights, with only a few small decals. Coordinates are for a 1024 x 1024 module and scale to the texture.
#pragma once

enum Layout { LY_GRID, LY_CROSS, LY_TRUSS, LY_BANDS, LY_CORE, LY_COLUMNS, LY_SPINE, LY_CHANNEL, LY_RACK, LY_GRATING, LY_SIGN, LY_COUNT };
static const char* LAYOUT_NAME[LY_COUNT] = { "Plate grid", "Cross brace", "Truss", "Shoulder bands", "Core module", "Columns", "Spine", "Channel", "Rack", "Grating", "Sign" };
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

    void trimPiece() {   // 1024 x 256 strip: a rail, a row of equipment, a lower rail
        unit(1024, 256); int k = pickOf(r, { RW_VENT, RW_HAZARD, RW_CABLES, RW_GLOW, RW_GLOW }); lv(SH_BOX, 512, 128, 1024, 256, 0, 0, 0, 0, 1, EG_CHAMFER, 0, r.chance(.3f) ? C_ALT : C_PLATE); { Elem e = mk(ET_TRIM, TK_RIDGE, 0, 24 * sy, 64, 44 * sy); e.depth = 14; e.bevel = 10; e.color = C_PLATE; addEl(t, e); e.y = 233 * sy; e.h = 40 * sy; e.color = C_DARK; addEl(t, e); }
        for (int i = 0; i < 8; i++) slot(64 + i * 128.f, 24, 46, 11, 0, 0); row(k, 50, 160); groove(false, 212, 5); hazard(512, 233, 940, 16, pickOf(r, { C_ACCENT, C_GLOW }), 0); groove(true, 0, 5);
    }
    void pillarPiece() {   // 256 x 1024
        unit(256, 1024); { Elem e = mk(ET_TRIM, TK_RIDGE, 20 * sx, 0, 64, 36 * sx); e.vert = true; e.depth = 14; e.bevel = 10; e.color = C_PLATE; addEl(t, e); e.x = 236 * sx; addEl(t, e); } int dark = r.chance(.6f) ? C_DARK : C_ALT;
        lv(SH_SHOULDER, 128, 512, 1024, 168, .52f, .62f, 4, 12, 8, EG_CHAMFER, 0, dark, 3, 90); cut(SH_SHOULDER, 128, 512, 1024, 132, .5f, .54f, 3, 0, 90); lv(SH_BOX, 128, 512, 92, 330, .3f, 0, 4, 3, 7, EG_CHAMFER, 0, C_PLATE, 2); int k = r.i(3);
        if (k == 0) ins(IK_LIGHT, 128, 512, 34, 270, 1, 17, 6, 9, 0); else if (k == 1) ins(IK_SLATS, 128, 512, 66, 280, 14, 6, 4, 12, 0); else { ins(IK_ROLL, 128, 512, 260, 60, 1, 10, 0, 22, 0, 90); }
        lv(SH_BOX, 128, 0, 160, 90, .4f, 0, 4, 18, 8, EG_CHAMFER, 0, -1, 3); hazard(128, 0, 110, 22, C_ACCENT, 0); lv(SH_BOX, 128, 160, 60, 110, .3f, 0, 3, 4, 6, EG_CHAMFER, MY, C_RECESS); ins(IK_FINS, 128, 160, 50, 96, 5, 2, 0, 12, MY); screws(128, 160, 84, 150, 5, MY); slot(68, 330, 90, 12, 90, MB); if (on(.7f)) text(code().c_str(), 128, 512 + 206, 86, 18, dark == C_DARK ? C_GLOW : C_INK, FA_CHAMFER, .7f);
    }
    void lightPiece() {   // 512 x 512
        unit(512, 512); lv(SH_BOX, 256, 256, 484, 484, .3f, 0, 4, 10, 8, EG_CHAMFER, 0, -1, 3); lv(SH_BOX, 0, 0, 120, 120, .5f, 0, 3, 16, 7, EG_CHAMFER, 0, C_ALT, 2); screw(0, 0, 9, 0); slot(74, 74, 40, 11, 315, MB); int k = r.i(3); lv(SH_BOX, 256, 256, 404, 404, .26f, 0, 4, 0, 8, EG_CHAMFER, 0, C_DARK, 0);
        if (k == 0) for (int i = 0; i < 3; i++) ins(IK_LIGHT, 256, 256 + (i - 1) * 116.f, 340, 78, 1, 39, 8, 12, 0); else if (k == 1) { ins(IK_LIGHT, 256, 256, 356, 356, 4, 40, 10, 14, 0); lv(SH_BOX, 256, 256, 380, 30, .5f, 0, 2, 9, 6, EG_CHAMFER, 0, -1, 2); } else { ins(IK_LIGHT, 256, 256, 330, 330, 1, 165, 14, 14, 0); lv(SH_PILL, 256, 256, 130, 130, 0, 0, 0, 12, 14, EG_ROUND, 0, C_DARK, 2); }
        slot(256, 24, 90, 11, 0, MY); slot(24, 256, 90, 11, 90, MX);
    }

    void run() {
        if (t.role == 5 || (t.role < 5 && t.w >= t.h * 3)) { trimPiece(); return; } if (t.role == 6 || t.h >= t.w * 3) { pillarPiece(); return; } if (t.role == 7) { lightPiece(); return; } unit(1024, 1024);
        switch (t.layout) { case LY_CROSS: cross(); break; case LY_TRUSS: truss(); break; case LY_BANDS: bands(r.i(3)); break; case LY_CORE: corners(pickOf(r, { 2, 3, 3 })); break; case LY_COLUMNS: columns(); break; case LY_SPINE: spine(); break; case LY_CHANNEL: channel(); break; case LY_RACK: rack(); break; case LY_GRATING: grating(); break; default: bands(4); break; }
    }
};
static int hullLayout(int role, Rng& r) {
    switch (role) { case 0: return pickOf(r, { LY_CROSS, LY_TRUSS, LY_BANDS, LY_CORE, LY_COLUMNS, LY_CHANNEL }); case 1: return pickOf(r, { LY_RACK, LY_RACK, LY_SPINE }); case 2: return pickOf(r, { LY_GRATING, LY_GRATING, LY_CROSS }); case 3: return pickOf(r, { LY_COLUMNS, LY_BANDS, LY_CORE, LY_TRUSS }); default: return LY_SIGN; }
}
