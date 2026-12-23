#pragma once
#include "game.h"
#include <xmmintrin.h>
static void noDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }  // an echo fading to nothing would otherwise crawl through denormal floats
// Music for a crypt, synthesized live: pipe organ, a choir, low strings, lute, horns, a tolling bell and war drums, in a stone hall. Nothing is sampled.
static const int SR = 44100;
enum { W_SINE, W_NOISE, W_BELL, W_BRASS, W_RASP, W_FLUTE, W_CONGA, W_WOOD, W_IRON, W_GLASS, W_STONE, W_COIN, W_DRUM, W_AIR, W_THUD, W_PLOP, W_ORGAN, W_CHOIR, W_STRING, W_LUTE, W_TOLL };
struct Vo { int w; float f0, f1, dur, vol, pan, delay, curve; float t = 0, ph = 0, ph2 = 0, lp = 0, bp = 0; uint32_t ns = 0x1357; bool mus = false; float st[6] = {}; float wet = 1; int n = 0; float y1[6] = {}, y2[6] = {}, qc[6] = {}, qr[6] = {}, qg[6] = {}; };
// How things ring when struck: the pitches above the lowest one, how loud each is, and how much sooner the high ones die.
struct Mat { float ratio[6], amp[6], damp; };
static const Mat MAT[] = {
    {{1, 2.57f, 4.65f, 6.80f, 0, 0}, {0.90f, 0.34f, 0.16f, 0.07f, 0, 0}, 1.0f},                 // wood: dull, over at once
    {{1, 1.51f, 2.34f, 3.17f, 4.41f, 5.86f}, {0.50f, 0.42f, 0.30f, 0.22f, 0.14f, 0.09f}, 0.55f},  // iron: no two pitches agree
    {{1, 2.32f, 4.25f, 6.63f, 0, 0}, {0.85f, 0.32f, 0.14f, 0.06f, 0, 0}, 0.70f},                // glass
    {{1, 1.72f, 2.61f, 3.90f, 5.2f, 0}, {0.65f, 0.44f, 0.28f, 0.16f, 0.08f, 0}, 0.60f},         // stone and clay
    {{1, 1.29f, 2.05f, 2.73f, 3.60f, 0}, {0.50f, 0.48f, 0.30f, 0.20f, 0.10f, 0}, 0.45f},        // a coin: two notes that rub
    {{1, 1.59f, 2.14f, 2.65f, 2.92f, 0}, {0.95f, 0.40f, 0.22f, 0.12f, 0.08f, 0}, 1.3f},         // a skin, tight for a moment after the blow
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

// ---------------------------------------------------------------- tunes. One token per eighth note: a note, '-' to hold it, '.' for a rest. One line per two bars.
struct Tune { const char* chords; const char* mel; int bar; };
static const Tune TUNES[] = {
    {"Am Am F E Am Dm E E F C Dm Am F E Am Am",  // 0 the clearing and the fork: a slow procession carrying something heavy
     "A4 - - . C5 - B4 A4  E5 - - - D5 - C5 .  "
     "C5 - - . A4 - F4 A4  B4 - - - G#4 - E4 .  "
     "A4 - - . C5 - D5 C5  F5 - - - E5 - D5 .  "
     "E5 - D5 - B4 - G#4 -  B4 - - - - . E4 G#4  "
     "A4 - - C5 F5 - E5 C5  G4 - - - C5 - E5 .  "
     "D5 - - F5 A5 - G5 F5  E5 - - - C5 - A4 .  "
     "F5 - E5 - C5 - A4 -  E5 - - D5 B4 - G#4 .  "
     "A4 - - - - - B4 G#4  A4 - - - - . . .", 8},
    {"Dm Eb Dm Cm Dm Eb Cm Dm Gm Dm Eb Dm Gm Eb Cm Dm",  // 1 the canyon and the crypt: that half step above home never lets go
     "D5 - D#5 D5 - C5 A4 .  G4 - A#4 - D#5 - D5 A#4  "
     "A4 - - D5 F5 - D#5 D5  C5 - - - D#5 D5 C5 .  "
     "D5 - F5 D5 - D#5 F5 .  G5 - F5 D#5 - D5 D#5 .  "
     "C5 - D#5 - G5 - D#5 C5  D5 - - - - . A4 C5  "
     "D5 - - G5 A#5 - A5 G5  A5 - - - F5 - D5 .  "
     "A#5 - G5 - D#5 - F5 G5  F5 - - D#5 D5 - . .  "
     "G5 - F5 D5 A#4 - D5 .  D#5 - - - G5 F5 D#5 D5  "
     "C5 - D#5 C5 - A#4 G4 .  D5 - - - - . . .", 8},
    {"Em Em C B Em Am B B G D Am Em C Am B Em",  // 2 the lagoon and the Hellmouth: a waltz for the dead, slow in the water, fast over the fire
     "E5 - G5 - F#5 E5  B4 - - - - .  C5 - E5 - D5 C5  B4 - D#5 - F#5 -  "
     "G5 - F#5 - E5 B4  C5 - E5 - A5 -  F#5 - - - D#5 -  B4 - - - D5 D#5  "
     "D5 - G5 - B5 -  A5 - F#5 - D5 .  C5 - E5 - A5 G5  G5 - - E5 B4 -  "
     "E5 - - G5 C6 B5  A5 - E5 - C5 -  B4 - D#5 - F#5 A5  E5 - - - . .", 6},
    {"Am Am G E Am F Dm E F E Dm Am Bb Dm E E",  // 3 a boss: a gallop that opens with the shape of the old Dies irae chant
     "C5 C5 B4 B4 C5 - A4 .  C5 - B4 - A4 A4 . A4  "
     "B4 - G4 - A4 - A4 .  B4 - - G#4 E5 - D5 B4  "
     "A4 A4 . A4 E5 - D5 C5  C5 - A4 - F5 - E5 C5  "
     "D5 - F5 - A5 - G#5 F5  E5 - - - G#5 - B5 .  "
     "A5 A5 . A5 C6 - B5 A5  G#5 - E5 - B5 - G#5 .  "
     "F5 - D5 - A5 - F5 D5  E5 - C5 - A4 - C5 E5  "
     "F5 F5 . F5 D5 - A#4 D5  F5 - E5 - D5 - F5 A5  "
     "G#5 - - B5 - - D6 B5  E5 - - - G#4 - B4 .", 8},
    {"Dm Dm Bb A Dm Gm A A F C Gm Dm Bb Gm A Dm",  // 4 the title: a hymn on a great organ, nobody in the pews
     "D5 - - - F5 - E5 D5  A5 - - - F5 - D5 .  "
     "D5 - - F5 A#5 - A5 G5  A5 - - - E5 - C#5 .  "
     "D5 - - A4 D5 - E5 F5  G5 - - - A#5 - A5 G5  "
     "E5 - - G5 F5 - E5 C#5  A4 - - - - . A4 C#5  "
     "F5 - - - A5 - G5 F5  E5 - - - G5 - C5 .  "
     "D5 - G5 - A#5 - D6 -  A5 - - - F5 - D5 .  "
     "A#5 - A5 - F5 - D5 -  G5 - - F5 D5 - A#4 .  "
     "C#5 - - E5 A5 - G5 E5  D5 - - - - - . .", 8},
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
static float a_loud = 1;  // evens out the tunes: the organ ones measured quieter than the rest
static void mv(int w, float n, float dur, float vol, float pan, float curve = 3) { Vo v = {w, hz(n), hz(n), dur, vol * a_loud, pan, 0, curve}; v.mus = true; v.ns = 77 + (uint32_t)(n * 991) * 2 + 1; a_vo.push_back(v); }
static void hit(int w, float f0, float f1, float dur, float vol, float pan) { Vo v = {w, f0, f1, dur, vol, pan, 0, 3}; v.mus = true; v.ns = 9 + (a_step * 7 + (int)f0) * 2; a_vo.push_back(v); }
static void songStep() {
    Song& s = a_song; int i = a_step % (int)s.mel.size(), pass = a_step / (int)s.mel.size(), bar = i / s.bar % (int)s.root.size(), st = i % s.bar; float e = 60 / s.bpm / 2;
    bool boss = s.tune == 3, title = s.tune == 4, full = g_busy || title; a_step++; a_loud = boss ? 1.4f : title ? 1.35f : 1;
    if (s.mel[i] >= 0) {
        float n = (float)s.mel[i] + s.key, d = e * s.hold[i]; int L = boss ? 2 : (s.lead + pass) % 3;  // the lead changes hands every time round
        if (title) { mv(W_ORGAN, n, d + 0.1f, 0.15f, 0.05f); mv(W_ORGAN, n - 12, d + 0.1f, 0.07f, -0.1f); if (pass & 1) mv(W_CHOIR, n, d + 0.15f, 0.13f, 0.2f); }
        else if (boss) { mv(W_BRASS, n - 12, d * 0.95f, 0.17f, 0.15f, 0.7f); mv(W_ORGAN, n, d * 0.95f, 0.10f, -0.1f); if (pass & 1) mv(W_CHOIR, n, d + 0.05f, 0.13f, 0.1f); }
        else if (!full) mv(W_CHOIR, n, d + 0.2f, 0.14f, 0.15f);  // between rounds one voice sings alone
        else if (L == 0) { mv(W_LUTE, n, tmax(1.0f, d * 1.6f), 0.30f, 0.12f); mv(W_STRING, n - 12, d + 0.1f, 0.07f, -0.2f); }
        else if (L == 1) { mv(W_CHOIR, n, d + 0.15f, 0.20f, 0.1f); mv(W_ORGAN, n - 12, d, 0.045f, -0.15f); }
        else { mv(W_BRASS, n - 12, d * 0.98f, 0.17f, 0.12f, 0.6f); mv(W_STRING, n - 12, d + 0.1f, 0.08f, -0.15f); }
    }
    float r = (float)(s.root[bar] + s.key); while (r < 0) r += 12; while (r >= 12) r -= 12; float third = s.minor[bar] ? 3.f : 4.f, tone[4] = {0, third, 7, 12}, whole = e * s.bar + 0.15f; bool waltz = s.bar == 6;
    if (st == 0) {
        // a chord held under the whole bar, and a drone under that
        for (int k = 0; k < 3; k++) mv(title || boss ? W_ORGAN : full ? W_STRING : W_CHOIR, 48 + fmodf(r + tone[k], 12), whole, title ? 0.055f : boss ? 0.045f : 0.06f, -0.4f + k * 0.4f);
        if (!boss) { mv(title ? W_ORGAN : W_STRING, 36 + r, whole, title ? 0.16f : full ? 0.15f : 0.10f, 0); if (title) mv(W_CHOIR, 48 + r, whole, 0.09f, -0.2f); }
        if (bar % 4 == 0) mv(W_TOLL, 48 + r, 4.5f, full && !boss ? 0.17f : 0.11f, 0.25f);
    }
    if (boss && st != 2 && st != 6) mv(W_STRING, 36 + r + (st == 7 ? 7 - (r > 5 ? 12 : 0) : 0), e * 0.7f, 0.19f, -0.05f);  // low bows at a gallop: long, short short
    if (!title && !boss && (full || (bar & 1))) { static const int ar[2][8] = {{0, 2, 3, 1, 2, 3, 1, 2}, {0, 2, 3, 2, 1, 2, 0, 0}}; mv(W_LUTE, 48 + r + tone[ar[waltz][st]], 0.9f, full ? 0.10f : 0.06f, -0.3f); }
    if (title) { if (st == 0 && bar % 2 == 0) hit(W_CONGA, 78, 40, 0.8f, 0.30f, 0); }
    else if (full) {
        // 2 a great drum, 1 a smaller one behind it
        static const int dr[4][8] = {{2, 0, 0, 1, 2, 0, 1, 0}, {2, 0, 1, 0, 1, 0, 0, 0}, {2, 0, 1, 1, 2, 0, 1, 1}, {2, 0, 1, 1, 2, 1, 1, 1}}; int c = dr[boss ? bar % 4 == 3 ? 3 : 2 : waltz][st];
        if (c == 2) { hit(W_CONGA, 88, 42, 0.55f, 0.42f, -0.05f); hit(W_NOISE, 260, 90, 0.10f, 0.22f, 0); }
        if (c == 1) hit(W_CONGA, 135, 84, 0.26f, boss ? 0.24f : 0.17f, 0.25f);
        if (st == (waltz ? 3 : 4) && (boss || bar % 2 == 1)) hit(W_BELL, 1370, 1340, 0.22f, 0.05f, -0.35f);  // a hammer on an anvil, far off
    }
}
static float voStruck(Vo& v) {  // a soft blow, then up to six pitches ringing out, each at its own pace
    const Mat& M = MAT[v.w - W_WOOD];
    if (v.n % 32 == 0) for (int j = 0; j < 6; j++) {
        const float k = v.t / v.dur, sag = v.w == W_DRUM ? expf(-k * 9) : 1 - k, f = (v.f1 + (v.f0 - v.f1) * sag) * M.ratio[j]; if (f <= 0 || f > 15000) { v.qg[j] = 0; continue; }
        if (!v.n) { v.qr[j] = expf(-6.9f * powf(M.ratio[j], M.damp) / (v.dur * SR)); v.qg[j] = M.amp[j]; } const float w = TAU * f / SR; v.qc[j] = 2 * v.qr[j] * cosf(w); v.st[j] = sinf(w);
    }
    const float width = tmax(8.f, SR * 0.0018f / (1 + v.curve)); static const float loud[6] = {1, 1.35f, 1.7f, 1, 2.1f, 0.9f}; float x = 0;  // small bright things carry less, so they are struck harder
    if (v.n < width) x = (1 - cosf(TAU * (v.n + 0.5f) / width)) / width; if (v.n < width * 3) { v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; x += ((v.ns & 0xFFFF) / 32768.0f - 1) * 0.35f / width; }  // the grain of whatever hit it
    v.n++; float s = 0; for (int j = 0; j < 6; j++) if (v.qg[j] > 0) { const float y = v.qc[j] * v.y1[j] - v.qr[j] * v.qr[j] * v.y2[j] + x * v.st[j]; v.y2[j] = v.y1[j]; v.y1[j] = y; s += y * v.qg[j]; }
    return s * tmin(1.f, (v.dur - v.t) * 200) * v.vol * loud[v.w - W_WOOD];
}
static float voSample(Vo& v) {
    if (v.w >= W_WOOD && v.w <= W_DRUM) return voStruck(v);
    float k = v.t / v.dur, f = v.f0 == v.f1 ? v.f0 : v.f0 * powf(v.f1 / v.f0, k), s = 0; float inc = f / SR;
    auto rnd = [&]() { v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; return (v.ns & 0xFFFF) / 32768.0f - 1; };
    switch (v.w) {
    case W_SINE: v.ph += inc; s = sinf(v.ph * TAU); break;
    case W_AIR: {  // moving air: noise with the hiss and the rumble both taken off, louder low down so every pitch weighs the same
        const float g = tmin(0.8f, TAU * f / SR), x = rnd() * 0.42f / sqrtf(tmax(0.004f, f / 22050)); v.st[0] += (x - v.st[0]) * g; v.st[1] += (v.st[0] - v.st[1]) * g; v.st[2] += (v.st[1] - v.st[2]) * g; v.st[3] += (v.st[2] - v.st[3]) * g * 0.30f; s = v.st[2] * 0.75f + v.st[0] * 0.50f - v.st[3] * 1.2f;  // a little of the unfiltered breath on top, or it sounds like it comes through a wall
        const float env = v.curve < 0 ? sinf(PI * powf(k, 0.75f)) : tmin(1.f, v.t / tmin(0.006f, v.dur * 0.2f)) * expf(-v.curve * 1.4f * k) * tmin(1.f, (1 - k) * 6); return s * env * v.vol;
    }
    case W_THUD: { const float q = v.f1 + (v.f0 - v.f1) * expf(-k * 9); v.ph += q / SR; s = sinf(v.ph * TAU) * 1.5f; s = s / (1 + 0.45f * fabsf(s)); return s * expf(-4.6f * k) * tmin(1.f, v.t * 500) * tmin(1.f, (1 - k) * 6) * v.vol; }  // weight: a fall in pitch you feel more than hear
    case W_PLOP: { const float q = v.f1 + (v.f0 - v.f1) * expf(-v.t * 110); v.ph += q / SR; s = sinf(v.ph * TAU) * 0.88f + sinf(v.ph * TAU * 2) * 0.12f * expf(-k * 6); return s * expf(-5.2f * k) * tmin(1.f, v.t * 900) * tmin(1.f, (1 - k) * 6) * v.vol; }  // a little hollow opening
    case W_NOISE: { float n = rnd(), g = tmin(1.2f, 2 * sinf(PI * tmin(f, 11000.f) / SR)); v.lp += g * v.bp; float hp = n - v.lp - 0.9f * v.bp; v.bp += g * hp; s = (v.lp * 0.4f + v.bp) * 1.1f; } break;
    case W_BELL: v.ph += inc; s = sinf(v.ph * TAU + sinf(v.ph * TAU * 3.51f) * 1.1f * expf(-v.t * 11)) * 0.9f + sinf(v.ph * TAU * 2.756f) * 0.16f * expf(-v.t * 16); break;
    case W_BRASS: { v.ph += inc * (1 + 0.004f * sinf(v.t * 32) * tmin(1.f, v.t * 4)); float x = 2 * (v.ph - floorf(v.ph)) - 1, g = tmin(0.7f, TAU * f * (2.2f + 4.5f * tmin(1.f, v.t * 22) * expf(-v.t * 3)) / SR); v.lp += (x - v.lp) * g; v.bp += (v.lp - v.bp) * g; s = v.bp * 1.5f; } break;  // the tone opens up after the attack
    case W_FLUTE: { v.ph += inc * (1 + 0.006f * sinf(v.t * 33) * tmin(1.f, v.t * 5)); float n = rnd(), g = tmin(1.f, TAU * f * 2 / SR); v.lp += (n - v.lp) * g; v.bp += (v.lp - v.bp) * g * 0.3f; s = sinf(v.ph * TAU) * 0.9f + sinf(v.ph * TAU * 2) * 0.14f + (v.lp - v.bp) * (0.10f + 0.5f * expf(-v.t * 40)); s *= tmin(1.f, v.t * 45); } break;  // breath first, then the note
    case W_CONGA: v.ph += inc; s = sinf(v.ph * TAU) * 0.95f + sinf(v.ph * TAU * 1.59f) * 0.25f * expf(-v.t * 28) + rnd() * 0.45f * expf(-v.t * 190); break;
    case W_RASP: { v.ph += inc * (1 + 0.55f * v.bp); if (v.ph >= 1) { v.ph -= 1; v.bp = rnd() * 0.5f + 0.1f; } float x = v.ph < 0.35f ? sinf(v.ph / 0.35f * PI) : -0.15f; v.lp += (x - v.lp) * 0.16f; s = v.lp * 1.6f; } break;
    case W_ORGAN: { v.ph += inc; float p = v.ph * TAU; s = (sinf(p) + 0.55f * sinf(p * 2.002f) + 0.30f * sinf(p * 3) + 0.34f * sinf(p * 4.003f) + 0.14f * sinf(p * 6) + 0.10f * sinf(p * 8)) * 0.45f + rnd() * 0.10f * expf(-v.t * 60); } break;  // ranks of pipes, each a hair out of tune, and a chuff of air
    case W_CHOIR: {  // several throats on one note: two rough saws through the three resonances of an "ah"
        float vb = 1 + 0.007f * sinf(v.t * 31) * tmin(1.f, v.t * 2); v.ph += inc * vb * 1.004f; v.ph2 += inc * (2 - vb) * 0.995f; if (v.ph2 > 4096) v.ph2 -= 4096;
        float x = (v.ph - floorf(v.ph)) + (v.ph2 - floorf(v.ph2)) - 1 + rnd() * 0.05f; static const float F[3] = {620, 1060, 2500}, A[3] = {0.60f, 0.34f, 0.10f};
        for (int j = 0; j < 3; j++) { float g = TAU * F[j] / SR, &lp = v.st[j * 2], &bp = v.st[j * 2 + 1]; lp += g * bp; bp += g * (x - lp - 0.22f * bp); s += bp * A[j]; } s = s * 0.75f + sinf(v.ph * TAU) * 0.35f;
    } break;
    case W_STRING: { v.ph += inc * 1.003f; v.ph2 += inc * 0.997f; if (v.ph2 > 4096) v.ph2 -= 4096; float x = (v.ph - floorf(v.ph)) + (v.ph2 - floorf(v.ph2)) - 1 + rnd() * 0.06f, g = tmin(0.5f, TAU * (f * 3 + 300) / SR); v.lp += (x - v.lp) * g; v.bp += (v.lp - v.bp) * g; s = v.bp * 1.7f; } break;
    case W_LUTE: { v.ph += inc; for (int h = 1; h <= 6; h++) s += sinf(v.ph * TAU * h) * (h == 3 ? 0.5f : 0.8f) / h * expf(-v.t * (0.8f + h * 1.7f)); } break;  // gut strings: the high partials die first
    case W_TOLL: { static const float R[6] = {0.5f, 1, 1.19f, 1.5f, 2, 2.67f}, A[6] = {0.35f, 0.40f, 0.30f, 0.16f, 0.30f, 0.14f}; for (int j = 0; j < 6; j++) s += sinf(v.t * f * R[j] * TAU) * A[j] * expf(-v.t * (0.35f + R[j] * 0.75f)); } break;  // a church bell, with the minor third they all have
    }
    if (v.ph > 4096) v.ph -= 4096;
    if (v.w >= W_ORGAN) {  // held sounds: swell in, stay, let go
        float a = v.w == W_CHOIR ? 0.11f : v.w == W_STRING ? 0.07f : v.w == W_ORGAN ? 0.018f : 0.002f, rel = v.w == W_LUTE || v.w == W_TOLL ? 0.08f : 0.13f; a = tmin(a, v.dur * 0.3f); rel = tmin(rel, v.dur * 0.4f);
        return s * tmin(1.f, v.t / a) * tclamp((v.dur - v.t) / rel, 0.f, 1.f) * v.vol;
    }
    float env = expf(-v.curve * k * 1.4f); env *= tmin(1.f, v.t * (v.w == W_BRASS && !v.mus ? 45 : 700)) * tmin(1.f, (1 - k) * v.dur * 300);
    return s * env * v.vol;
}
// a small room, so the dry drums don't sound glued to the speaker
static float a_rv[4][2400]; static int a_ri[4]; static const int RL[4] = {1327, 1733, 2011, 2351};
// and a stone hall for the music alone: four long echoes that lose their highs, smeared by two short ones on each side
static float a_hall[4][3700], a_hlp[4], a_ap[4][620]; static int a_hi[4], a_api[4]; static const int HL[4] = {2657, 3011, 3323, 3631}, AL[4] = {223, 557, 241, 601};
static void hall(float in, float& l, float& r) {
    static float low = 0; low += (in - low) * 0.022f; in -= low;  // no deep bass into the hall: it piled up into a boom
    float w[2] = {0, 0};
    for (int k = 0; k < 4; k++) { float o = a_hall[k][a_hi[k]]; a_hlp[k] += (o - a_hlp[k]) * 0.42f; a_hall[k][a_hi[k]] = in + a_hlp[k] * 0.84f; if (++a_hi[k] >= HL[k]) a_hi[k] = 0; w[k & 1] += o; }
    for (int k = 0; k < 4; k++) { float& x = w[k >> 1]; float o = a_ap[k][a_api[k]], y = o - 0.55f * x; a_ap[k][a_api[k]] = x + 0.55f * y; if (++a_api[k] >= AL[k]) a_api[k] = 0; x = y; }
    l += w[0]; r += w[1];
}
// and a stone chamber for the effects: eight echoes of odd lengths that feed each other, so no single one can ring like a pipe
static float a_ch[8][2600], a_clp[8], a_cd[2][420]; static int a_ci[8], a_cdi[2]; static const int CL[8] = {1103, 1297, 1499, 1693, 1907, 2111, 2309, 2503}, DL[2] = {241, 397}; static float a_lev = 0;
static void chamber(float in, float& l, float& r) {
    for (int k = 0; k < 2; k++) { float o = a_cd[k][a_cdi[k]], y = o - 0.6f * in; a_cd[k][a_cdi[k]] = in + 0.6f * y; if (++a_cdi[k] >= DL[k]) a_cdi[k] = 0; in = y; }
    float o[8], sum = 0; for (int k = 0; k < 8; k++) { a_clp[k] += (a_ch[k][a_ci[k]] - a_clp[k]) * 0.55f; o[k] = a_clp[k]; sum += o[k]; } sum *= 0.25f;
    for (int k = 0; k < 8; k++) { a_ch[k][a_ci[k]] = in + (o[k] - sum) * 0.80f; if (++a_ci[k] >= CL[k]) a_ci[k] = 0; }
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
