// model.h - what a song is made of, and the list of instruments.
//   Circle   one instrument on the map. Holds 16 patterns.
//   Pattern  one turn of the clock, split into 1..32 steps. turn says how long that takes (see SPINT).
//   Node     one part that plays something. Has its own effects.
//   Seq      which circles play, and which pattern each one has selected.
//   Block    a sequence on the track, played one or more times.
#pragma once
#include "base.h"

static const int MAXC = 48, PATS = 16, STEPS = 32, NOTES = 6, NFX = 4, KNOBS = 12;
static const int PPB = 48, BAR = 192;                                   // clock ticks per beat and per bar
// How fast a circle spins. 0..3: the whole trip is squeezed or stretched into a fixed time, however many steps there are.
// From 4 on every step has a note length, so the more steps, the longer the trip and the slower the hand.
static const int SPINS = 13, FITS = 4, SPIN16 = 8;
static const int SPINT[SPINS] = { 96, 192, 384, 768, 192, 96, 48, 24, 12, 6, 32, 16, 8 };
static const char* SPINNAME[SPINS] = { "fit 1/2 bar", "fit 1 bar", "fit 2 bars", "fit 4 bars", "1/1 steps", "1/2 steps", "1/4 steps", "1/8 steps", "1/16 steps", "1/32 steps", "1/4T steps", "1/8T steps", "1/16T steps" };
static inline bool pow2(int v) { return v >= 2 && !(v & (v - 1)); }
static const char* NOTENAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

struct Filt { u8 cut[2], res[2], type[2]; };                    // the LP [0] and HP [1] sliders. cut 0 is off, more takes more away
struct Fx { u8 type, p[3]; Filt flt; };
struct Node { u8 on, n, note[NOTES], vel, chance, rep; i8 pan, tune; float len; Fx fx[NFX]; Filt flt; };
struct Pattern { u8 div, turn; Node s[STEPS]; };               // nodes past div are kept but silent: they come back with more steps
static inline int turnLen(const Pattern& p) { return p.turn < FITS ? SPINT[p.turn] : SPINT[p.turn] * p.div; }      // in ticks
struct Circle {
    u8 used, inst, poly, mute, solo, mono, lo, range, unlocked, lowmono;      // unlocked: any number of steps, not just 2 4 8 16 32. lowmono: no stereo below 500 Hz
    char name[20]; float x, y, r, vol, pan, glide, k[KNOBS]; Fx fx[NFX]; Filt flt; Pattern p[PATS];
};
struct Seq { char name[16]; u8 bars; i8 pat[MAXC]; };
struct Block { u8 seq, rep; };
struct Project { float bpm, swing, master; int key, scale, snap, loop; std::vector<Circle> c; std::vector<Seq> seq; std::vector<Block> track; Fx mfx[NFX]; Filt mflt; };

struct ScaleDef { const char* name; u16 mask; };
static const ScaleDef SCALES[9] = {
    { "MAJOR", 0xAB5 }, { "MINOR", 0x5AD }, { "DORIAN", 0x6AD }, { "PHRYGIAN", 0x5AB }, { "HARM MIN", 0x9AD },
    { "PENTA MAJ", 0x295 }, { "PENTA MIN", 0x4A9 }, { "BLUES", 0x4E9 }, { "ALL 12", 0xFFF } };
static inline bool inScale(const Project& P, int note) { return SCALES[P.scale].mask >> ((note - P.key + 120) % 12) & 1; }
static inline int snapNote(const Project& P, int note) { if (!P.snap) return note; for (int d = 0; d < 12; d++) { if (inScale(P, note - d)) return note - d; if (inScale(P, note + d)) return note + d; } return note; }
static std::string noteName(int n) { char b[8]; snprintf(b, sizeof b, "%s%d", NOTENAME[n % 12], n / 12 - 1); return b; }

// ------------------------------------------------------------------ effects
enum { FX_NONE, FX_DRIVE, FX_CRUSH, FX_LP, FX_HP, FX_WAH, FX_DELAY, FX_REVERB, FX_CHORUS, FX_FLANGER, FX_PHASER, FX_TREM, FX_RING, FX_GATE, FX_PUMP, FX_COMP, FX_WIDE, FX_SHIFT, FX_TAPE, FX_COUNT };
struct FxDef { const char* name; const char* p[3]; u8 def[3]; };
static const FxDef FXD[FX_COUNT] = {
    { "- none -", { "", "", "" }, { 0, 0, 0 } },
    { "DRIVE", { "DRIVE", "TONE", "MIX" }, { 110, 170, 255 } },
    { "CRUSH", { "BITS", "RATE", "MIX" }, { 90, 80, 255 } },
    { "LOWPASS", { "CUTOFF", "RESO", "MIX" }, { 130, 90, 255 } },
    { "HIGHPASS", { "CUTOFF", "RESO", "MIX" }, { 90, 60, 255 } },
    { "WAH", { "RATE", "DEPTH", "RESO" }, { 128, 170, 150 } },
    { "DELAY", { "TIME", "REPEATS", "MIX" }, { 115, 110, 90 } },
    { "REVERB", { "SIZE", "DAMP", "MIX" }, { 170, 90, 90 } },
    { "CHORUS", { "RATE", "DEPTH", "MIX" }, { 70, 120, 128 } },
    { "FLANGER", { "RATE", "DEPTH", "FEEDBK" }, { 50, 160, 160 } },
    { "PHASER", { "RATE", "DEPTH", "MIX" }, { 60, 180, 128 } },
    { "TREMOLO", { "RATE", "DEPTH", "SPREAD" }, { 150, 170, 0 } },
    { "RING MOD", { "FREQ", "WARBLE", "MIX" }, { 120, 0, 140 } },
    { "CHOPPER", { "RATE", "WIDTH", "DEPTH" }, { 200, 128, 255 } },
    { "PUMP", { "RATE", "DEPTH", "CURVE" }, { 90, 190, 110 } },
    { "SQUASH", { "SQUEEZE", "RELEASE", "GAIN" }, { 130, 90, 128 } },
    { "WIDEN", { "WIDTH", "OFFSET", "" }, { 200, 60, 0 } },
    { "PITCH", { "SEMIS", "GRAIN", "MIX" }, { 255, 110, 128 } },
    { "TAPE", { "WOW", "AGE", "HEAT" }, { 110, 110, 110 } },
};
// the clocked effects pick their speed from this list (in beats)
static const float SYNC[10] = { 4, 2, 1.5f, 1, 0.75f, 0.5f, 1 / 3.0f, 0.25f, 1 / 6.0f, 0.125f };
static const char* SYNCNAME[10] = { "1/1", "1/2", "1/4.", "1/4", "1/8.", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static inline int syncIdx(u8 v) { return clampi(v * 10 / 256, 0, 9); }
static inline bool fxAny(const Fx* f) { for (int i = 0; i < NFX; i++) if (f[i].type) return true; return false; }
static std::string fxText(int type, int i, u8 v) {
    char b[24];
    if (i == 0 && (type == FX_WAH || type == FX_DELAY || type == FX_TREM || type == FX_GATE || type == FX_PUMP)) return SYNCNAME[syncIdx(v)];
    if (type == FX_SHIFT && i == 0) snprintf(b, sizeof b, "%+d", (int)lroundf(v / 255.0f * 24) - 12);
    else if ((type == FX_LP || type == FX_HP) && i == 0) { float f = 40 * exp2f(v / 255.0f * 8.9f); if (f < 1000) snprintf(b, sizeof b, "%.0f Hz", f); else snprintf(b, sizeof b, "%.1f kHz", f / 1000); }
    else if (type == FX_CRUSH && i == 0) snprintf(b, sizeof b, "%.1f bit", 12 - v / 255.0f * 10.5f);
    else if (type == FX_RING && i == 0) snprintf(b, sizeof b, "%.0f Hz", 20 * exp2f(v / 255.0f * 7.6f));
    else snprintf(b, sizeof b, "%d%%", (int)lroundf(v / 2.55f));
    return b;
}

// ------------------------------------------------------------------ filter curves, for LP and HP alike
enum { CV_12, CV_6, CV_24, CV_48, CV_LADDER, CV_ACID, CV_SCREAM, CV_SHELF, CV_BUMP, CV_TWIN, CV_NOTCH, CV_BAND, CV_PHASE, CV_VOWEL, CV_COMBP, CV_COMBN, CV_COMBF, CV_METAL, CV_ALIAS, CV_FOLD, CV_COUNT };
struct CurveDef { const char *name, *full; };
static const CurveDef CURVE[CV_COUNT] = {
    { "12 dB", "12 dB   clean" }, { "6 dB", "6 dB   gentle" }, { "24 dB", "24 dB   steep" }, { "48 dB", "48 dB   brick wall" }, { "LADDER", "LADDER   fat, sings with RES" }, { "ACID", "ACID   driven, squelchy" }, { "SCREAM", "SCREAM   dirty, howls" },
    { "SHELF", "SHELF   turns down, not off" }, { "BUMP", "BUMP   a hill before the drop" }, { "TWIN", "TWIN   two peaks" }, { "NOTCH", "NOTCH   a hole at the cutoff" }, { "BAND", "BAND   only what's near" }, { "PHASE", "PHASE   three phaser notches" }, { "VOWEL", "VOWEL   oo oh ah eh ee" },
    { "COMB +", "COMB +   rings at the cutoff" }, { "COMB -", "COMB -   rings hollow" }, { "TEETH", "TEETH   comb of deep notches" }, { "METAL", "METAL   comb gone clangy" }, { "ALIAS", "ALIAS   sample and hold" }, { "FOLD", "FOLD   wavefolder" } };
static inline bool filtOn(const Filt& f) { return f.cut[0] || f.cut[1]; }

// ------------------------------------------------------------------ instruments
enum { K_KICK, K_SNARE, K_HAT, K_BLIP, K_SWEEP, K_SUB, K_FM, K_KS, K_MODAL, K_ORGAN, K_VOX, K_808, K_COUNT };
enum { CAT_DRUM, CAT_PERC, CAT_BASS, CAT_KEYS, CAT_POLY, CAT_LEAD, CAT_PLUCK, CAT_MALLET, CAT_FX, CAT_808, CAT_COUNT };
static const char* CATNAME[CAT_COUNT] = { "DRUMS", "PERCUSSION", "BASS", "KEYS", "POLY + PADS", "LEADS", "PLUCKS", "MALLETS + BELLS", "NOISES", "808S" };
static const u32 CATCOL[CAT_COUNT] = { 0xE8563F, 0xF0A33A, 0x8F6BE8, 0x4FA7E0, 0x3FC1A0, 0xE86AA6, 0xA8CC4A, 0xF2DC6B, 0xA9AEB8, 0xD25CF0 };
// the tabs over the instrument list. A new genre is a name here, its drawers in catGenre and its sounds in PRE
enum { G_TRAP, G_BASICS, G_COUNT };
static const char* GENRE[G_COUNT] = { "TRAP", "BASICS" };
static inline int catGenre(int cat) { return cat == CAT_808 ? G_TRAP : G_BASICS; }
static const char* KNOBNAME[K_COUNT][KNOBS] = {
    { "TUNE", "CLICK", "DECAY", "SWEEP", "DRIVE", "NOISE", "SPEED", "HOLD" },
    { "TUNE", "BODY", "DECAY", "RING", "TONE", "RESO", "NOISE", "SPREAD" },
    { "TUNE", "ATTACK", "DECAY", "BITE", "TONE", "RESO", "METAL", "LOOSE" },
    { "TUNE", "CLICK", "DECAY", "GAP", "TONE", "RESO", "SHAPE", "BEND" },
    { "TUNE", "ATTACK", "LENGTH", "TAIL", "TONE", "RESO", "PITCHED", "SWEEP" },
    { "TUNE", "ATTACK", "DECAY", "RELEASE", "TONE", "RESO", "SHAPE", "DETUNE" },
    { "TUNE", "ATTACK", "DECAY", "RELEASE", "TONE", "RATIO", "SHAPE", "VIBRATO" },
    { "TUNE", "PICK", "DECAY", "RELEASE", "TONE", "BODY", "SPOT", "DETUNE" },
    { "TUNE", "STRIKE", "DECAY", "RELEASE", "TONE", "STRETCH", "SHAPE", "SHIMMER" },
    { "TUNE", "ATTACK", "CLICK", "RELEASE", "TONE", "DIRT", "SHAPE", "ROTOR" },
    { "TUNE", "ATTACK", "BREATH", "RELEASE", "TONE", "RESO", "VOWEL", "VIBRATO" },
    { "TUNE", "PUNCH", "DECAY", "HOLD", "TONE", "DRIVE", "SHAPE", "WIDTH", "CLICK", "SPEED", "GRIT", "DROP" },
};
// a, d, s, r = envelope (seconds, level); cut, res, fe, fd = filter (Hz, 0..1, envelope octaves, envelope seconds)
// q depends on the kind:
//   KICK   end Hz, sweep octaves, sweep speed, click, drive, noise, noise decay
//   SNARE  tone Hz, tone level, tone decay, noise level, bursts, burst gap, highpass share
//   HAT    metal share, base Hz ratio, wash
//   BLIP   Hz 1, Hz 2, level 2, square share, noise, bend octaves
//   SWEEP  from Hz, to Hz, noise share, tone share, uses the node's length
//   SUB    wave 1, wave 2 (0 saw 1 pulse 2 tri 3 sine), mix 2, interval 2, pulse width, unison, detune cents, sub, noise, vibrato cents, filter lfo octaves, lfo Hz (< 0: per beat)
//   FM     ratio 1, index 1, index decay, ratio 2, index 2, level 2, feedback, vibrato cents, tremolo, index floor
//   KS     brightness, pick softness, ring seconds, body Hz, body level
//   MODAL  partial table, strike noise, shimmer cents
//   ORGAN  drawbars 16 5 8 4 2.6 2 1.6 1.3 1, click
//   VOX    vowel, breath, vibrato cents, voices
//   808    punch octaves, punch speed, click, drive, shape, hold seconds, saw, grit, width above 500 Hz, drop semitones, kind of dirt (0 warm 1 clipped 2 folded 3 tube)
struct Preset { const char* name; u8 cat, kind, poly, lo, range; float lev, a, d, s, r, cut, res, fe, fd, q[12]; };
static const Preset PRE[] = {
    { "KICK", CAT_DRUM, K_KICK, 0, 48, 12, 0.90f, 0, 0.16f, 0, 0, 0, 0, 0, 0, { 48, 2.3f, 42, 0.35f, 1.5f, 0.05f, 0.01f } },
    { "KICK HARD", CAT_DRUM, K_KICK, 0, 48, 12, 0.80f, 0, 0.20f, 0, 0, 0, 0, 0, 0, { 50, 3.2f, 34, 0.7f, 5.0f, 0.12f, 0.02f } },
    { "KICK 808", CAT_DRUM, K_KICK, 0, 48, 12, 0.85f, 0, 0.62f, 0, 0, 0, 0, 0, 0, { 46, 1.4f, 60, 0.2f, 1.6f, 0.0f, 0.01f } },
    { "KICK SOFT", CAT_DRUM, K_KICK, 0, 48, 12, 0.95f, 0, 0.12f, 0, 0, 0, 0, 0, 0, { 54, 1.5f, 50, 0.08f, 1.0f, 0.03f, 0.03f } },
    { "SNARE", CAT_DRUM, K_SNARE, 0, 48, 12, 0.90f, 0, 0.12f, 0, 0, 3200, 0.10f, 0, 0, { 185, 0.7f, 0.07f, 0.8f, 1, 0, 0.55f } },
    { "SNARE 808", CAT_DRUM, K_SNARE, 0, 48, 12, 0.90f, 0, 0.09f, 0, 0, 4500, 0.05f, 0, 0, { 175, 0.9f, 0.10f, 0.5f, 1, 0, 0.8f } },
    { "SNARE CRACK", CAT_DRUM, K_SNARE, 0, 48, 12, 0.80f, 0, 0.17f, 0, 0, 2100, 0.35f, 0, 0, { 235, 0.8f, 0.05f, 1.0f, 1, 0, 0.35f } },
    { "BRUSH", CAT_DRUM, K_SNARE, 0, 48, 12, 1.10f, 0.02f, 0.10f, 0, 0, 3800, 0.0f, 0, 0, { 200, 0.12f, 0.04f, 0.6f, 1, 0, 0.5f } },
    { "CLAP", CAT_DRUM, K_SNARE, 0, 48, 12, 1.10f, 0, 0.11f, 0, 0, 1500, 0.45f, 0, 0, { 200, 0, 0.05f, 1.0f, 4, 0.011f, 0.1f } },
    { "SNAP", CAT_DRUM, K_SNARE, 0, 48, 12, 1.10f, 0, 0.035f, 0, 0, 2300, 0.75f, 0, 0, { 900, 0.15f, 0.02f, 1.0f, 2, 0.012f, 0.05f } },
    { "HAT", CAT_DRUM, K_HAT, 0, 48, 12, 0.80f, 0, 0.032f, 0, 0, 8500, 0.2f, 0, 0, { 0.6f, 1.0f, 0 } },
    { "HAT OPEN", CAT_DRUM, K_HAT, 0, 48, 12, 0.70f, 0, 0.20f, 0, 0, 8000, 0.2f, 0, 0, { 0.6f, 1.0f, 0.1f } },
    { "RIDE", CAT_DRUM, K_HAT, 0, 48, 12, 0.60f, 0, 0.50f, 0, 0, 6200, 0.35f, 0, 0, { 0.88f, 1.35f, 0.15f } },
    { "CRASH", CAT_DRUM, K_HAT, 0, 48, 12, 0.70f, 0.002f, 0.80f, 0, 0, 5200, 0.05f, 0, 0, { 0.42f, 1.15f, 0.6f } },
    { "TOM", CAT_DRUM, K_KICK, 0, 48, 12, 0.85f, 0, 0.22f, 0, 0, 0, 0, 0, 0, { 98, 0.7f, 16, 0.15f, 1.3f, 0.12f, 0.05f } },

    { "CONGA", CAT_PERC, K_KICK, 0, 48, 12, 0.80f, 0, 0.13f, 0, 0, 0, 0, 0, 0, { 205, 0.35f, 50, 0.3f, 1.0f, 0.15f, 0.012f } },
    { "BONGO", CAT_PERC, K_KICK, 0, 48, 12, 0.75f, 0, 0.06f, 0, 0, 0, 0, 0, 0, { 390, 0.3f, 60, 0.35f, 1.0f, 0.15f, 0.008f } },
    { "RIM", CAT_PERC, K_BLIP, 0, 48, 12, 0.90f, 0, 0.014f, 0, 0, 2400, 0.4f, 0, 0, { 1720, 480, 0.7f, 0.3f, 0.5f, 0 } },
    { "CLAVE", CAT_PERC, K_BLIP, 0, 48, 12, 0.60f, 0, 0.04f, 0, 0, 2600, 0.5f, 0, 0, { 2480, 2480, 0, 0, 0.1f, 0 } },
    { "WOOD BLOCK", CAT_PERC, K_BLIP, 0, 48, 12, 0.80f, 0, 0.035f, 0, 0, 1100, 0.5f, 0, 0, { 820, 1270, 0.5f, 0.2f, 0.3f, 0.2f } },
    { "COWBELL", CAT_PERC, K_BLIP, 0, 48, 12, 0.70f, 0, 0.11f, 0, 0, 1700, 0.45f, 0, 0, { 540, 800, 1.0f, 1.0f, 0, 0 } },
    { "TRIANGLE", CAT_PERC, K_HAT, 0, 48, 12, 0.50f, 0, 0.45f, 0, 0, 5400, 0.85f, 0, 0, { 1.0f, 2.1f, 0 } },
    { "SHAKER", CAT_PERC, K_HAT, 0, 48, 12, 0.80f, 0.018f, 0.035f, 0, 0, 6500, 0.3f, 0, 0, { 0.0f, 1.0f, 0 } },
    { "TAMBOURINE", CAT_PERC, K_HAT, 0, 48, 12, 0.70f, 0.004f, 0.075f, 0, 0, 9000, 0.5f, 0, 0, { 0.45f, 2.4f, 0.12f } },

    { "SUB BASS", CAT_BASS, K_SUB, 1, 33, 12, 0.70f, 0.006f, 0.4f, 0.9f, 0.07f, 420, 0, 1.0f, 0.08f, { 3, 2, 0.3f, 0, 0.5f, 1, 0, 0, 0, 0, 0, 1 } },
    { "ACID", CAT_BASS, K_SUB, 1, 33, 24, 0.60f, 0.002f, 0.28f, 0.30f, 0.04f, 300, 0.80f, 3.3f, 0.15f, { 0, 1, 0.1f, 0, 0.5f, 1, 0, 0, 0, 0, 0, 1 } },
    { "REESE", CAT_BASS, K_SUB, 1, 33, 12, 0.60f, 0.008f, 0.5f, 0.95f, 0.10f, 900, 0.12f, 0.4f, 0.3f, { 0, 0, 0, 0, 0.5f, 3, 24, 0.5f, 0, 0, 0.7f, 0.31f } },
    { "WOBBLE", CAT_BASS, K_SUB, 1, 33, 12, 0.60f, 0.004f, 0.5f, 0.95f, 0.06f, 420, 0.55f, 0, 0.3f, { 0, 1, 0.5f, 0, 0.45f, 1, 9, 0.5f, 0, 0, 1.8f, -2 } },
    { "SQUARE BASS", CAT_BASS, K_SUB, 1, 33, 12, 0.55f, 0.002f, 0.22f, 0.5f, 0.05f, 700, 0.25f, 1.6f, 0.12f, { 1, 1, 0.3f, -12, 0.5f, 1, 4, 0, 0, 0, 0, 1 } },
    { "RUBBER BASS", CAT_BASS, K_FM, 1, 33, 12, 0.65f, 0.002f, 0.5f, 0.3f, 0.06f, 0, 0, 0, 0, { 1, 3.2f, 0.10f, 2, 0, 0, 0.2f, 0, 0, 0.25f } },
    { "PICK BASS", CAT_BASS, K_KS, 1, 33, 12, 0.90f, 0, 0, 0, 0.05f, 0, 0, 0, 0, { 0.45f, 0.55f, 3.0f, 110, 0.5f } },

    { "PIANO", CAT_KEYS, K_MODAL, 1, 57, 24, 0.55f, 0, 1.6f, 0, 0.12f, 0, 0, 0, 0, { 0, 0.25f, 3 } },
    { "E-PIANO", CAT_KEYS, K_FM, 1, 57, 24, 0.50f, 0.002f, 1.4f, 0, 0.16f, 0, 0, 0, 0, { 1, 1.1f, 0.35f, 14, 0.35f, 0.25f, 0, 0, 0.18f, 0.2f } },
    { "ORGAN", CAT_KEYS, K_ORGAN, 1, 57, 24, 0.40f, 0.004f, 1, 1, 0.05f, 0, 0, 0, 0, { 0.7f, 0.5f, 1.0f, 0.6f, 0.15f, 0.25f, 0.05f, 0.05f, 0.2f, 0.3f } },
    { "CLAV", CAT_KEYS, K_KS, 1, 45, 24, 0.80f, 0, 0, 0, 0.03f, 0, 0, 0, 0, { 0.9f, 0.05f, 1.2f, 900, 0.5f } },
    { "HARPSICHORD", CAT_KEYS, K_KS, 1, 57, 24, 0.80f, 0, 0, 0, 0.08f, 0, 0, 0, 0, { 0.97f, 0.0f, 2.4f, 2200, 0.35f } },

    { "POLY SAW", CAT_POLY, K_SUB, 1, 57, 24, 0.45f, 0.004f, 0.6f, 0.6f, 0.22f, 1500, 0.15f, 1.5f, 0.35f, { 0, 0, 0.8f, 0, 0.5f, 1, 9, 0.2f, 0, 0, 0, 1 } },
    { "SUPERSAW", CAT_POLY, K_SUB, 1, 57, 24, 0.45f, 0.006f, 0.8f, 0.8f, 0.30f, 5200, 0.05f, 0.7f, 0.4f, { 0, 0, 0, 0, 0.5f, 7, 26, 0.15f, 0, 0, 0, 1 } },
    { "WARM PAD", CAT_POLY, K_SUB, 1, 57, 24, 0.50f, 0.55f, 1.5f, 0.85f, 1.10f, 900, 0.1f, 0.6f, 1.2f, { 1, 0, 0.7f, 0, 0.4f, 1, 11, 0.35f, 0.01f, 4, 0.5f, 0.23f } },
    { "STRINGS", CAT_POLY, K_SUB, 1, 57, 24, 0.45f, 0.18f, 1.0f, 0.9f, 0.40f, 2600, 0.05f, 0.4f, 0.8f, { 0, 0, 0, 0, 0.5f, 5, 15, 0, 0.015f, 6, 0, 1 } },
    { "GLASS PAD", CAT_POLY, K_FM, 1, 57, 24, 0.45f, 0.30f, 2.0f, 0.7f, 1.20f, 0, 0, 0, 0, { 3.01f, 0.7f, 2.0f, 2.002f, 0.5f, 0.6f, 0, 5, 0.1f, 0.4f } },
    { "CHOIR", CAT_POLY, K_VOX, 1, 57, 24, 0.55f, 0.16f, 1, 1, 0.45f, 0, 0, 0, 0, { 0.7f, 0.10f, 9, 3 } },
    { "BRASS", CAT_POLY, K_SUB, 1, 57, 24, 0.45f, 0.035f, 0.5f, 0.75f, 0.12f, 700, 0.2f, 2.0f, 0.5f, { 0, 0, 0.9f, 0, 0.5f, 1, 7, 0, 0.01f, 5, 0, 1 } },
    { "HOUSE STAB", CAT_POLY, K_SUB, 1, 57, 24, 0.50f, 0.001f, 0.18f, 0.0f, 0.12f, 1100, 0.35f, 2.6f, 0.10f, { 0, 1, 0.7f, 0, 0.3f, 1, 8, 0.4f, 0, 0, 0, 1 } },

    { "SAW LEAD", CAT_LEAD, K_SUB, 1, 69, 24, 0.50f, 0.004f, 0.4f, 0.8f, 0.10f, 3200, 0.25f, 1.0f, 0.2f, { 0, 0, 0.8f, 0, 0.5f, 1, 12, 0.2f, 0, 9, 0, 1 } },
    { "CHIP SQUARE", CAT_LEAD, K_SUB, 1, 69, 24, 0.40f, 0.001f, 0.3f, 0.6f, 0.03f, 16000, 0, 0, 0.1f, { 1, 1, 0, 0, 0.25f, 1, 0, 0, 0, 7, 0, 1 } },
    { "CHIP TRI", CAT_LEAD, K_SUB, 1, 57, 24, 0.60f, 0.001f, 0.3f, 0.9f, 0.03f, 16000, 0, 0, 0.1f, { 2, 2, 0, 0, 0.5f, 1, 0, 0, 0, 0, 0, 1 } },
    { "THEREMIN", CAT_LEAD, K_SUB, 1, 69, 24, 0.55f, 0.06f, 0.4f, 0.95f, 0.18f, 3000, 0, 0, 0.1f, { 3, 2, 0.25f, 0, 0.5f, 1, 0, 0, 0.004f, 32, 0, 1 } },
    { "FLUTE", CAT_LEAD, K_SUB, 1, 69, 24, 0.55f, 0.05f, 0.3f, 0.8f, 0.10f, 1500, 0.1f, 0.8f, 0.08f, { 2, 3, 0.4f, 12, 0.5f, 1, 0, 0, 0.09f, 12, 0, 1 } },
    { "FM SCREAM", CAT_LEAD, K_FM, 1, 57, 24, 0.45f, 0.003f, 0.6f, 0.8f, 0.10f, 0, 0, 0, 0, { 2, 3.5f, 0.6f, 1, 1.5f, 0.5f, 0.6f, 14, 0, 0.6f } },

    { "PLUCK", CAT_PLUCK, K_SUB, 1, 57, 24, 0.55f, 0.001f, 0.20f, 0.0f, 0.14f, 900, 0.3f, 2.8f, 0.08f, { 0, 1, 0.5f, 0, 0.5f, 1, 7, 0, 0, 0, 0, 1 } },
    { "GUITAR", CAT_PLUCK, K_KS, 1, 45, 24, 0.90f, 0, 0, 0, 0.10f, 0, 0, 0, 0, { 0.6f, 0.35f, 3.2f, 190, 0.5f } },
    { "HARP", CAT_PLUCK, K_KS, 1, 57, 24, 0.90f, 0, 0, 0, 0.90f, 0, 0, 0, 0, { 0.45f, 0.6f, 3.0f, 300, 0.3f } },
    { "KOTO", CAT_PLUCK, K_KS, 1, 57, 24, 0.80f, 0, 0, 0, 0.35f, 0, 0, 0, 0, { 0.85f, 0.15f, 1.5f, 520, 0.7f } },

    { "MARIMBA", CAT_MALLET, K_MODAL, 1, 57, 24, 0.70f, 0, 0.32f, 0, 1.0f, 0, 0, 0, 0, { 1, 0.3f, 0 } },
    { "KALIMBA", CAT_MALLET, K_MODAL, 1, 69, 24, 0.65f, 0, 0.55f, 0, 1.0f, 0, 0, 0, 0, { 2, 0.4f, 0 } },
    { "VIBES", CAT_MALLET, K_MODAL, 1, 57, 24, 0.55f, 0, 1.8f, 0, 0.35f, 0, 0, 0, 0, { 3, 0.08f, 2 } },
    { "GLOCKENSPIEL", CAT_MALLET, K_MODAL, 1, 81, 24, 0.45f, 0, 0.9f, 0, 1.2f, 0, 0, 0, 0, { 4, 0.1f, 0 } },
    { "STEEL DRUM", CAT_MALLET, K_MODAL, 1, 57, 24, 0.55f, 0, 0.45f, 0, 0.4f, 0, 0, 0, 0, { 5, 0.12f, 6 } },
    { "TUBE BELL", CAT_MALLET, K_MODAL, 1, 57, 24, 0.45f, 0, 2.4f, 0, 1.5f, 0, 0, 0, 0, { 6, 0.12f, 3 } },
    { "GONG", CAT_MALLET, K_MODAL, 1, 45, 12, 0.45f, 0, 3.0f, 0, 2.5f, 0, 0, 0, 0, { 7, 0.1f, 9 } },
    { "FM BELL", CAT_MALLET, K_FM, 1, 69, 24, 0.45f, 0.001f, 1.3f, 0, 0.9f, 0, 0, 0, 0, { 3.5f, 2.0f, 0.5f, 2, 0, 0.2f, 0, 0, 0, 0.05f } },

    { "ZAP", CAT_FX, K_KICK, 0, 48, 12, 0.60f, 0, 0.09f, 0, 0, 0, 0, 0, 0, { 110, 5.5f, 22, 0, 1.8f, 0, 0.01f } },
    { "RISER", CAT_FX, K_SWEEP, 0, 48, 12, 0.45f, 0, 0, 0, 0.08f, 0, 0.45f, 0, 0, { 250, 9000, 1.0f, 0.15f, 1 } },
    { "DROP", CAT_FX, K_SWEEP, 0, 48, 12, 0.50f, 0, 1.6f, 0, 0.10f, 0, 0.3f, 0, 0, { 6000, 60, 0.8f, 0.5f, 0 } },
    { "IMPACT", CAT_FX, K_KICK, 0, 48, 12, 0.80f, 0, 0.75f, 0, 0, 0, 0, 0, 0, { 36, 2.2f, 9, 0.6f, 2.5f, 0.7f, 0.45f } },
    { "SIREN", CAT_FX, K_SWEEP, 0, 48, 12, 0.35f, 0, 0, 0, 0.10f, 0, 0.1f, 0, 0, { 500, 1500, 0.0f, 1.0f, 1 } },
    { "STATIC", CAT_FX, K_BLIP, 0, 48, 12, 0.60f, 0, 0.12f, 0, 0, 3000, 0.1f, 0, 0, { 60, 90, 1.0f, 1.0f, 1.6f, 2.0f } },

    { "808 CLASSIC", CAT_808, K_808, 1, 33, 24, 0.85f, 0, 0.55f, 0, 0, 3500, 0, 0, 0, { 1.3f, 45, 0.25f, 1.5f, 0.05f, 0.05f, 0, 0, 0.15f, 0, 0 } },
    { "808 SHORT", CAT_808, K_808, 1, 33, 24, 0.90f, 0, 0.13f, 0, 0, 3500, 0, 0, 0, { 1.5f, 55, 0.35f, 1.8f, 0.08f, 0.03f, 0, 0, 0.15f, 0, 0 } },
    { "808 STAB", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 0.06f, 0, 0, 6000, 0.1f, 0, 0, { 2.0f, 70, 0.5f, 4.0f, 0.25f, 0.06f, 0, 0.05f, 0.4f, 0, 1 } },
    { "808 KNOCK", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 0.28f, 0, 0, 5000, 0, 0, 0, { 2.9f, 38, 0.8f, 2.6f, 0.05f, 0.02f, 0, 0.08f, 0.2f, 0, 0 } },
    { "808 BOOM", CAT_808, K_808, 1, 33, 24, 0.90f, 0, 1.10f, 0, 0, 1400, 0, 0, 0, { 1.0f, 26, 0.12f, 1.4f, 0.04f, 0.25f, 0, 0, 0.1f, 0, 0 } },
    { "808 CATHEDRAL", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 0.90f, 0, 0, 3000, 0, 0, 0, { 1.6f, 32, 0.5f, 2.4f, 0.12f, 0.10f, 0, 0.05f, 0.4f, 0, 0 } },
    { "808 LONG", CAT_808, K_808, 1, 33, 24, 0.85f, 0, 1.60f, 0, 0, 2500, 0, 0, 0, { 1.1f, 45, 0.2f, 1.7f, 0.08f, 0.35f, 0, 0, 0.15f, 0, 0 } },
    { "808 MELLOW", CAT_808, K_808, 1, 33, 24, 0.95f, 0.012f, 0.70f, 0, 0, 380, 0, 0, 0, { 0.4f, 40, 0, 0.7f, 0, 0.10f, 0, 0, 0, 0, 0 } },
    { "808 VELVET", CAT_808, K_808, 1, 33, 24, 0.90f, 0.006f, 0.80f, 0, 0, 1000, 0, 0, 0, { 0.6f, 35, 0.05f, 1.2f, 0.22f, 0.12f, 0, 0.02f, 0.35f, 0, 3 } },
    { "808 WARM", CAT_808, K_808, 1, 33, 24, 0.85f, 0.002f, 0.65f, 0, 0, 1800, 0, 0, 0, { 1.0f, 40, 0.15f, 2.2f, 0.10f, 0.08f, 0, 0, 0.2f, 0, 3 } },
    { "808 DIRTY", CAT_808, K_808, 1, 33, 24, 0.75f, 0, 0.55f, 0, 0, 4500, 0.05f, 0, 0, { 1.5f, 45, 0.35f, 6.0f, 0.20f, 0.08f, 0, 0.12f, 0.5f, 0, 0 } },
    { "808 CLIPPED", CAT_808, K_808, 1, 33, 24, 0.70f, 0, 0.45f, 0, 0, 7000, 0, 0, 0, { 1.8f, 50, 0.4f, 9.0f, 0.05f, 0.06f, 0, 0, 0.5f, 0, 1 } },
    { "808 FOLDED", CAT_808, K_808, 1, 33, 24, 0.75f, 0, 0.60f, 0, 0, 5000, 0, 0, 0, { 1.2f, 40, 0.3f, 4.5f, 0.10f, 0.05f, 0, 0, 0.6f, 0, 2 } },
    { "808 BLOWN", CAT_808, K_808, 1, 33, 24, 0.70f, 0, 0.50f, 0, 0, 6500, 0.1f, 0, 0, { 1.8f, 42, 0.5f, 18.0f, 0.35f, 0.10f, 0, 0.30f, 0.6f, 0, 1 } },
    { "808 CRUSHED", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 0.50f, 0, 0, 5000, 0, 0, 0, { 1.5f, 45, 0.3f, 2.5f, 0.15f, 0.06f, 0, 0, 0.5f, 0, 0 } },
    { "808 LO-FI", CAT_808, K_808, 1, 33, 24, 0.85f, 0, 0.42f, 0, 0, 2500, 0, 0, 0, { 1.2f, 40, 0.3f, 2.0f, 0.12f, 0.05f, 0, 0.15f, 0.2f, 1.0f, 3 } },
    { "808 SPACE", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 0.45f, 0, 0, 4000, 0, 0, 0, { 1.6f, 45, 0.6f, 3.0f, 0.20f, 0.05f, 0, 0.05f, 0.5f, 0, 0 } },
    { "808 REESE", CAT_808, K_808, 1, 33, 24, 0.75f, 0.002f, 0.90f, 0, 0, 1600, 0.2f, 0, 0, { 0.7f, 45, 0.1f, 2.2f, 0.15f, 0.25f, 0.8f, 0, 0.9f, 0, 0 } },
    { "808 GLIDE", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 1.00f, 0, 0, 3200, 0, 0, 0, { 0.9f, 50, 0.2f, 3.2f, 0.12f, 0.20f, 0, 0, 0.3f, 0, 0 } },
    { "808 METAL", CAT_808, K_808, 1, 33, 24, 0.80f, 0, 0.50f, 0, 0, 7000, 0, 0, 0, { 2.2f, 40, 0.7f, 5.0f, 0.40f, 0.05f, 0, 0.10f, 0.6f, 0, 2 } },
};
static const int NPRE = sizeof PRE / sizeof PRE[0];
static int findPre(const char* n) { for (int i = 0; i < NPRE; i++) if (!strcmp(PRE[i].name, n)) return i; return -1; }

// the glide, filters and effects some sounds come with. Filters are { LP, HP } amounts, { LP, HP } resonance, { LP, HP } curves.
// The echoes keep their hands off the sub: an HP on a delay, reverb or chorus slot only touches what the effect adds
struct Kit { const char* name; float glide; Filt flt; Fx fx[NFX]; };
static const Kit KITS[] = {
    { "808 KNOCK", 0, {}, { { FX_COMP, { 110, 70, 120 } } } },
    { "808 BOOM", 0, {}, { { FX_REVERB, { 110, 170, 60 }, { { 70, 101 } } } } },
    { "808 CATHEDRAL", 0, {}, { { FX_REVERB, { 230, 60, 170 }, { { 30, 101 } } } } },
    { "808 VELVET", 0, {}, { { FX_CHORUS, { 60, 110, 150 }, { { 0, 129 } } } } },
    { "808 WARM", 0, {}, { { FX_TAPE, { 30, 60, 90 } } } },
    { "808 DIRTY", 0, { { 50, 0 }, { 40, 0 }, { CV_LADDER, 0 } }, { { FX_WIDE, { 140, 40, 0 } } } },
    { "808 CLIPPED", 0, { { 48, 0 }, { 0, 0 }, { CV_48, 0 } }, {} },
    { "808 FOLDED", 0, { { 62, 0 }, { 150, 0 }, { CV_ACID, 0 } }, { { FX_CHORUS, { 70, 130, 130 }, { { 0, 129 } } } } },
    { "808 BLOWN", 0, {}, { { FX_DRIVE, { 140, 150, 200 } }, { FX_COMP, { 100, 80, 90 } }, { FX_WIDE, { 110, 40, 0 } } } },
    { "808 CRUSHED", 0, {}, { { FX_CRUSH, { 165, 85, 255 } }, { FX_REVERB, { 110, 90, 70 }, { { 0, 129 } } } } },
    { "808 LO-FI", 0, { { 68, 0 }, { 200, 0 }, { CV_ALIAS, 0 } }, { { FX_CRUSH, { 125, 60, 220 } }, { FX_TAPE, { 90, 150, 100 } } } },
    { "808 SPACE", 0, {}, { { FX_DELAY, { 115, 130, 130 }, { { 40, 115 } } }, { FX_REVERB, { 215, 70, 120 }, { { 0, 115 } } } } },
    { "808 REESE", 0, {}, { { FX_PHASER, { 50, 160, 110 } }, { FX_WIDE, { 100, 30, 0 } } } },
    { "808 GLIDE", 0.55f, {}, { { FX_DRIVE, { 60, 140, 150 } } } },
    { "808 METAL", 0, { { 80, 0 }, { 190, 0 }, { CV_METAL, 0 } }, { { FX_REVERB, { 150, 60, 90 }, { { 0, 129 } } }, { FX_CRUSH, { 60, 70, 110 } } } },
};
static inline bool is808(int inst) { return PRE[inst].kind == K_808; }
static Kit kitOf(int inst) { for (const Kit& k : KITS) if (!strcmp(k.name, PRE[inst].name)) return k; Kit z; memset(&z, 0, sizeof z); return z; }

static Node emptyNode() { Node n; memset(&n, 0, sizeof n); n.vel = 80; n.chance = 100; n.rep = 1; n.len = 1; n.n = 1; n.note[0] = 60; return n; }
static int tonicNear(const Project& P, int lo) { int best = lo; for (int d = -6; d <= 6; d++) if ((lo + d - P.key + 120) % 12 == 0) best = lo + d; return best; }
static void setInst(const Project& P, Circle& c, int inst) {
    c.inst = (u8)inst; c.poly = PRE[inst].poly; c.lo = (u8)tonicNear(P, PRE[inst].lo); c.range = PRE[inst].range; snprintf(c.name, sizeof c.name, "%s", PRE[inst].name);
    for (int i = 0; i < KNOBS; i++) c.k[i] = 0.5f;
}
// the 808s bring their own effects, and one that's swapped away takes them along unless they've been changed
static void applyKit(Circle& c, int old) {
    if (!is808(c.inst) && !is808(old)) return; Kit was = kitOf(old), k = kitOf(c.inst); c.mono = c.lowmono = is808(c.inst); c.glide = k.glide;
    if (is808(c.inst) || !memcmp(c.fx, was.fx, sizeof c.fx)) memcpy(c.fx, k.fx, sizeof c.fx); if (is808(c.inst) || !memcmp(&c.flt, &was.flt, sizeof c.flt)) c.flt = k.flt;
}
static Circle newCircle(const Project& P, int inst, float x, float y) {
    Circle c; memset(&c, 0, sizeof c); c.used = 1; c.x = x; c.y = y; c.vol = 0.75f; setInst(P, c, inst); c.r = c.poly ? 170.0f : 105.0f; c.mono = inst == findPre("ACID");
    if (c.mono) c.glide = 0.25f; applyKit(c, inst);
    for (int p = 0; p < PATS; p++) { c.p[p].div = 16; c.p[p].turn = SPIN16; for (int s = 0; s < STEPS; s++) c.p[p].s[s] = emptyNode(); }
    return c;
}
static bool patUsed(const Pattern& p) { for (int i = 0; i < p.div; i++) if (p.s[i].on) return true; return false; }
static Seq newSeq(const char* name, int bars) { Seq s; memset(&s, 0, sizeof s); snprintf(s.name, sizeof s.name, "%s", name); s.bars = (u8)bars; memset(s.pat, -1, sizeof s.pat); return s; }
static void blankProject(Project& P) {
    P.bpm = 140; P.swing = 0; P.master = 0.8f; P.key = 9; P.scale = 1; P.snap = 1; P.loop = 1; P.c.clear(); P.seq.clear(); P.track.clear(); memset(P.mfx, 0, sizeof P.mfx); memset(&P.mflt, 0, sizeof P.mflt); P.seq.push_back(newSeq("SEQ 1", 2));
}

// ------------------------------------------------------------------ files: plain text, one thing per line
static bool saveProject(const Project& P, const char* path) {
    FILE* f = fopen(path, "wb"); if (!f) return false;
    auto flt = [&](const Filt& x) { for (int k = 0; k < 2; k++) fprintf(f, " %d %d %d", x.cut[k], x.res[k], x.type[k]); };
    auto fx = [&](const Fx* x, const Filt& e) { for (int i = 0; i < NFX; i++) { fprintf(f, " %d %d %d %d", x[i].type, x[i].p[0], x[i].p[1], x[i].p[2]); if (x[i].type) flt(x[i].flt); } flt(e); };
    fprintf(f, "ggtracker 3\nsong %.3f %.4f %.4f %d %d %d %d", P.bpm, P.swing, P.master, P.key, P.scale, P.snap, P.loop); fx(P.mfx, P.mflt); fprintf(f, "\n");
    for (size_t i = 0; i < P.c.size(); i++) {
        const Circle& c = P.c[i]; if (!c.used) continue;
        fprintf(f, "circle %d %d %d %d %d %d %d %.2f %.2f %.2f %.4f %.4f %.4f", (int)i, c.poly, c.mute, c.solo, c.mono, c.lo, c.range, c.x, c.y, c.r, c.vol, c.pan, c.glide);
        for (int k = 0; k < KNOBS; k++) fprintf(f, " %.4f", c.k[k]); fx(c.fx, c.flt); fprintf(f, " %d %d\ninst %s\nname %s\n", c.unlocked, c.lowmono, PRE[c.inst].name, c.name);
        for (int p = 0; p < PATS; p++) {
            const Pattern& q = c.p[p]; bool any = false; for (int s = 0; s < STEPS; s++) any |= q.s[s].on != 0; if (!any && q.div == 16 && q.turn == SPIN16) continue;
            fprintf(f, "pat %d %d %d\n", p, q.div, q.turn);
            for (int s = 0; s < STEPS; s++) { const Node& n = q.s[s]; if (!n.on) continue; fprintf(f, "node %d %d %d %d %d %d %.4f", s, n.vel, n.chance, n.rep, n.pan, n.tune, n.len); fx(n.fx, n.flt); fprintf(f, " %d", n.n); for (int k = 0; k < n.n; k++) fprintf(f, " %d", n.note[k]); fprintf(f, "\n"); }
        }
    }
    for (const Seq& s : P.seq) { fprintf(f, "seq %d", s.bars); for (size_t i = 0; i < P.c.size(); i++) if (P.c[i].used && s.pat[i] >= 0) fprintf(f, " %d:%d", (int)i, s.pat[i]); fprintf(f, "\nname %s\n", s.name); }
    for (const Block& b : P.track) fprintf(f, "block %d %d\n", b.seq, b.rep);
    bool ok = !ferror(f); fclose(f); return ok;
}
static bool loadProject(Project& out, const char* path) {
    FILE* f = fopen(path, "rb"); if (!f) return false; Project P; blankProject(P); P.seq.clear();
    static char line[4096]; if (!fgets(line, sizeof line, f) || strncmp(line, "ggtracker ", 10)) { fclose(f); return false; }
    const int ver = atoi(line + 10); const bool old = ver < 2; int cc = -1, cp = -1, nameOf = 0; char* q = 0;
    auto num = [&]() { char* e; double v = strtod(q, &e); if (e == q || !(v == v)) return 0.0; q = e; return v; };
    auto in = [&](int a, int b) { return clampi((int)clampf((float)num(), -1e6f, 1e6f), a, b); };
    auto inf = [&](float a, float b) { return clampf((float)num(), a, b); };
    // version 3 brought the filters, 12 knobs instead of 8, and lowmono
    auto flt = [&](Filt& x) { memset(&x, 0, sizeof x); if (ver >= 3) for (int k = 0; k < 2; k++) { x.cut[k] = (u8)in(0, 255); x.res[k] = (u8)in(0, 255); x.type[k] = (u8)in(0, CV_COUNT - 1); } };
    auto fx = [&](Fx* x, Filt& e) { for (int i = 0; i < NFX; i++) { memset(&x[i], 0, sizeof x[i]); x[i].type = (u8)in(0, FX_COUNT - 1); for (int k = 0; k < 3; k++) x[i].p[k] = (u8)in(0, 255); if (x[i].type) flt(x[i].flt); } flt(e); };
    while (fgets(line, sizeof line, f)) {
        size_t L = strlen(line); while (L && (line[L - 1] == '\n' || line[L - 1] == '\r')) line[--L] = 0;
        q = strchr(line, ' '); if (!q) continue; *q++ = 0;
        if (!strcmp(line, "song")) { P.bpm = inf(30, 300); P.swing = inf(0, 1); P.master = inf(0, 1); P.key = in(0, 11); P.scale = in(0, 8); P.snap = in(0, 1); P.loop = in(0, 1); fx(P.mfx, P.mflt); }
        else if (!strcmp(line, "circle")) {
            cc = in(0, MAXC - 1); while ((int)P.c.size() <= cc) { P.c.push_back(newCircle(P, 0, 0, 0)); P.c.back().used = 0; }
            Circle& c = P.c[cc]; c.used = 1; c.poly = (u8)in(0, 1); c.mute = (u8)in(0, 1); c.solo = (u8)in(0, 1); c.mono = (u8)in(0, 1); c.lo = (u8)in(12, 100); c.range = in(12, 24) > 12 ? 24 : 12; c.x = inf(-1e5f, 1e5f); c.y = inf(-1e5f, 1e5f); c.r = inf(60, 400);
            c.vol = inf(0, 1); c.pan = inf(-1, 1); c.glide = inf(0, 1); for (int k = 0; k < (ver < 3 ? 8 : KNOBS); k++) c.k[k] = inf(0, 1); fx(c.fx, c.flt); c.unlocked = (u8)in(0, 1); c.lowmono = (u8)in(0, 1); nameOf = 1; cp = -1;
        } else if (!strcmp(line, "inst")) { int i = findPre(q); if (cc >= 0 && i >= 0) P.c[cc].inst = (u8)i; }
        else if (!strcmp(line, "name")) { if (nameOf == 1 && cc >= 0) snprintf(P.c[cc].name, sizeof P.c[cc].name, "%.19s", q); else if (nameOf == 2 && !P.seq.empty()) snprintf(P.seq.back().name, sizeof P.seq.back().name, "%.15s", q); }
        else if (!strcmp(line, "pat") && cc >= 0) { 
            cp = in(0, PATS - 1); Pattern& p = P.c[cc].p[cp]; p.div = (u8)in(1, STEPS); p.turn = (u8)in(0, SPINS - 1); if (!pow2(p.div)) P.c[cc].unlocked = 1;
            // songs from before steps had lengths: same timing, but as step lengths where there is one that fits
            if (old && p.turn < FITS) for (int k = FITS; k < SPINS; k++) if (SPINT[k] * p.div == SPINT[p.turn]) { p.turn = (u8)k; break; }
        }
        else if (!strcmp(line, "node") && cc >= 0 && cp >= 0) {
            Node& n = P.c[cc].p[cp].s[in(0, STEPS - 1)]; n.on = 1; n.vel = (u8)in(1, 100); n.chance = (u8)in(1, 100); n.rep = (u8)in(1, 8); n.pan = (i8)in(-100, 100); n.tune = (i8)in(-24, 24); n.len = inf(0.1f, 32); fx(n.fx, n.flt);
            n.n = (u8)in(1, NOTES); for (int k = 0; k < n.n; k++) n.note[k] = (u8)in(12, 120);
        } else if (!strcmp(line, "seq") && P.seq.size() < 64) { P.seq.push_back(newSeq("SEQ", in(1, 32))); nameOf = 2; while (*q == ' ') { char* e; long a = strtol(q, &e, 10); if (e == q || *e != ':') break; q = e + 1; int b = in(0, PATS - 1); if (a >= 0 && a < MAXC) P.seq.back().pat[a] = (i8)b; } }
        else if (!strcmp(line, "block") && P.track.size() < 512) { Block b; b.seq = (u8)in(0, 63); b.rep = (u8)in(1, 32); P.track.push_back(b); }
    }
    fclose(f); if (P.seq.empty()) P.seq.push_back(newSeq("SEQ 1", 2));
    for (size_t i = 0; i < P.track.size();) if (P.track[i].seq >= P.seq.size()) P.track.erase(P.track.begin() + i); else i++;
    out = P; return true;
}
