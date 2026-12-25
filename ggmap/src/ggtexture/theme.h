// theme.h - a theme is a name, some palettes, a word bank and the recipes for its textures.
// To add one: write its tables and a dress function like the sci-fi ones below, then add a row to THEMES.
#pragma once
#include "doc.h"

enum { NSIZE = 3 }; static const char* const SIZE_NAME[NSIZE] = { "Small", "Medium", "Large" };
struct Role { const char* name; const char* tab; int w, h; bool tx, ty; int n[NSIZE]; };   // n: how many variants a set of each size gets
struct PalDef { const char* name; u32 c[C_COUNT]; float m[C_COUNT]; };   // m: how metallic each color is
struct Theme { const char* name; const char* const* layouts; int nlayout; const Role* roles; int nrole; const int* order; const PalDef* pals; int npal; const char* const* words; int nword; void (*dress)(Tex&, Rng&); void (*plating)(Tex&, Rng&, int); const char* const* (*designs)(const Tex&); int ndesign; };   // order: roles as shown; designs: for textures with a design list of their own

// ------------------------------------------------------------------ SCI-FI
enum { R_WALL, R_TECH, R_FLOOR, R_CEILING, R_GRAPHIC, R_TRIM, R_PILLAR, R_LIGHTS, R_PLAIN, R_CLEAN, R_COUNT };   // files store these numbers
static const Role SF_ROLES[R_COUNT] = {
    { "wall", "Walls", 1024, 1024, true, true, { 1, 4, 6 } }, { "wall_tech", "Tech walls", 1024, 1024, true, true, { 1, 4, 5 } }, { "floor", "Floors", 1024, 1024, true, true, { 1, 4, 7 } }, { "ceiling", "Ceilings", 1024, 1024, true, true, { 1, 3, 5 } }, { "graphic", "Graphics", 1024, 1024, true, true, { 1, 3, 5 } },
    { "trim", "Trims", 1024, 256, true, false, { 1, 4, 8 } }, { "pillar", "Pillars", 256, 1024, false, true, { 1, 4, 8 } }, { "lights", "Lights", 512, 512, true, true, { 1, 4, 8 } }, { "wall_plain", "Almost clean", 1024, 1024, true, true, { 3, 6, 10 } }, { "wall_clean", "Clean", 1024, 1024, true, true, { 1, 1, 1 } } };
static const int SF_ORDER[R_COUNT] = { R_WALL, R_TECH, R_PLAIN, R_CLEAN, R_FLOOR, R_CEILING, R_GRAPHIC, R_TRIM, R_PILLAR, R_LIGHTS };
static const PalDef SF_PALS[] = { //  plate    second    dark      recess    accent    accent2   ink       glow
    { "Bulkhead",    { 0xC6C8CC, 0xA3A7AD, 0x34373E, 0x0E1013, 0xC9252F, 0xF2B51B, 0x1A1C20, 0xF4F1EA }, {} },
    { "Gunmetal",    { 0x9A9792, 0x7D7B78, 0x2A2C30, 0x0B0C0E, 0xE8741C, 0xE9E5DC, 0xECE8E0, 0xFFE2B4 }, { .72f, .8f, .1f } },
    { "Rack",        { 0x575B68, 0xA6A39A, 0x2D3038, 0x0D0E12, 0xE39B1E, 0xE8B53A, 0xE9ECF0, 0x25E8F2 }, { .12f, .8f, .1f } },
    { "Blackbox",    { 0x34363D, 0x595B63, 0x1C1D22, 0x08090B, 0xD8322B, 0xE9B91F, 0xD5D8E0, 0xDCE6F5 }, { .15f, .55f, .1f } },
    { "Clay",        { 0x9496A6, 0x9092A2, 0x7C7E90, 0x3A3C4C, 0x888A9B, 0x8D8FA0, 0x7F8193, 0xA2A4B4 }, {} },
    { "Strapped",    { 0xDADCDF, 0xA9AEB5, 0x3A3D42, 0x121316, 0xE2A900, 0xF5CE12, 0x1B1C1F, 0xF4F3EE }, { 0, .55f } },
    { "Foundry",     { 0x77716B, 0x625D58, 0x3B3835, 0x141312, 0xC25A26, 0xC9A45C, 0x1D1B19, 0xF0DDBE }, { .25f, .35f, .1f } },
    { "Ivory",       { 0xCBC8B8, 0xA9A698, 0x55544C, 0x16171A, 0x9C3B22, 0xD8A62B, 0x24241F, 0xF7F1DA }, { .15f, .4f, .2f } },
    { "Cockpit",     { 0x8AAAB0, 0x6C8C98, 0x3A4660, 0x17162A, 0xEB6E3C, 0xE9B24A, 0x1A1930, 0x8FF3E2 }, {} },
    { "Interface",   { 0xB2B3B8, 0xC9CACE, 0x2B2B2E, 0x0B0B0A, 0x0E0E0D, 0x7F8087, 0x0C0C0B, 0xE9EAEE }, {} },
    { "Lab white",  { 0xD9DCDE, 0xBFC5CA, 0x3C4249, 0x1A1D21, 0xFF5A1F, 0x2A6BFF, 0x15171A, 0xFFE3B8 } },
    { "Acid",        { 0xD3D7D2, 0xB4BBB4, 0x2F3431, 0x141714, 0xB4F000, 0xFF2FA0, 0x0F110F, 0xC6FF3A } },
    { "Lilac",       { 0xD2D0E2, 0xB2AFCE, 0x3D3956, 0x1A1728, 0x7A3DFF, 0xFF6FCF, 0x17142A, 0xD0B0FF } },
    { "Deep",        { 0x4C535B, 0x3C424A, 0x24282E, 0x0E1013, 0x00E0C6, 0xFF4D3D, 0xE6EBEF, 0x58F5FF } },
    { "Bone",        { 0xDAD3C4, 0xC2B9A6, 0x4A443B, 0x1F1C18, 0xE0301E, 0x2B2B2B, 0x1C1916, 0xFFD08A } },
    { "Ice",         { 0xDCE8EF, 0xB8CCD8, 0x35505F, 0x13222B, 0x0091FF, 0x00D5C8, 0x0E1C26, 0xA8ECFF } },
    { "Hazmat",      { 0xC9CAC4, 0xA9ABA3, 0x34352F, 0x171815, 0xFFC400, 0xE0461B, 0x11120F, 0xFFF0A0 } },
    { "Candy",       { 0xF0D6E0, 0xDDB4C6, 0x5A3550, 0x271522, 0xFF3D8B, 0x35C7FF, 0x2A1024, 0xFFB3E0 } },
    { "Olive",       { 0x8F9782, 0x757E69, 0x373C30, 0x181B14, 0xF08A24, 0xE8E6D0, 0x14160F, 0xFFC66B } },
    { "Blackout",    { 0x303236, 0x24262A, 0x17181B, 0x08090A, 0xFF2A2A, 0xDADDE2, 0xE4E6EA, 0xFF4A3A } } };
static const char* const SF_WORDS[] = { "SECTOR 07", "AIRLOCK", "NO STEP", "OXYGEN", "CAUTION", "VOID", "HYPER", "ACID", "UNIT-9", "SYS.04", "PRESSURE", "DO NOT OPEN", "BAY 12", "CORE", "MK.4", "LEVEL 3", "TRANSIT", "ZERO-G", "FLUX", "ORBITAL", "NEURAL", "KEEP CLEAR", "EXO", "VENT", "COOLANT", "ACCESS", "DECK C", "PULSAR", "SYNTH", "LIFT HERE", "NULL", "CRYO", "OUTER RIM", "DOCK 21", "PHASE", "ULTRA", "FUEL", "RX-88", "TERMINAL", "SIGNAL", "WARP", "XENO", "HATCH", "NO EXIT" };

static Elem mk(int type, int kind, float x, float y, float w, float h) {   // an element with the defaults that suit its kind
    Elem e; e.type = type; e.kind = kind; e.x = x; e.y = y; e.w = w; e.h = h;
    switch (type) {
    case ET_PANEL: e.color = C_ALT; e.corner = 14; e.style = CS_CHAMFER; e.depth = 5; e.bevel = 4; break;
    case ET_INSET: { static const int CN[IK_COUNT] = { 1, 7, 9, 12, 10, 3, 12, 7, 14, 1, 6, 10, 12, 15 }; e.count = CN[kind]; e.color = kind == IK_LIGHT || kind == IK_SCREEN ? C_GLOW : C_RECESS; e.corner = kind == IK_FAN ? std::min(w, h) / 2 : 14; e.depth = kind >= IK_FINS ? 14.f : 9.f; e.bevel = 4; e.rim = 7; break; }
    case ET_SHAPE: e.color = C_PLATE; e.count = 3; e.depth = 10; e.bevel = 8; e.corner = 4; e.rim = 3; e.weight = kind == SH_FRAME || kind == SH_ELL ? .22f : kind == SH_ARCH ? .9f : kind == SH_BOX || kind == SH_WEDGE ? .3f : .5f; e.gap = kind == SH_FRAME || kind == SH_ELL ? .3f : kind == SH_WEDGE ? 0 : .55f; if (kind == SH_PIPE) { e.count = 1; e.weight = .3f; e.gap = .5f; e.edge = EG_ROUND; e.bevel = 26; e.corner = 40; e.depth = 24; e.rim = 2; } if (kind == SH_CYBER) { e.count = 5; e.gap = .7f; } break;
    case ET_TRIM: { static const int CN[TK_COUNT] = { 1, 1, 1, 4, 1, 1, 16, 24, 16, 40, 12, 16, 12 }; static const int CC[TK_COUNT] = { C_RECESS, C_ALT, C_ALT, C_ALT, C_ACCENT, C_ACCENT, C_ACCENT, C_ACCENT, C_GLOW, C_INK, C_DARK, C_ALT, C_DARK }; e.count = CN[kind]; e.color = CC[kind]; e.depth = 5; e.bevel = 4; break; }
    case ET_SYMBOL: e.count = SYM[kind].n; e.weight = SYM[kind].w; e.color = C_INK; e.depth = 4; e.bevel = 4; break;
    case ET_TEXT: e.color = C_INK; e.weight = .4f; e.depth = 3; e.bevel = 3; break;
    case ET_LINE: e.color = C_INK; e.rim = 4; e.count = 8; e.corner = kind == LK_BLOCK || kind == LK_FRAME ? 10.f : 0; e.style = CS_CHAMFER; break;
    case ET_BOLTS: e.rim = 7; e.color = C_ALT; e.count = kind == BK_ROW ? 5 : 8; break;
    }
    return e;
}

struct Rc { float x, y, w, h; };
// the part of a plate that stays visible beside the trims
static Rc freePart(const Tex& t, const Plate& p, float pad) {
    Rc r = { p.x, p.y, p.w, p.h };
    for (auto& e : t.el) if (e.type == ET_TRIM) for (int k = -1; k <= 1; k++) {
        float at = e.vert ? e.x + k * t.w : e.y + k * t.h, a = at - e.h / 2, b = at + e.h / 2; float &q = e.vert ? r.x : r.y, &s = e.vert ? r.w : r.h; if (b <= q || a >= q + s) continue;
        float lo = a - q, hi = q + s - b; if (lo > hi) s = std::max(0.f, lo); else { q = b; s = std::max(0.f, hi); }
    }
    r.x += pad; r.y += pad; r.w -= 2 * pad; r.h -= 2 * pad; return r;
}
static void addEl(Tex& t, Elem e) { e.x = t.tileX ? wrapf(e.x, (float)t.w) : clampf(e.x, 0, (float)t.w); e.y = t.tileY ? wrapf(e.y, (float)t.h) : clampf(e.y, 0, (float)t.h); e.w = clampf(e.w, 4, (float)t.w); e.h = clampf(e.h, 4, (float)t.h); t.el.push_back(e); }

static int pickOf(Rng& r, std::initializer_list<int> l) { return *(l.begin() + r.i((int)l.size())); }
static int sfFace(Rng& r, bool big) { return big ? pickOf(r, { FA_ORBIT, FA_CHAMFER, FA_THORN, FA_THORN, FA_SLICE, FA_INLINE }) : pickOf(r, { FA_ORBIT, FA_ORBIT, FA_CHAMFER, FA_STENCIL, FA_MATRIX }); }
static std::string sfSerial(Rng& r) { char b[24]; static const char* P[] = { "NX", "GG", "K", "ZR", "HV", "QT" }; snprintf(b, sizeof b, "%s-%03d", P[r.i(6)], r.i(1000)); return b; }
static std::string sfWord(Rng& r) { return r.chance(.2f) ? sfSerial(r) : SF_WORDS[r.i((int)(sizeof SF_WORDS / sizeof *SF_WORDS))]; }
// a line of lettering fitted into a box; returns its real size
static Elem sfText(Rng& r, const std::string& s, float cx, float cy, float maxW, float maxH, bool big) {
    Elem e = mk(ET_TEXT, 0, cx, cy, 10, 10); snprintf(e.text, sizeof e.text, "%s", s.c_str()); e.face = sfFace(r, big); e.weight = big ? r.range(.35f, .75f) : r.range(.2f, .45f); if (e.face == FA_MATRIX) e.weight = .5f; e.gap = big ? 0 : r.range(0, .12f);
    float asp = textAspect(s, e.face, e.weight, e.gap) * r.range(1.f, big ? 1.7f : 1.45f); e.h = maxH; e.w = asp * maxH; if (e.w > maxW) { e.w = maxW; e.h = maxW / asp; } return e;
}
static Elem sfSymbol(Rng& r, int kind, float cx, float cy, float maxW, float maxH) {
    float a = SYM[kind].aspect, w = maxW, h = maxW / a; if (h > maxH) { h = maxH; w = h * a; } Elem e = mk(ET_SYMBOL, kind, cx, cy, w, h); if (kind == SY_SIGIL || kind == SY_WINGS || kind == SY_DAGGER || kind == SY_BLOB || kind == SY_CIRCUIT) e.count = 3 + r.i(60); if (kind == SY_BLOB || kind == SY_CIRCUIT) e.count = 4 + r.i(4); return e;
}
static int sfHeroSym(Rng& r) { return pickOf(r, { SY_SIGIL, SY_SIGIL, SY_SIGIL, SY_WINGS, SY_DAGGER, SY_SPARK, SY_TWINSPARK, SY_STARBURST, SY_THORNBALL, SY_GLOBE, SY_PLANET, SY_ORBITS, SY_SMILEY, SY_MELT, SY_CHECKBALL, SY_WARPGRID, SY_TUNNEL, SY_BUTTERFLY, SY_BLOB, SY_TRIRING, SY_FLOWER, SY_SPIN, SY_DOTBALL }); }
static int sfSmallSym(Rng& r) { return pickOf(r, { SY_SPARK, SY_LONGSPARK, SY_ASTERISK, SY_CHEVRONS, SY_ARROW, SY_REGMARK, SY_TARGET, SY_BRACKETS, SY_TREFOIL, SY_MATRIX, SY_BARCODE, SY_PLUSES, SY_GLOBE, SY_DAISY, SY_HEXNUT, SY_BOLT, SY_DIAL, SY_EYE, SY_INFINITY, SY_WAVES, SY_HALFTONE, SY_CHECKER, SY_HELIX }); }
// On dark plates the glow color is the ink: it is light in every palette. Painted words skip the accent on light plates, where a bright one is hard to read.
static void sfColor(Rng& r, Elem& e, bool onDark) { float k = r.f(); e.color = k < .5f ? (onDark ? C_GLOW : C_INK) : k < .85f ? C_ACCENT : C_ACCENT2; if (e.type == ET_TEXT && e.finish == FI_PAINT && !onDark) e.color = k < .75f ? C_INK : C_ACCENT2; if (e.finish == FI_ENGRAVE) e.color = onDark ? C_RECESS : r.chance(.6f) ? C_DARK : C_ACCENT; if (e.finish == FI_RAISE) e.color = r.chance(.5f) ? C_ACCENT : C_DARK; if (e.finish == FI_GLOW) e.color = r.chance(.5f) ? C_GLOW : C_ACCENT; }

static void sfHero(Tex& t, Rng& r, const Plate& p, float pad) {   // one big acid symbol, often with a word under it
    Rc f = freePart(t, p, pad); if (f.w < 90 || f.h < 90) return; bool dark = p.tone == C_DARK || p.tone == C_RECESS; float cx = f.x + f.w / 2, cy = f.y + f.h / 2; bool word = f.h > 190 && r.chance(.7f); float sh = word ? f.h * .7f : f.h * .9f;
    Elem s = sfSymbol(r, sfHeroSym(r), cx, word ? f.y + f.h * .37f : cy, f.w * .9f, sh); float k = r.f(); s.finish = k < .45f ? FI_CHROME : k < .72f ? FI_PAINT : k < .86f ? FI_ENGRAVE : FI_GLOW; s.depth = s.finish == FI_CHROME ? 7.f : 4.f; s.bevel = s.finish == FI_CHROME ? 7.f : 4.f; sfColor(r, s, dark);
    if (s.finish == FI_CHROME && r.chance(.35f)) { Elem d = mk(ET_LINE, LK_BLOCK, s.x, s.y, std::min(f.w, s.w * 1.14f), std::min(f.h, s.h * 1.14f)); d.color = r.chance(.6f) ? C_ACCENT : C_DARK; d.corner = r.chance(.5f) ? std::min(d.w, d.h) / 2 : 20; d.style = CS_ROUND; addEl(t, d); }
    addEl(t, s);
    if (word) { Elem w = sfText(r, sfWord(r), cx, f.y + f.h * .86f, f.w * .92f, std::min(f.h * .16f, 78.f), true); sfColor(r, w, dark); addEl(t, w); }
}
static void sfFill(Tex& t, Rng& r, const Plate& p) {   // something that suits the plate's shape
    Rc f = freePart(t, p, t.gap / 2 + 26); if (f.w < 26 || f.h < 26) return; bool dark = p.tone == C_DARK; float cx = f.x + f.w / 2, cy = f.y + f.h / 2, k = r.f();
    if (f.w > f.h * 1.9f) {
        if (k < .36f) { float mh = std::min(f.h * .72f, 70.f); Elem e = sfText(r, sfWord(r), cx, cy, f.w, mh, f.h > 60); e.finish = r.chance(.7f) ? FI_PAINT : r.chance(.5f) ? FI_ENGRAVE : FI_RAISE; sfColor(r, e, dark); addEl(t, e); }
        else if (k < .6f) { Elem e = mk(ET_INSET, pickOf(r, { IK_SLATS, IK_RIBS, IK_RIBS, IK_PERF, IK_LIGHT }), cx, cy, f.w, std::min(f.h, f.w * .45f)); if (e.kind == IK_RIBS) e.count = std::max(4, (int)(f.w / 20)); if (e.kind == IK_SLATS) e.count = std::max(2, (int)(e.h / 17)); if (e.kind == IK_PERF) e.count = std::max(5, (int)(f.w / 15)); if (e.kind == IK_LIGHT) { e.count = 1 + r.i(5); e.h = std::min(e.h, 54.f); } e.corner = std::min(e.h / 2, r.chance(.4f) ? 60.f : 14.f); e.style = e.corner > 20 ? CS_ROUND : t.style; addEl(t, e); }
        else if (k < .85f) {   // a label: symbol on the left, word and small print on the right
            float s = std::min(f.h, 110.f), x = f.x; Elem a = sfSymbol(r, sfSmallSym(r), 0, cy, s, s); a.x = x + a.w / 2; sfColor(r, a, dark); addEl(t, a); x += a.w + 14; float w = f.x + f.w - x; if (w > 50) { Elem b = sfText(r, sfWord(r), 0, cy - s * .2f, w, s * .42f, false); b.x = x + b.w / 2; b.color = dark ? C_GLOW : C_INK; addEl(t, b); Elem c = sfText(r, sfSerial(r), 0, cy + s * .28f, w * .7f, s * .2f, false); c.x = x + c.w / 2; c.color = b.color; addEl(t, c); }
        } else { Elem e = mk(ET_LINE, pickOf(r, { LK_DOTS, LK_ELBOW, LK_DASHED }), cx, cy, f.w, std::min(f.h, 60.f)); sfColor(r, e, dark); addEl(t, e); }
    } else if (f.h > f.w * 1.9f) {
        if (k < .45f) { Elem e = sfText(r, sfWord(r), cx, cy, f.h, std::min(f.w * .7f, 80.f), f.w > 60); e.rot = r.chance(.5f) ? 90.f : 270.f; e.finish = r.chance(.75f) ? FI_PAINT : FI_ENGRAVE; sfColor(r, e, dark); if (e.w <= t.w && e.w <= t.h) addEl(t, e); }
        else if (k < .75f) { Elem e = mk(ET_INSET, pickOf(r, { IK_SLATS, IK_LIGHT, IK_HEX }), cx, cy, std::min(f.w, f.h * .4f), f.h); if (e.kind == IK_SLATS) e.count = std::max(3, (int)(f.h / 18)); if (e.kind == IK_LIGHT) { e.count = 1; e.w = std::min(e.w, 44.f); } if (e.kind == IK_HEX) e.count = std::max(3, (int)(e.w / 22)); e.style = t.style; addEl(t, e); }
        else for (int i = 0; i < 3; i++) { float s = std::min(f.w * .8f, f.h / 3.6f); Elem e = sfSymbol(r, sfSmallSym(r), cx, f.y + f.h * (i + .5f) / 3, s, s); sfColor(r, e, dark); addEl(t, e); }
    } else {
        float m = std::min(f.w, f.h);
        if (m < 70) { if (k < .6f) { Elem e = sfSymbol(r, sfSmallSym(r), cx, cy, m, m); sfColor(r, e, dark); if (r.chance(.25f)) e.finish = FI_ENGRAVE; addEl(t, e); } else if (k < .85f) addEl(t, mk(ET_BOLTS, BK_CORNERS, cx, cy, m, m)); else { Elem e = mk(ET_INSET, IK_FLAT, cx, cy, m, m); e.corner = m / 2; addEl(t, e); } }
        else if (k < .34f) { Elem e = mk(ET_INSET, pickOf(r, { IK_FAN, IK_PERF, IK_HEX, IK_SLATS, IK_SCREEN }), cx, cy, f.w, f.h); if (e.kind == IK_FAN) { e.w = e.h = m; e.corner = m / 2; e.style = CS_ROUND; } else { e.style = t.style; e.corner = 18; } if (e.kind == IK_SLATS) e.count = std::max(3, (int)(f.h / 20)); if (e.kind == IK_PERF) e.count = std::max(5, (int)(f.w / 17)); if (e.kind == IK_HEX) e.count = std::max(4, (int)(f.w / 26)); addEl(t, e); }
        else if (k < .62f) { Elem e = sfSymbol(r, r.chance(.5f) ? sfSmallSym(r) : sfHeroSym(r), cx, cy, f.w * .85f, f.h * .85f); e.finish = pickOf(r, { FI_PAINT, FI_PAINT, FI_ENGRAVE, FI_CHROME, FI_SATIN }); if (e.finish == FI_CHROME) { e.depth = 6; e.bevel = 6; } sfColor(r, e, dark); addEl(t, e); }
        else {   // a spec sheet: heading, rule, barcode, serial
            int ink = dark ? C_GLOW : C_INK; Elem a = sfText(r, sfWord(r), 0, f.y + f.h * .14f, f.w, f.h * .2f, true); a.x = f.x + a.w / 2; a.color = dark && r.chance(.5f) ? C_ACCENT : ink; addEl(t, a); Elem l = mk(ET_LINE, LK_PLAIN, cx, f.y + f.h * .32f, f.w, 10); l.rim = 3; l.color = ink; addEl(t, l);
            Elem b = mk(ET_SYMBOL, SY_BARCODE, f.x + f.w * .3f, f.y + f.h * .56f, f.w * .6f, f.h * .3f); b.color = ink; b.count = 18 + r.i(16); addEl(t, b); float q = std::min(f.w * .32f, f.h * .3f); Elem s = sfSymbol(r, sfSmallSym(r), 0, b.y, q, q); s.x = f.x + f.w - s.w / 2; s.color = ink; addEl(t, s); Elem c = sfText(r, sfSerial(r), 0, f.y + f.h * .87f, f.w, f.h * .13f, false); c.x = f.x + c.w / 2; c.color = ink; addEl(t, c);
        }
    }
}
#include "hull.h"

static void sfPlating(Tex& t, Rng& r, int v) {
    t.layout = hullLayout(t.role, t.base, v, t.var);
    static const int CO[R_COUNT] = { 4, 3, 4, 4, 2, 4, 1, 2, 4, 4 }, RO[R_COUNT] = { 4, 5, 4, 3, 2, 1, 4, 2, 4, 4 }; t.cols = CO[t.role]; t.rows = RO[t.role]; if (t.role < 2) { t.cols += r.i(2); t.rows += r.i(2); }
    t.merge = t.role == 2 ? .35f : .65f; t.uneven = t.role == 2 || t.role == 7 ? .15f : .55f; t.gap = t.role == 2 ? 6.f : 5.f; t.bevel = 4; t.corner = t.role == 2 ? 16.f : r.range(8, 20); t.wear = t.role == 2 ? .2f : .12f; t.density = t.role == 2 ? .4f : t.role == 4 ? .5f : .65f; if (t.role == 7) t.merge = 0;
    if (t.layout) { t.gap = 3; t.bevel = 3; t.corner = 0; t.wear = t.role == 2 ? .3f : t.role == R_PLAIN || t.role == R_CLEAN ? .1f : .16f; t.density = .6f; }
}
static void sfDress(Tex& t, Rng& r) {
    if (t.layout) { Hull(t, r).run(); return; }
    const float W = (float)t.w, H = (float)t.h; auto line = [&](bool vert) { std::vector<float> v; for (auto& p : t.plates) v.push_back(vert ? p.x : p.y); return v.empty() ? 0.f : v[r.i((int)v.size())]; };
    auto trim = [&](int kind, bool vert, float at, float th) { Elem e = mk(ET_TRIM, kind, vert ? at : 0, vert ? 0 : at, 64, th); e.vert = vert; if (kind == TK_LED) e.style = CS_ROUND; float L = vert ? H : W; e.count = std::max(1, (int)(e.count * L / 1024 + .5f)); addEl(t, e); };
    switch (t.role) {
    case 0: trim(pickOf(r, { TK_RAILS, TK_SLOTS, TK_LED, TK_RIVETS, TK_PIPE }), false, line(false), r.range(28, 46)); if (r.chance(.6f)) trim(pickOf(r, { TK_TWIN, TK_STRIPE, TK_CHEVRONS }), false, wrapf(line(false) + 70, H), r.range(16, 30)); break;
    case 1: trim(pickOf(r, { TK_RAILS, TK_TEETH, TK_PIPE, TK_GROOVE }), r.chance(.5f), line(false), r.range(26, 44)); break;
    case 2: if (r.chance(.6f)) trim(pickOf(r, { TK_HAZARD, TK_CHEVRONS, TK_GROOVE }), r.chance(.5f), 0, r.range(28, 44)); break;
    case 3: trim(pickOf(r, { TK_PIPE, TK_RAILS, TK_SLOTS }), true, line(true), r.range(30, 48)); trim(pickOf(r, { TK_LED, TK_GROOVE }), true, wrapf(line(true) + W / 2, W), 30); break;
    case 5: { t.plates.clear(); Plate p = { 0, 0, W, H, C_PLATE, PD_NONE, 0, 0 }; float a = 60, b = 190; p.y = 0; p.h = a; p.tone = C_ALT; t.plates.push_back(p); p.y = a; p.h = b - a; p.tone = r.chance(.3f) ? C_DARK : C_PLATE; int n = 2 + r.i(3); for (int i = 0; i < n; i++) { p.x = i * W / n; p.w = W / n; t.plates.push_back(p); } p.x = 0; p.w = W; p.y = b; p.h = H - b; p.tone = C_DARK; t.plates.push_back(p);
        trim(pickOf(r, { TK_SLOTS, TK_RIVETS, TK_TEETH }), false, 30, 30); trim(pickOf(r, { TK_HAZARD, TK_CHEVRONS, TK_LED, TK_TWIN }), false, 224, 34); break; }
    case 6: { trim(pickOf(r, { TK_RIDGE, TK_RAILS }), true, 22, 26); trim(t.el.back().kind, true, W - 22, 26); if (r.chance(.5f)) trim(TK_LED, true, W / 2, 26); break; }
    case 7: { t.plates.clear(); Plate p = { 0, 0, W, H, C_ALT, PD_SCREWS, 0, 0 }; t.plates.push_back(p); int m = r.i(3); if (m == 0) { Elem e = mk(ET_INSET, IK_LIGHT, W / 2, H / 2, W - 110, H - 110); e.count = 2 + r.i(3); e.corner = 40; e.style = t.style; e.rim = 14; e.depth = 14; addEl(t, e); } else if (m == 1) for (int i = 0; i < 3; i++) { Elem e = mk(ET_INSET, IK_LIGHT, W / 2, H * (i + .5f) / 3 * .8f + H * .1f, W - 120, 88); e.count = 1; e.corner = 44; e.style = CS_ROUND; e.rim = 12; addEl(t, e); } else { Elem e = mk(ET_INSET, IK_LIGHT, W / 2, H / 2, W - 100, H - 100); e.count = 1; e.corner = (W - 100) / 2; e.rim = 20; e.depth = 14; addEl(t, e); Elem s = sfSymbol(r, sfHeroSym(r), W / 2, H / 2, W * .42f, W * .42f); s.color = C_DARK; s.finish = FI_RAISE; addEl(t, s); } return; }
    }
    std::vector<const Plate*> ps; for (auto& p : t.plates) ps.push_back(&p); for (int i = (int)ps.size() - 1; i > 0; i--) std::swap(ps[i], ps[r.i(i + 1)]);
    const Plate* hero = nullptr; float best = 0; for (auto p : ps) { Rc f = freePart(t, *p, 20); float m = std::min(f.w, f.h) + .2f * std::max(f.w, f.h); if (m > best) { best = m; hero = p; } }
    if (t.role == 4) {   // the big graphic: one symbol over everything, clipped only by the torus
        Elem s = sfSymbol(r, sfHeroSym(r), W / 2, H * .45f, W * .8f, H * .68f); s.finish = pickOf(r, { FI_CHROME, FI_CHROME, FI_PAINT, FI_ENGRAVE }); s.depth = s.finish == FI_CHROME ? 11.f : 5.f; s.bevel = s.finish == FI_CHROME ? 11.f : 5.f; sfColor(r, s, false);
        if (r.chance(.65f)) { Elem b = mk(ET_SYMBOL, pickOf(r, { SY_HALFTONE, SY_WARPGRID, SY_CHECKBALL, SY_STARBURST, SY_DOTBALL, SY_TRIRING }), W / 2, H * .45f, H * .82f, H * .82f); b.color = r.chance(.6f) ? C_ACCENT : C_ALT; b.count = b.kind == SY_STARBURST ? 24 : SYM[b.kind].n; if (b.kind == SY_HALFTONE) b.count = 22; addEl(t, b); }
        addEl(t, s); Elem w = sfText(r, sfWord(r), W / 2, H * .89f, W * .86f, 116, true); w.finish = pickOf(r, { FI_PAINT, FI_CHROME, FI_ENGRAVE }); w.depth = 5; w.bevel = 5; sfColor(r, w, false); addEl(t, w); Elem q = sfText(r, sfSerial(r), 130, 70, 180, 40, false); addEl(t, q); Elem u = sfSymbol(r, SY_BARCODE, W - 130, 70, 160, 56); addEl(t, u); return;
    }
    if (t.role == 2) { for (auto p : ps) if (r.chance(t.density)) { Rc f = freePart(t, *p, 34); float m = std::min(f.w, f.h); if (m < 60) continue; float k = r.f(); if (k < .4f) { Elem e = mk(ET_INSET, pickOf(r, { IK_PERF, IK_HEX }), f.x + f.w / 2, f.y + f.h / 2, f.w, f.h); e.count = std::max(6, (int)(f.w / 20)); e.depth = 5; e.style = t.style; e.corner = 20; addEl(t, e); } else if (k < .7f) { Elem e = mk(ET_BOLTS, BK_CORNERS, f.x + f.w / 2, f.y + f.h / 2, f.w, f.h); addEl(t, e); } else sfFill(t, r, *p); } return; }
    if (hero && t.role != 5 && t.role != 6) sfHero(t, r, *hero, 30);
    for (auto p : ps) if ((p != hero || t.role == 5 || t.role == 6) && r.chance(t.density)) sfFill(t, r, *p);
}

static const Theme THEMES[] = {
    { "Sci-fi", LAYOUT_NAME, LY_COUNT, SF_ROLES, R_COUNT, SF_ORDER, SF_PALS, (int)(sizeof SF_PALS / sizeof *SF_PALS), SF_WORDS, (int)(sizeof SF_WORDS / sizeof *SF_WORDS), sfDress, sfPlating, pieceDesigns, NPIECE + 1 },
};
static const int NTHEME = (int)(sizeof THEMES / sizeof *THEMES);

// ------------------------------------------------------------------ building textures and sets from a theme
static void dressTex(const Theme& th, Tex& t, u32 seed) {   // new details; locked elements stay
    std::vector<Elem> keep; for (auto& e : t.el) if (e.lock) keep.push_back(e); t.el.clear(); Rng r(seed * 17u + t.role * 101u + 3); th.dress(t, r); for (auto& e : keep) t.el.push_back(e); for (auto& e : t.el) cleanElem(e, t.w, t.h);
}
static void makeTex(const Theme& th, Tex& t, int role, u32 seed, int style, int v = 0, u32 base = 0) {   // v: which variant of the role; base: the seed of the set it belongs to
    t = Tex(); const Role& R = th.roles[role]; t.name = R.name; t.role = role; t.w = R.w; t.h = R.h; t.tileX = R.tx; t.tileY = R.ty; t.base = base ? base : seed; t.seed = seed * 13u + role * 7u + 1 + v * 7919u; t.style = style; Rng r(t.seed); th.plating(t, r, v); genPlates(t); dressTex(th, t, t.seed);
}
static void redoTex(const Theme& th, Tex& t, u32 seed, bool other) {   // the same design again, or for strips, pillars and lamps another one if asked
    t.seed = seed; if (other || !th.designs(t)) t.var = (t.var + 1 + seed % 6) % 840; genPlates(t); dressTex(th, t, seed);
}
static int firstOf(const Set& s, int role) { for (int i = 0; i < (int)s.t.size(); i++) if (s.t[i].role == role) return i; return -1; }
static bool nameTaken(const Set& s, const std::string& n, int but = -1) { for (int i = 0; i < (int)s.t.size(); i++) if (i != but && _stricmp(s.t[i].name.c_str(), n.c_str()) == 0) return true; return false; }
static void setPalette(Set& s, int i) { const Theme& th = THEMES[s.theme]; for (int k = 0; k < C_COUNT; k++) { s.pal.c[k] = hexc(th.pals[i].c[k]); s.pal.m[k] = th.pals[i].m[k]; } }
static void makeSet(Set& s, int theme, u32 seed, int size = 1) {
    const Theme& th = THEMES[theme]; s.theme = theme; s.seed = seed; Rng r(seed); int style = r.i(CS_COUNT); s.t.clear();
    for (int o = 0; o < th.nrole; o++) { const int role = th.order[o], n = th.roles[role].n[size]; for (int v = 0; v < n; v++) { Tex t; makeTex(th, t, role, seed, style, v); if (th.roles[role].n[NSIZE - 1] > 1) t.name += "_" + std::to_string(v + 1); s.t.push_back(t); } }
}
