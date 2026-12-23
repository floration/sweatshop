#pragma once
#include "game.h"
#include <xmmintrin.h>
static void noDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }  // an echo fading to nothing would otherwise crawl through denormal floats
// The band of a paper theater, synthesized live: a music box, a small reed organ, a comb with paper over it, a zither strung on a cardboard box,
// a flute rolled out of paper, a few voices behind the screen and drums with paper skins, all inside a wooden box. Nothing is sampled.
static const int SR = 44100;
// struck: CARD to TINE. what paper does: RIP, CRINKLE, FLAP. held, with a swell and a release: REED and everything after it
enum { W_SINE, W_CARD, W_TIN, W_COIN, W_TINE, W_AIR, W_THUD, W_PLOP, W_RIP, W_CRINKLE, W_FLAP, W_SKIN, W_REED, W_COMB, W_FLUTE, W_CHOIR, W_ZITHER, W_TOLL };
struct Vo { int w; float f0, f1, dur, vol, pan, delay, curve; float t = 0, ph = 0, ph2 = 0, lp = 0, bp = 0; uint32_t ns = 0x1357; bool mus = false; float st[6] = {}; float wet = 1; int n = 0; float y1[6] = {}, y2[6] = {}, qc[6] = {}, qr[6] = {}, qg[6] = {}; };
// How things ring when struck: the pitches above the lowest one, how loud each is, and how much sooner the high ones die.
struct Mat { float ratio[6], amp[6], damp, loud; };
static const Mat MAT[] = {
    {{1, 1.83f, 2.90f, 4.35f, 0, 0}, {0.90f, 0.46f, 0.24f, 0.10f, 0, 0}, 1.25f, 0.85f},              // card: a dull flat sheet, over at once
    {{1, 1.47f, 2.21f, 3.12f, 4.05f, 0}, {0.50f, 0.42f, 0.28f, 0.18f, 0.09f, 0}, 0.60f, 1.6f},       // tin foil and brass pins: no two pitches agree
    {{1, 1.29f, 2.05f, 2.73f, 3.60f, 0}, {0.50f, 0.48f, 0.30f, 0.20f, 0.10f, 0}, 0.45f, 2.1f},       // a coin: two notes that rub
    {{1, 2.003f, 3.01f, 6.27f, 0, 0}, {0.90f, 0.13f, 0.05f, 0.10f, 0, 0}, 1.15f, 1.5f},              // a steel tine of the music box: almost one pure note, with a tiny plink on the front
};
static CRITICAL_SECTION g_acs; static std::vector<Vo> g_pend, a_vo; static bool g_audioOk = false, g_csOk = false;
static volatile float g_volSfx = 0.8f, g_volMus = 0.5f;
static float g_pan = 0;
#include "sfx.h"
static double g_lastSfx[SFX_COUNT];
static double nowSec() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static double g_sfxClock = -1;  // the self-test records rounds faster than they play, by its own clock
static void sfxPlay(int id, float x, float pitch) {
    if (!g_audioOk) return; double n = g_sfxClock >= 0 ? g_sfxClock : nowSec();
    // A crowd asks for hundreds of pops a second. Played at an even beat that is a buzz, so the busier it gets the wider, looser and softer they come.
    static float heat[SFX_COUNT]; static double asked[SFX_COUNT]; heat[id] = heat[id] * expf(-(float)tclamp(n - asked[id], 0., 9.) * 5) + 1; asked[id] = n; const float busy = tmin(1.f, (heat[id] - 1) / 24);
    float gap = id == SFX_POP ? 0.032f + busy * (0.026f + 0.034f * (voRand() & 255) / 255) : id == SFX_TINK ? 0.09f : id == SFX_LASER || id == SFX_DART ? 0.055f : id >= SFX_DART && id <= SFX_SLING ? 0.045f : id == SFX_LEAK ? 0.12f : id == SFX_CLAY || id == SFX_GLASS ? 0.05f : id == SFX_RAGE || id == SFX_CHAIN ? 0.45f : id == SFX_CURSE ? 0.3f : 0.08f;
    if (n - g_lastSfx[id] < gap) return; g_lastSfx[id] = n;
    auto rnd = []() { return (voRand() & 1023) / 511.5f - 1; }; if (id == SFX_POP && busy > 0.3f) pitch = tmax(1.f, pitch + (int)(voRand() % 3 - 1) * 0.07f);  // in a crowd the run wanders a step up or down
    EnterCriticalSection(&g_acs); g_pan = tclamp((x - 500) / 900, -0.55f, 0.55f); g_jf = id == SFX_POP ? 1 + 0.008f * rnd() : tonal(id) ? 1 : 1 + 0.045f * rnd(); g_jv = (1 + (tonal(id) ? 0.03f : 0.13f) * rnd()) / (1 + busy * 0.55f);
    g_wet = id == SFX_CLICK || id == SFX_NO ? 0.35f : id == SFX_POP || (id >= SFX_DART && id <= SFX_SLING) ? 0.7f : 1.2f; if (g_pend.size() < 90) sfxVoices(id, pitch); g_jf = g_jv = g_wet = 1; LeaveCriticalSection(&g_acs);
}

// ---------------------------------------------------------------- tunes. One token per eighth note: a note, '-' to hold it, '.' for a rest. Two bars to a group.
struct Tune { const char* chords; const char* mel; int bar; };
static const Tune TUNES[] = {
    {"Am Em F C Dm Am E E Am Em F G C Dm E Am",  // 0 the clearing and the fork: a lullaby for a paper street, wound up by hand
     "E5 - A5 - G5 E5 C5 -  B4 - E5 - D5 B4 G4 .  "
     "A4 - C5 - F5 - E5 C5  G4 - - - E5 - . .  "
     "F5 - A5 - F5 D5 A4 -  E5 - - C5 A4 - . .  "
     "G#4 B4 D5 - C5 B4 G#4 -  E5 - - - . E4 G#4 B4  "
     "A4 - E5 - D5 C5 A4 -  G4 - E5 - D5 B4 G4 .  "
     "A4 C5 F5 - A5 - G5 F5  G5 - D5 - B4 - D5 .  "
     "E5 - G5 - E5 C5 G4 -  A4 - D5 F5 E5 - D5 .  "
     "B4 - G#4 - E5 - D5 B4  A4 - - - - . . .", 8},
    {"Dm Bb Gm A Dm C Bb A Gm Dm Eb A Dm Gm A Dm",  // 1 the canyon and the crypt: figures going round and round on a drum with a lamp in it
     "D5 F5 A5 - F5 - D5 .  D5 F5 A#5 - F5 - D5 .  "
     "A#4 D5 G5 - F5 D5 A#4 -  C#5 - E5 - A4 - - .  "
     "F5 - E5 D5 A4 - D5 F5  E5 - D5 C5 G4 - C5 E5  "
     "D5 - C5 A#4 F4 - A#4 D5  C#5 - - - . A4 C#5 E5  "
     "G5 - - D5 A#5 - A5 G5  F5 - - D5 A5 - F5 D5  "
     "G5 - D#5 - A#5 - G5 D#5  E5 - C#5 - A4 - - .  "
     "A4 D5 F5 - E5 D5 A5 -  G5 - F5 D5 A#4 - G4 .  "
     "A4 - C#5 - E5 - G5 E5  D5 - - - - . . .", 8},
    {"Em B Em D G D C B Em Am D G Am Em B Em",  // 2 the lagoon and the Hellmouth: a waltz for two cut-out dancers on one pin
     "B4 - E5 - G5 -  F#5 - D#5 - B4 .  E5 - G5 - B5 -  A5 - F#5 - D5 .  "
     "G5 - B5 A5 G5 -  F#5 - A5 G5 F#5 -  E5 - G5 F#5 E5 C5  D#5 - - - F#5 .  "
     "E5 D#5 E5 G5 B5 -  C6 - A5 - E5 .  D5 C#5 D5 F#5 A5 -  B5 - G5 - D5 .  "
     "C5 - E5 - A5 G5  G5 - E5 - B4 -  B4 - D#5 F#5 A5 F#5  E5 - - - . .", 6},
    {"Am Am F E Am C Dm E Dm Dm Am Am Bb Bb E E",  // 3 a boss: the box wound far too tight, running up and falling back
     "A4 C5 E5 A5 - E5 C5 .  A4 C5 E5 G#5 - E5 C5 .  "
     "A4 C5 F5 A5 - F5 C5 .  G#4 B4 E5 G#5 - - E5 D5  "
     "C5 - A4 C5 E5 - C5 E5  G5 - E5 G5 C6 - G5 E5  "
     "F5 - D5 F5 A5 - F5 D5  E5 - - B4 G#4 - B4 .  "
     "D5 D5 . F5 A5 - G#5 A5  D6 - A5 - F5 - D5 F5  "
     "E5 E5 . A5 C6 - B5 A5  E5 - C5 - A4 - C5 E5  "
     "F5 F5 . A#5 D6 - C6 A#5  F5 - D5 - A#4 - D5 F5  "
     "G#5 - B5 - E5 - G#5 B5  D6 - B5 - G#5 - E5 D5", 8},
    {"Dm A Dm Gm Bb F Gm A Dm A F C Bb Gm A Dm",  // 4 the title: the house lights go down and somebody turns the crank
     "A5 - - F5 D5 - F5 A5  G5 - - E5 C#5 - E5 G5  "
     "F5 - - D5 A4 - D5 F5  D5 - - - G5 - - .  "
     "F5 - A#5 - A5 G5 F5 -  A5 - - F5 C5 - F5 -  "
     "G5 - F5 D5 A#4 - D5 G5  E5 - - - - . . .  "
     "D5 - F5 - A5 - D6 -  C#6 - - A5 E5 - A5 .  "
     "C6 - A5 - F5 - A5 C6  G5 - - E5 C5 - E5 .  "
     "D5 F5 A#5 - A5 - G5 F5  D5 - G5 - A#5 - A5 G5  "
     "E5 - C#5 - A4 - C#5 E5  D5 - - - - - . .", 8},
};
struct Song { std::vector<int> mel, hold; std::vector<int> root; std::vector<bool> minor; int bar = 8; float bpm = 120; int key = 0, lead = 0, tune = -1; };
static Song a_song; static volatile int g_wantTune = 4, g_wantKey = 0, g_wantLead = 1; static volatile float g_wantBpm = 72; static volatile bool g_busy = false, g_songDirty = true;
static int noteNum(const char* s) { static const int b[] = {9, 11, 0, 2, 4, 5, 7}; int n = b[s[0] - 'A']; s++; if (*s == '#') { n++; s++; } else if (*s == 'b') { n--; s++; } return n + 12 * (*s >= '0' && *s <= '9' ? *s - '0' + 1 : 0); }
static void songLoad(Song& g, int tune, float bpm, int key, int lead) {
    g = Song(); g.tune = tune; g.bpm = bpm; g.key = key; g.lead = lead; g.bar = TUNES[tune].bar; char buf[8];
    for (const char* p = TUNES[tune].mel; *p;) { while (*p == ' ') p++; if (!*p) break; int n = 0; while (*p && *p != ' ' && n < 7) buf[n++] = *p++; buf[n] = 0; if (buf[0] == '-') { g.mel.push_back(-1); int k = (int)g.mel.size() - 2; while (k > 0 && g.mel[k] < 0) k--; if (k >= 0) g.hold[k]++; g.hold.push_back(0); } else { g.mel.push_back(buf[0] == '.' ? -1 : noteNum(buf)); g.hold.push_back(1); } }
    for (const char* p = TUNES[tune].chords; *p;) { while (*p == ' ') p++; if (!*p) break; int n = 0; while (*p && *p != ' ' && n < 7) buf[n++] = *p++; buf[n] = 0; g.minor.push_back(strchr(buf, 'm') != 0); if (char* m = strchr(buf, 'm')) *m = 0; g.root.push_back(noteNum(buf) % 12); }
}
static void music(int tune, float bpm, int key, int lead) { if (g_wantTune == tune && g_wantBpm == bpm && g_wantKey == key) return; g_wantTune = tune; g_wantBpm = bpm; g_wantKey = key; g_wantLead = lead; g_songDirty = true;
    static const int home[] = {-5, 0, 2, -5, 0}; g_keyShift = home[tune] + key; while (g_keyShift > 5) g_keyShift -= 12; while (g_keyShift < -6) g_keyShift += 12; }  // the tunes are in A, D, E, A and D; the effects follow
static double a_beat = 0; static int a_step = 0;
static float a_loud = 1;  // evens out the tunes
static void mv(int w, float n, float dur, float vol, float pan, float curve = 3) { Vo v = {w, hz(n), hz(n), dur, vol * a_loud, pan, 0, curve}; v.mus = true; v.ns = 77 + (uint32_t)(n * 991) * 2 + 1; a_vo.push_back(v); }
static void hit(int w, float f0, float f1, float dur, float vol, float pan) { Vo v = {w, f0, f1, dur, vol * a_loud, pan, 0, 3}; v.mus = true; v.ns = 9 + (a_step * 7 + (int)f0) * 2; a_vo.push_back(v); }
static void songStep() {
    Song& s = a_song; int i = a_step % (int)s.mel.size(), pass = a_step / (int)s.mel.size(), bar = i / s.bar % (int)s.root.size(), st = i % s.bar; float e = 60 / s.bpm / 2;
    bool boss = s.tune == 3, title = s.tune == 4, full = g_busy || title; a_step++; a_loud = boss ? 1.05f : title ? 1.25f : 1.15f;
    float r = (float)(s.root[bar] + s.key); while (r < 0) r += 12; while (r >= 12) r -= 12; float third = s.minor[bar] ? 3.f : 4.f, tone[4] = {0, third, 7, 12}, whole = e * s.bar + 0.12f; bool waltz = s.bar == 6;
    if (s.mel[i] >= 0) {
        float n = (float)s.mel[i] + s.key, d = e * s.hold[i], ring = tmax(1.5f, d * 1.8f); int L = boss ? 3 : (s.lead + pass) % 3;  // the lead changes hands every time round
        if (title) { mv(W_TINE, n, ring + 0.8f, 0.24f, 0.05f); mv(W_TINE, n - 12, ring + 0.4f, 0.10f, -0.1f); if (pass & 1) mv(W_FLUTE, n - 12, d + 0.05f, 0.08f, 0.25f); }
        else if (boss) { mv(W_COMB, n - 12, d * 0.92f, 0.17f, 0.15f); mv(W_TINE, n, 0.9f, 0.18f, -0.15f); if (pass & 1) mv(W_CHOIR, n - 12, d + 0.05f, 0.11f, 0.1f); }
        else if (!full) mv(W_TINE, n, ring + 0.9f, 0.23f, 0.12f);  // between rounds the box plays alone
        else if (L == 0) { mv(W_TINE, n, ring, 0.26f, 0.12f); mv(W_FLUTE, n - 12, d + 0.04f, 0.08f, -0.2f); }
        else if (L == 1) { mv(W_COMB, n - 12, d * 0.95f, 0.17f, 0.12f); mv(W_TINE, n, 0.8f, 0.09f, -0.2f); }
        else { mv(W_FLUTE, n, d + 0.03f, 0.17f, 0.12f); mv(W_ZITHER, n - 12, tmax(0.8f, d * 1.4f), 0.15f, -0.15f); }
    }
    if (st == 0) {
        // the reed organ holds a chord under the whole bar, with the bellows breathing, and its lowest reed under that
        for (int k = 0; k < 3; k++) mv(W_REED, 48 + fmodf(r + tone[k], 12), whole, full ? 0.052f : 0.040f, -0.4f + k * 0.4f);
        if (!boss) mv(W_REED, 36 + r, whole, full ? 0.13f : 0.09f, 0);
        if (full && !boss && (bar & 3) >= 2) mv(W_CHOIR, 48 + fmodf(r + 7, 12), whole, 0.045f, 0.35f);  // somebody humming behind the screen
        if (bar % 4 == 0) mv(W_TOLL, 60 + r, 3.0f, full ? 0.10f : 0.07f, 0.25f);
    }
    if (boss && st != 2 && st != 6) mv(W_ZITHER, 36 + r + (st == 7 ? 7 - (r > 5 ? 12 : 0) : 0), 0.5f, 0.30f, -0.05f);  // the thick strings at a gallop: long, short short
    if (boss && st == 0) mv(W_REED, 36 + r, whole * 0.5f, 0.11f, 0);
    if (!boss && (full || (bar & 1))) { static const int ar[2][8] = {{0, 2, 3, 1, 2, 3, 1, 2}, {0, 2, 3, 2, 1, 2, 0, 0}}; mv(W_ZITHER, 48 + r + tone[ar[waltz][st]], 0.8f, title ? 0.07f : full ? 0.11f : 0.06f, -0.3f); }
    if (title || !full) hit(W_CARD, (st & 1) ? 1250.f : 1050.f, 1050, 0.03f, 0.035f, 0.4f);  // the ratchet of the crank
    if (title) { if (st == 0 && bar % 2 == 0) hit(W_SKIN, 82, 44, 0.6f, 0.26f, 0); }
    else if (full) {
        // 2 the big paper drum, 1 a smaller one behind it
        static const int dr[4][8] = {{2, 0, 0, 1, 2, 0, 1, 0}, {2, 0, 1, 0, 1, 0, 0, 0}, {2, 0, 1, 1, 2, 0, 1, 1}, {2, 0, 1, 1, 2, 1, 1, 1}}; int c = dr[boss ? bar % 4 == 3 ? 3 : 2 : waltz][st];
        if (c == 2) hit(W_SKIN, 96, 46, 0.42f, 0.44f, -0.05f);
        if (c == 1) hit(W_SKIN, 150, 96, 0.22f, boss ? 0.26f : 0.19f, 0.25f);
        if (waltz ? st == 2 || st == 4 : st == 4) hit(W_RIP, 1900, 1200, 0.09f, boss ? 0.15f : 0.10f, -0.2f);  // a brush across the page where a snare would be
        if (st & 1) hit(W_CARD, 1150, 1150, 0.035f, boss ? 0.07f : 0.045f, 0.35f);
    }
}
static float voStruck(Vo& v) {  // a soft blow, then up to six pitches ringing out, each at its own pace
    const Mat& M = MAT[v.w - W_CARD];
    if (v.n % 32 == 0) for (int j = 0; j < 6; j++) {
        const float k = v.t / v.dur, f = (v.f1 + (v.f0 - v.f1) * (1 - k)) * M.ratio[j]; if (f <= 0 || f > 12000) { v.qg[j] = 0; continue; }
        if (!v.n) { v.qr[j] = expf(-6.9f * powf(M.ratio[j], M.damp) / (v.dur * SR)); v.qg[j] = M.amp[j]; } const float w = TAU * f / SR; v.qc[j] = 2 * v.qr[j] * cosf(w); v.st[j] = sinf(w);
    }
    const float width = tmax(8.f, SR * 0.0018f / (1 + v.curve)); float x = 0;
    if (v.n < width) x = (1 - cosf(TAU * (v.n + 0.5f) / width)) / width; if (v.n < width * 3) { v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; x += ((v.ns & 0xFFFF) / 32768.0f - 1) * (v.w == W_TINE ? 0.10f : 0.40f) / width; }  // the grain of whatever hit it
    v.n++; float s = 0; for (int j = 0; j < 6; j++) if (v.qg[j] > 0) { const float y = v.qc[j] * v.y1[j] - v.qr[j] * v.qr[j] * v.y2[j] + x * v.st[j]; v.y2[j] = v.y1[j]; v.y1[j] = y; s += y * v.qg[j]; }
    return s * tmin(1.f, (v.dur - v.t) * 200) * v.vol * M.loud;
}
// how loud a scrap of paper noise is over its life: below 0 it swells and fades, else it starts at once and dies by the curve
static float puffEnv(const Vo& v, float k) { return v.curve < 0 ? sinf(PI * powf(k, 0.75f)) : tmin(1.f, v.t / tmin(0.004f, v.dur * 0.2f)) * expf(-v.curve * 1.4f * k) * tmin(1.f, (1 - k) * 6); }
static float voSample(Vo& v) {
    if (v.w >= W_CARD && v.w <= W_TINE) return voStruck(v);
    float k = v.t / v.dur, f = v.f0 == v.f1 ? v.f0 : v.f0 * powf(v.f1 / v.f0, k), s = 0; float inc = f / SR;
    auto rnd = [&]() { v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; return (v.ns & 0xFFFF) / 32768.0f - 1; };
    switch (v.w) {
    case W_SINE: v.ph += inc; s = sinf(v.ph * TAU); break;
    case W_AIR: {  // moving air: noise with the hiss and the rumble both taken off, louder low down so every pitch weighs the same
        const float g = tmin(0.8f, TAU * f / SR), x = rnd() * 0.42f / sqrtf(tmax(0.004f, f / 22050)); v.st[0] += (x - v.st[0]) * g; v.st[1] += (v.st[0] - v.st[1]) * g; v.st[2] += (v.st[1] - v.st[2]) * g; v.st[3] += (v.st[2] - v.st[3]) * g * 0.30f; s = v.st[2] * 0.75f + v.st[0] * 0.50f - v.st[3] * 1.2f;
        return s * puffEnv(v, k) * v.vol;
    }
    case W_RIP: {  // a tear: hundreds of fibers snapping one after another, faster and slower as the hand jerks
        if (v.n++ % 32 == 0) { if (v.qc[2] <= 0) { v.qc[0] = 0.45f + 0.55f * fabsf(rnd()); v.qc[2] = 5 + 14 * fabsf(rnd()); } v.qc[2] -= 1; v.qc[1] += (v.qc[0] - v.qc[1]) * 0.35f; if (v.n == 1) v.qc[1] = 1; v.qg[0] = TAU * f / SR; v.qg[1] = 0.34f / sqrtf(0.0125f * 1.1f * f / 22050); v.qg[2] = tmin(0.7f, TAU * tmin(f * 1.5f, 4300.f) / SR); }
        const float c = rnd(), x = fabsf(c) > 0.94f ? (c > 0 ? 1.f : -1.f) * fabsf(rnd()) : 0, g = v.qg[0]; v.st[0] += g * v.st[1]; v.st[1] += g * (x - v.st[0] - 0.75f * v.st[1]); v.st[2] += (v.st[1] - v.st[2]) * v.qg[2]; v.st[3] += (v.st[2] - v.st[3]) * v.qg[2]; v.st[4] += (v.st[3] - v.st[4]) * v.qg[2];
        return v.st[4] * v.qg[1] * v.qc[1] * puffEnv(v, k) * v.vol;
    }
    case W_CRINKLE: {  // a sheet crushed in a hand: single creases, each a small stiff click with a pitch of its own, a few loud and most of them not
        if (fabsf(rnd()) < 300.f / SR) { const int j = v.n++ & 3; const float a = fabsf(rnd()); v.y1[j] = (0.10f + 0.90f * a * a * a) * (rnd() > 0 ? 1.f : -1.f); v.y2[j] = 0; v.qc[j] = tmin(4300.f, f * (0.55f + 1.15f * fabsf(rnd()))) / SR; }
        for (int j = 0; j < 4; j++) if (v.y1[j] != 0) { s += sinf(v.y2[j] * TAU) * v.y1[j]; v.y2[j] += v.qc[j]; v.y1[j] *= 0.9935f; if (fabsf(v.y1[j]) < 1e-4f) v.y1[j] = 0; }
        v.lp += (s - v.lp) * 0.45f; return v.lp * 1.25f * puffEnv(v, k) * v.vol;
    }
    case W_FLAP: {  // a loose sheet beating the air, f times a second, no two beats alike
        v.ph += inc; if (v.ph >= 1) { v.ph -= 1; v.bp = 0.65f + 0.35f * rnd(); } if (!v.n++) v.bp = 1; const float c = 950 + 500 * v.bp, g = TAU * c / SR, x = rnd() * 1.5f; v.st[0] += (x - v.st[0]) * g; v.st[1] += (v.st[0] - v.st[1]) * g; v.st[2] += (v.st[1] - v.st[2]) * g; v.st[3] += (v.st[2] - v.st[3]) * g * 0.25f;
        return (v.st[2] - v.st[3]) * 3.0f * tmin(1.f, v.ph * 14) * expf(-v.ph * 4.5f) * v.bp * puffEnv(v, k) * v.vol;
    }
    case W_THUD: { const float q = v.f1 + (v.f0 - v.f1) * expf(-k * 9); v.ph += q / SR; s = sinf(v.ph * TAU) * 1.5f; s = s / (1 + 0.45f * fabsf(s)); return s * expf(-4.6f * k) * tmin(1.f, v.t * 500) * tmin(1.f, (1 - k) * 6) * v.vol; }  // weight: a fall in pitch you feel more than hear
    case W_PLOP: { const float q = v.f1 + (v.f0 - v.f1) * expf(-v.t * 110); v.ph += q / SR; s = sinf(v.ph * TAU) * 0.88f + sinf(v.ph * TAU * 2) * 0.12f * expf(-k * 6); return s * expf(-5.2f * k) * tmin(1.f, v.t * 900) * tmin(1.f, (1 - k) * 6) * v.vol; }  // a little hollow opening
    case W_SKIN: { v.ph += inc; const float n = rnd(); v.lp += (n - v.lp) * 0.22f; v.bp += (v.lp - v.bp) * 0.22f; s = sinf(v.ph * TAU) * 0.95f + sinf(v.ph * TAU * 1.59f) * 0.28f * expf(-v.t * 28) + v.bp * (1.5f * expf(-v.t * 90) + 0.22f * fabsf(sinf(v.ph * TAU)) * expf(-v.t * 16)); } break;  // a drum with a paper skin: the sheet rattles against the note
    case W_REED: { const float br = 1 + 0.10f * sinf(v.t * 27 + f); v.ph += inc * 1.0022f; v.ph2 += inc * 0.9978f; if (v.ph2 > 4096) v.ph2 -= 4096; const float x = (v.ph - floorf(v.ph)) + (v.ph2 - floorf(v.ph2)) - 1 + rnd() * 0.05f, g = tmin(0.5f, TAU * (f * 3.2f + 420) / SR); v.lp += (x - v.lp) * g; v.bp += (v.lp - v.bp) * g; s = v.bp * 1.6f * br; } break;  // two brass reeds a hair apart, and a hand on the bellows
    case W_COMB: {  // a comb with paper over it: somebody hums, and the sheet buzzes on the loud half of every wave
        v.ph += inc * (1 + 0.007f * sinf(v.t * 34) * tmin(1.f, v.t * 4)); const float p = v.ph * TAU, a = sinf(p), b = tmax(0.f, a), x = a * 0.55f + 0.30f * sinf(p * 2) + b * b * b * b * (0.9f + 0.5f * rnd()) - 0.3f;
        static const float F[2] = {780, 1750}, A[2] = {0.55f, 0.42f}; for (int j = 0; j < 2; j++) { const float g = TAU * F[j] / SR; float &lp = v.st[j * 2], &bp = v.st[j * 2 + 1]; lp += g * bp; bp += g * (x - lp - 0.45f * bp); s += bp * A[j]; } s = s * 0.62f + a * 0.38f;
    } break;
    case W_FLUTE: { v.ph += inc * (1 + 0.006f * sinf(v.t * 31) * tmin(1.f, v.t * 5)); float n = rnd(), g = tmin(1.f, TAU * f * 2 / SR); v.lp += (n - v.lp) * g; v.bp += (v.lp - v.bp) * g * 0.3f; s = sinf(v.ph * TAU) * 0.86f + sinf(v.ph * TAU * 2) * 0.12f + sinf(v.ph * TAU * 3) * 0.06f + (v.lp - v.bp) * (0.16f + 0.5f * expf(-v.t * 40)); } break;  // a paper tube: breath first, then the note
    case W_CHOIR: {  // a few throats behind the screen: two rough saws through the three resonances of a closed "oh"
        float vb = 1 + 0.007f * sinf(v.t * 31) * tmin(1.f, v.t * 2); v.ph += inc * vb * 1.004f; v.ph2 += inc * (2 - vb) * 0.995f; if (v.ph2 > 4096) v.ph2 -= 4096;
        float x = (v.ph - floorf(v.ph)) + (v.ph2 - floorf(v.ph2)) - 1 + rnd() * 0.05f; static const float F[3] = {470, 850, 2350}, A[3] = {0.62f, 0.32f, 0.06f};
        for (int j = 0; j < 3; j++) { float g = TAU * F[j] / SR, &lp = v.st[j * 2], &bp = v.st[j * 2 + 1]; lp += g * bp; bp += g * (x - lp - 0.24f * bp); s += bp * A[j]; } s = s * 0.75f + sinf(v.ph * TAU) * 0.35f;
    } break;
    case W_ZITHER: { v.ph += inc; for (int h = 1; h <= 6; h++) s += sinf(v.ph * TAU * h) * (h == 2 ? 0.95f : h == 4 ? 0.35f : 0.7f) / h * expf(-v.t * (1.6f + h * 2.6f)); s += sinf(v.t * TAU * 190) * 0.30f * expf(-v.t * 55); } break;  // strings over a cardboard box, and the knock of the box
    case W_TOLL: { static const float R[6] = {0.5f, 1, 1.19f, 1.5f, 2, 2.67f}, A[6] = {0.35f, 0.40f, 0.30f, 0.16f, 0.30f, 0.14f}; for (int j = 0; j < 6; j++) s += sinf(v.t * f * R[j] * TAU) * A[j] * expf(-v.t * (0.6f + R[j] * 1.0f)); } break;  // a small bell, with the minor third they all have
    }
    if (v.ph > 4096) v.ph -= 4096;
    if (v.w >= W_REED) {  // held sounds: swell in, stay, let go
        float a = v.w == W_CHOIR ? 0.10f : v.w == W_REED ? 0.045f : v.w == W_COMB ? 0.022f : v.w == W_FLUTE ? 0.03f : 0.002f, rel = v.w == W_ZITHER || v.w == W_TOLL ? 0.08f : v.w == W_COMB || v.w == W_FLUTE ? 0.06f : 0.12f; a = tmin(a, v.dur * 0.3f); rel = tmin(rel, v.dur * 0.4f);
        return s * tmin(1.f, v.t / a) * tclamp((v.dur - v.t) / rel, 0.f, 1.f) * v.vol;
    }
    float env = expf(-v.curve * k * 1.4f); env *= tmin(1.f, v.t * 700) * tmin(1.f, (1 - k) * v.dur * 300);
    return s * env * v.vol;
}
// the inside of the box, so the dry drums don't sound glued to the speaker
static float a_rv[4][2400]; static int a_ri[4]; static const int RL[4] = {1327, 1733, 2011, 2351};
// and the little wooden theater round the music: four echoes that lose their highs quickly, smeared by two short ones on each side
static float a_hall[4][3700], a_hlp[4], a_ap[4][620]; static int a_hi[4], a_api[4]; static const int HL[4] = {1657, 1931, 2143, 2381}, AL[4] = {223, 557, 241, 601};
static void hall(float in, float& l, float& r) {
    static float low = 0; low += (in - low) * 0.022f; in -= low;  // no deep bass into the echoes: it piled up into a boom
    float w[2] = {0, 0};
    for (int k = 0; k < 4; k++) { float o = a_hall[k][a_hi[k]]; a_hlp[k] += (o - a_hlp[k]) * 0.42f; a_hall[k][a_hi[k]] = in + a_hlp[k] * 0.74f; if (++a_hi[k] >= HL[k]) a_hi[k] = 0; w[k & 1] += o; }
    for (int k = 0; k < 4; k++) { float& x = w[k >> 1]; float o = a_ap[k][a_api[k]], y = o - 0.55f * x; a_ap[k][a_api[k]] = x + 0.55f * y; if (++a_api[k] >= AL[k]) a_api[k] = 0; x = y; }
    l += w[0]; r += w[1];
}
// and a smaller box for the effects: eight echoes of odd lengths that feed each other, so no single one can ring like a pipe
static float a_ch[8][2600], a_clp[8], a_cd[2][420]; static int a_ci[8], a_cdi[2]; static const int CL[8] = {547, 653, 761, 877, 983, 1103, 1217, 1319}, DL[2] = {241, 397}; static float a_lev = 0;
static void chamber(float in, float& l, float& r) {
    for (int k = 0; k < 2; k++) { float o = a_cd[k][a_cdi[k]], y = o - 0.6f * in; a_cd[k][a_cdi[k]] = in + 0.6f * y; if (++a_cdi[k] >= DL[k]) a_cdi[k] = 0; in = y; }
    float o[8], sum = 0; for (int k = 0; k < 8; k++) { a_clp[k] += (a_ch[k][a_ci[k]] - a_clp[k]) * 0.55f; o[k] = a_clp[k]; sum += o[k]; } sum *= 0.25f;
    for (int k = 0; k < 8; k++) { a_ch[k][a_ci[k]] = in + (o[k] - sum) * 0.70f; if (++a_ci[k] >= CL[k]) a_ci[k] = 0; }
    l += o[0] - o[2] + o[4] - o[6]; r += o[1] - o[3] + o[5] - o[7];
}
static void audioHush() { a_vo.clear(); g_pend.clear(); memset(a_rv, 0, sizeof a_rv); memset(a_hall, 0, sizeof a_hall); memset(a_ap, 0, sizeof a_ap); memset(a_ch, 0, sizeof a_ch); memset(a_clp, 0, sizeof a_clp); memset(a_cd, 0, sizeof a_cd); a_lev = 0; }  // for the self-test: a silent room
static void audioRender(float* L, float* Rr, int n, bool withMusic = true) {
    if (g_csOk) EnterCriticalSection(&g_acs);
    a_vo.insert(a_vo.end(), g_pend.begin(), g_pend.end()); g_pend.clear();
    if (g_csOk) LeaveCriticalSection(&g_acs);
    if (g_songDirty) { g_songDirty = false; songLoad(a_song, g_wantTune, g_wantBpm, g_wantKey, g_wantLead); a_step = 0; a_beat = 0; }
    double stepLen = SR * 60.0 / a_song.bpm / 2;
    for (int i = 0; i < n; i++) {
        if (withMusic) { a_beat -= 1; if (a_beat <= 0) { a_beat += stepLen; songStep(); } }
        float l = 0, r = 0, send = 0, sl = 0, sr = 0, wet = 0;
        for (auto& v : a_vo) {
            if (v.delay > 0) { v.delay -= 1.0f / SR; continue; } if (v.t >= v.dur) continue;
            float s = voSample(v) * (v.mus ? g_volMus * 1.5f : 1.f); v.t += 1.0f / SR; if (!v.mus) { sl += s * (1 - v.pan) * 0.8f; sr += s * (1 + v.pan) * 0.8f; wet += s * v.wet; continue; } send += s; l += s * (1 - v.pan) * 0.8f; r += s * (1 + v.pan) * 0.8f;
        }
        float in = (l + r) * 0.09f, o[4];
        for (int k = 0; k < 4; k++) { o[k] = a_rv[k][a_ri[k]]; a_rv[k][a_ri[k]] = in + o[k] * 0.62f; if (++a_ri[k] >= RL[k]) a_ri[k] = 0; }
        l += o[0] + o[2] * 0.8f; r += o[1] + o[3] * 0.8f; hall(send * 0.13f, l, r);
        // the effects get their chamber, then a hand on the fader: a crowd of them is turned down as one, instead of being squashed flat. The volume setting comes after, so quiet sounds the same.
        chamber(wet * 0.13f, sl, sr); { const float pk = tmax(fabsf(sl), fabsf(sr)); a_lev += (pk - a_lev) * (pk > a_lev ? 0.012f : 0.00016f); const float g = (a_lev > 0.36f ? powf(0.36f / a_lev, 0.65f) : 1.f) * g_volSfx; l += sl * g; r += sr * g; }
        L[i] = l / (1 + fabsf(l) * 0.55f); Rr[i] = r / (1 + fabsf(r) * 0.55f);
        if ((i & 255) == 0) a_vo.erase(std::remove_if(a_vo.begin(), a_vo.end(), [](const Vo& v) { return v.delay <= 0 && v.t >= v.dur; }), a_vo.end());
    }
}
static HWAVEOUT g_wo; static const int ABUF = 1024, NBUF = 4; static WAVEHDR g_hdr[NBUF]; static int16_t g_ab[NBUF][ABUF * 2]; static HANDLE g_aev;
static void fillBuf(int b) {
    static float l[ABUF], r[ABUF]; audioRender(l, r, ABUF);
    for (int i = 0; i < ABUF; i++) { g_ab[b][i * 2] = (int16_t)(tclamp(l[i], -1.f, 1.f) * 30000); g_ab[b][i * 2 + 1] = (int16_t)(tclamp(r[i], -1.f, 1.f) * 30000); }
    waveOutWrite(g_wo, &g_hdr[b], sizeof(WAVEHDR));
}
static volatile bool g_audioQuit = false; static HANDLE g_athr = 0;
static void audioStop() { if (!g_audioOk) return; g_audioQuit = true; WaitForSingleObject(g_athr, 1000); waveOutReset(g_wo); g_audioOk = false; }
static DWORD WINAPI audioThread(LPVOID) { noDenormals(); for (int b = 0; b < NBUF; b++) fillBuf(b); while (!g_audioQuit) { WaitForSingleObject(g_aev, 100); for (int b = 0; b < NBUF; b++) if (g_hdr[b].dwFlags & WHDR_DONE) fillBuf(b); } return 0; }
static void audioInit() {
    InitializeCriticalSection(&g_acs); g_csOk = true; g_sfx = sfxPlay;
    WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = SR; wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = SR * 4;
    g_aev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&g_wo, WAVE_MAPPER, &wf, (DWORD_PTR)g_aev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
    for (int b = 0; b < NBUF; b++) { g_hdr[b] = {}; g_hdr[b].lpData = (LPSTR)g_ab[b]; g_hdr[b].dwBufferLength = ABUF * 4; waveOutPrepareHeader(g_wo, &g_hdr[b], sizeof(WAVEHDR)); }
    g_audioOk = true; g_athr = CreateThread(0, 0, audioThread, 0, 0, 0);
}
