// saverroll.h - which knobs do something for a screensaver, and the dice for them. Included by gen.h.
#pragma once

static const int SV_ORDER[] = { R_TREND, R_KIND, R_LAYOUT, R_SIZE, R_PAL, R_MOTIF, R_MOTIF2, R_TINT, R_LOOK, R_FONT, R_FILL, R_SOLID, R_MAT, R_SPIN, R_BG, R_AMT, R_BIG, R_PACE, R_TRAIL, R_RES, R_SCR, R_FRAMES, R_DELAY, R_COLORS, R_PALM, R_DITHER, R_SEED };
static bool svUsed(const Recipe& r, int f) {
    const int k = r[R_KIND], L = r[R_LAYOUT], u = svDef(k).use; bool mot = (u & U_M) != 0, words = (u & U_W) != 0;
    if (k == KD_S_LOGO) { mot = L == 1 || L == 2; words = L != 1; } if (k == KD_S_FIREWORK) mot = L == 2; if (k == KD_S_AQUA) mot = L == 2; if (k == KD_S_FIRE) { mot = L == 2; words = L == 1; } if (k == KD_S_RAIN) words = L == 2; if (k == KD_S_TILES) { mot = L != 1; words = L == 0; }
    if (k == KD_S_WORMS) mot = words = L == 2; if (k == KD_S_CLOCK) { mot = L == 0; words = L == 1; } if (k == KD_S_OBJECT) mot = r[R_SOLID] == SH_MOTIF || r[R_SOLID] == SH_COIN || r[R_SOLID] == SH_TEXT || r[R_SOLID] == SH_CUBE;
    if (k == KD_S_GAMES) mot = L == 4; if (k == KD_S_SAND) mot = L == 0; if (k == KD_S_GARDEN) mot = L == 2; if (k == KD_S_TRAIN) mot = L != 1; if ((k == KD_S_EYES && L) || (k == KD_S_VIZ && (L == 1 || L == 2)) || (k == KD_S_PLANETS && L == 2) || (k == KD_S_SAND && L == 1)) if (f == R_AMT) return false;
    if ((k == KD_S_BOLT && L) || (k == KD_S_PLANETS && L == 2) || (k == KD_S_SAND && L)) if (f == R_BIG) return false;
    switch (f) {
    case R_TREND: case R_KIND: case R_LAYOUT: case R_SIZE: case R_PAL: case R_PACE: case R_RES: case R_SCR: case R_FRAMES: case R_DELAY: case R_COLORS: case R_PALM: case R_DITHER: case R_SEED: return true;
    case R_MOTIF: case R_TINT: case R_LOOK: return mot; case R_MOTIF2: return (u & U_2) != 0; case R_FONT: return words && k != KD_S_RAIN && k != KD_S_ERRORS; case R_FILL: return (u & U_I) && words; case R_SOLID: return (u & U_S) != 0; case R_MAT: case R_SPIN: return (u & U_A) != 0;
    case R_BG: return (u & U_B) != 0 && !(k == KD_S_WORMS && L != 2) && !(k == KD_S_MAZE && L == 0) && !(k == KD_S_BALLS && L == 2); case R_AMT: return (u & U_N) != 0 && !(k == KD_S_OBJECT && L == 2) && !(k == KD_S_BALLS && L == 2); case R_BIG: return (u & U_Z) != 0; case R_TRAIL: return (u & U_T) != 0 && !(k == KD_S_LOGO && r[R_BG] != B_NONE);
    }
    return false;
}
static bool svWords(const Recipe& r) { return r[R_KIND] == KD_S_RAIN ? r[R_LAYOUT] == 2 : r[R_KIND] == KD_S_ERRORS ? true : r[R_KIND] != KD_S_CLOCK && svUsed(r, R_FONT); }   // do the words show up anywhere?
static void rollSvField(Recipe& r, int f, const RollOpts& o, Rng& g) {
    const Trend& t = TR[std::min(r[R_TREND], NWEB - 1)]; const int k = r[R_KIND]; static const int MID[] = { 0, 1, 1, 2, 2, 2, 2, 3, 3, 4 };
    switch (f) {
    case R_LAYOUT: r[f] = g.i(fieldCount(r, f)); break; case R_SIZE: r[f] = g.ch(.8f) ? 0 : g.i(3); break; case R_PAL: r[f] = g.ch(.9f) ? t.pal0 + g.i(t.npal) : g.i((int)PALS.size()); break;
    case R_MOTIF: r[f] = g.ch(.55f) ? any(t.motifs, g) : g.ch(.75f) ? any(t.kin, g) : any(g_grown, g); break; case R_MOTIF2: r[f] = g.ch(.5f) ? any(t.motifs, g) : any(t.kin, g); break; case R_TINT: r[f] = g.ch(.72f) ? TM_OWN : g.ch(.7f) ? TM_STYLE : TM_MONO + g.i(TM_COUNT - TM_MONO); break;
    case R_LOOK: r[f] = g.ch(.6f) ? inkLook(g.i(1 << 20)) : any(t.looks, g); break; case R_FONT: r[f] = any(t.fonts, g); break; case R_FILL: r[f] = any(t.fills, g); break;
    case R_SOLID: { static const int A[] = { SH_MOTIF, SH_MOTIF, SH_MOTIF, SH_CUBE, SH_TORUS, SH_KNOT, SH_GEM, SH_BLOB, SH_SPIKES, SH_GLOBE, SH_TEAPOT, SH_SKULL, SH_COIN, SH_CD, SH_SMILEY }; r[f] = g.ch(.6f) ? A[g.i(cnt(A))] : 1 + g.i(SH_COUNT - 1); break; }
    case R_MAT: r[f] = any(t.mats, g); break; case R_SPIN: r[f] = k == KD_S_TEXT ? (g.ch(.45f) ? SP_TURN : g.ch(.5f) ? SP_SWAY : g.ch(.5f) ? SP_WOBBLE : SP_TUMBLE) : g.ch(.5f) ? SP_TUMBLE : g.i(SP_COUNT); break;
    case R_BG: { bool maybe = k == KD_S_FLOCK || k == KD_S_TEXT || k == KD_S_OBJECT || k == KD_S_MARQUEE || k == KD_S_LOGO || k == KD_S_CLOCK || k == KD_S_BALLS; if (maybe && g.ch(.66f)) { r[f] = B_NONE; break; } r[f] = g.ch(.25f) && !maybe ? B_P0 + g.i(B_COUNT - B_P0) : any(t.bgs, g); if (r[f] == B_NONE && !maybe) r[f] = B_CLOUDS; break; }
    case R_AMT: case R_BIG: case R_PACE: r[f] = MID[g.i(cnt(MID))]; break; case R_TRAIL: { static const int A[] = { 0, 1, 1, 2, 2, 2, 3 }; r[f] = A[g.i(cnt(A))]; break; } case R_RES: { static const int A[] = { 0, 1, 2, 3, 3, 3, 4, 5 }; r[f] = A[g.i(cnt(A))]; break; } case R_SCR: r[f] = g.ch(.68f) ? SF_NONE : 1 + g.i(SF_COUNT - 1); break;
    case R_FRAMES: r[f] = at(FRAMES, 32); break; case R_DELAY: r[f] = at(DELAYS, o.speed == 1 ? 25 : o.speed == 2 ? 12 : o.speed == 3 ? 5 : 8); break;
    case R_COLORS: { static const int A[] = { 16, 32, 64, 64, 128, 256, 256, 256 }; r[f] = o.maxColors ? o.maxColors - 1 : at(COLORS, A[g.i(cnt(A))]); break; }
    case R_PALM: r[f] = o.palm ? o.palm - 1 : g.ch(.84f) ? PM_ADAPT : g.ch(.6f) ? PM_WEB + g.i(2) : PM_GRAY + g.i(PM_COUNT - PM_GRAY); break;
    case R_DITHER: r[f] = o.dither ? o.dither - 1 : g.ch(.5f) ? DI_NONE : g.ch(.6f) ? DI_PATTERN : DI_COARSE; break; case R_SEED: r[f] = g.i(100000); break;
    default: r[f] = 0;
    }
}
